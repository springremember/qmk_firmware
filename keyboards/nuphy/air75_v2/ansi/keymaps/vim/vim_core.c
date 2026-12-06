/*
qmk-vim-alt / NuPhy Air75 V2 —— Vim 状态机

规格：keymaps/vim/文档/规格-README.md（权威）
承接：keymaps/vim/承接报告.md

本文件负责：
  - 模式状态（Insert/Normal/Visual/VLINE/MOUSE/FUNCTION 入口）
  - 计数、g 前缀、Esc 3 秒宽限与判定表
  - 操作符层（9/10/11）目标执行
  - 插入入口、计数插入录制/重放、光标补偿
  - 寄存器类型、粘贴定位、缩进、J、u
  - 非目标键重识别（§1.4.2）、Vim 开关

发键、修饰影子、同 scan、消费栈在 vim_emit.c；
鼠标在 vim_mouse.c；灯光在 vim_lights.c。
*/
#include "vim.h"

#include "action_util.h"
#include "modifiers.h"
#include "timer.h"

/* ------------------------------------------------------------------ */
/* 状态                                                               */
/* ------------------------------------------------------------------ */
static bool vim_enabled = true;

static uint8_t count;      /* 0 表示无；1-9 单数字计数 */
static bool    g_pending;  /* Normal/Visual/VLINE 的 g 前缀 */
static bool    op_g_pending; /* 操作符层的 g 前缀（dgg） */

static bool    fn_active;      /* Fn 临时切换进行中 */
static uint8_t fn_prev_light;  /* Fn 临时切换/侧灯层期间保持进入前模式色（I-7） */

static uint8_t vline_dir;      /* 0=DOWN，1=UP */
static int16_t vline_off;      /* 行选相对 anchor 的行偏移：>=0 向下扩，<0 向上扩 */
static bool    last_linewise;  /* 最近一次复制/删除是行级 */

static bool     grace_active;      /* 3 秒宽限窗口是否已开启 */
static uint32_t grace_until;       /* 宽限窗口截止（32 位 timer） */
static bool     esc_grace_at_press;
static uint8_t  esc_mods_at_press; /* §2.1.2：Esc 判定只看按下时的修饰 */
static uint32_t esc_press_ms;
static uint8_t  esc_press_mode;
static bool     esc_press_enabled;

static bool    insert_active;
static uint8_t insert_entry; /* 1=i 2=a 3=I 4=A 5=o 6=O */
static bool    insert_typed;
static uint8_t insert_count;
static uint16_t rec_buf[VIM_RECORD_MAX];
static uint8_t  rec_len;
static bool     rec_overflow;
static bool     recording;

/* 可视选区模型（规格 §2.3.1/§2.3.3）：
 * anchor 固定为进入 Visual 时的光标位置；visual_cursor 是活动端相对 anchor 的
 * 偏移（单位 = 一次 Shift+→，负值 = 活动端在锚点左侧）。
 * visual_span/visual_right 供鼠标进出时保存/恢复（= |cursor| 与 cursor>0）。 */
static int16_t visual_cursor;
static uint8_t visual_span;
static bool    visual_right;
static bool    visual_linear;
static uint8_t visual_host_w; /* 宿主当前近似选区宽度（字符数），动作前用来判定是否需要重建 */

/* Visual 非水平动作（k/b/0/^/gg）的重建配方：宿主 Shift+Up/词/Home 的选区
 * 不含 anchor 字符（纵向还会多偏一列），动作前按同一动作从 anchor+1 反向选中。 */
enum { VIM_NL_NONE = 0, VIM_NL_K, VIM_NL_B, VIM_NL_HOME, VIM_NL_DOCSTART };
static uint8_t visual_nl_kind;
static uint8_t visual_nl_n;

/* Fn 转发栈（规格 §5.8.3：8 深，与主消费栈分离） */
typedef struct {
    uint8_t row;
    uint8_t col;
    uint8_t mode;
    bool    used;
} vim_fn_entry_t;
static vim_fn_entry_t fn_stack[VIM_FN_STACK_SIZE];
static bool           fn_phys_held; /* 物理 Fn 键按住（Insert 下是原厂 MO） */

/* FUNCTION(15) 按住时保持进入前模式色（GAP-06） */
static uint8_t alt_prev_light;

/* 重识别深度（规格 §5.8.3：重识别转发栈 4 深、透传重解析 ≤2 层） */
static uint8_t reparse_depth;

/* 最近一次生效的最高层（layer_state_set_user 兜底清理用；0xFF = 尚未记录） */
static uint8_t last_mode_layer = VIM_LAYER_NONE;

/* ------------------------------------------------------------------ */
/* 基础工具                                                           */
/* ------------------------------------------------------------------ */
uint8_t vim_base_layer(void) {
    return (default_layer_state & ((layer_state_t)1 << VIM_LAYER_BASE_WIN)) ? VIM_LAYER_BASE_WIN : VIM_LAYER_BASE_MAC;
}

uint8_t vim_fn_layer(void) {
    return (default_layer_state & ((layer_state_t)1 << VIM_LAYER_BASE_WIN)) ? VIM_LAYER_FN_WIN : VIM_LAYER_FN_MAC;
}

uint16_t vim_key_at(uint8_t layer, uint8_t row, uint8_t col) {
    if (layer >= 32) return KC_NO;
    return keycode_at_keymap_location(layer, row, col);
}

uint8_t vim_current_layer(void) {
    return get_highest_layer(layer_state | default_layer_state);
}

bool vim_layer_is_mode(uint8_t layer) {
    return layer >= VIM_LAYER_NORMAL && layer <= VIM_LAYER_VLINE;
}

static bool is_op_layer(uint8_t layer) {
    return layer == VIM_LAYER_D_OP || layer == VIM_LAYER_C_OP || layer == VIM_LAYER_Y_OP;
}

static bool is_phys_arrow(uint8_t row, uint8_t col) {
    return (row == 4 && col == 14) || (row == 5 && (col == 13 || col == 14 || col == 15));
}

/* ---------------- 可视选区模型工具（§2.3.1 / §2.3.3） ---------------- */
/* visual_cursor 是 Vim 活动端的相对偏移：0 = 进入时的字符（选区宽 1），
 * -1 = 向左 1 列（选区宽 2）…… 宿主扩展键与模型宽度的换算见 visual_prepare。 */
static void visual_set_cursor(int16_t c) {
    int16_t lim = (int16_t)VIM_VISUAL_SPAN_MAX - 1; /* 选区宽度 = |c|+1 ≤ 100 */
    if (c > lim) c = lim;
    if (c < -lim) c = -lim;
    visual_cursor = c;
    visual_span   = (uint8_t)(c < 0 ? -c : c);
    visual_right  = (c > 0);
}

/* 动作前按 anchor↔cursor 补齐选区（§2.3.3 / N-1）：
 * 不依赖宿主对 Shift+Left 的塌陷细节：先把光标收回到 anchor（连续无 Shift 左移
 * visual_host_w 次），再按 Vim 选区宽度重建：
 *   活动端在右：Shift+Right × (c+1)；
 *   活动端在左：无 Shift 左移 |c| 次到最左端，再 Shift+Right × (|c|+1)。 */
static void visual_prepare(void) {
    if (!visual_linear) {
        /* 非水平动作的重建：先塌陷到 anchor 右端 A，再把 caret 移到 A+1 重新锚定，
         * 然后用同样的 Shift 动作从 A+1 反向选中，得到 [target, A+1)，
         * 正好覆盖 Vim charwise 选区（含 anchor 字符）。 */
        if (!visual_nl_kind) return;
        if (!vim_action_left()) return;
        vim_emit_key(KC_RGHT); /* 塌陷到 anchor 右端 A */
        if (!vim_action_left()) return;
        vim_emit_key(KC_RGHT); /* caret = A+1（重新锚定） */
        uint8_t n = visual_nl_n ? visual_nl_n : 1;
        switch (visual_nl_kind) {
            case VIM_NL_K:
                for (uint8_t i = 0; i < n; i++) {
                    if (!vim_action_left()) return;
                    vim_emit_chord(MOD_BIT_LSHIFT, KC_UP);
                }
                if (vim_action_left()) vim_emit_chord(MOD_BIT_LSHIFT, KC_LEFT); /* 列对齐 */
                break;
            case VIM_NL_B:
                for (uint8_t i = 0; i < n; i++) {
                    if (!vim_action_left()) break;
                    vim_emit_chord(MOD_BIT_LCTRL | MOD_BIT_LSHIFT, KC_LEFT);
                }
                break;
            case VIM_NL_HOME:
                if (vim_action_left()) vim_emit_chord(MOD_BIT_LSHIFT, KC_HOME);
                break;
            case VIM_NL_DOCSTART:
                if (vim_action_left()) vim_emit_chord(MOD_BIT_LCTRL | MOD_BIT_LSHIFT, KC_HOME);
                break;
            default:
                break;
        }
        visual_nl_kind = VIM_NL_NONE;
        return;
    }
    int16_t c = visual_cursor;
    /* 宿主（Chromium/文本框）模型：v 的 Shift+→ 把 anchor 定在光标边界（相对 0），
     * 之后每次 Shift+←/→ 只移动 focus；选区 = min(0,focus)..max(0,focus)。
     * 进入时 focus=1、Vim cursor c=0；h/l 使 focus=c+1。
     *  - c>=0：host [0,c+1) 已等于 Vim 选区，无需动作；
     *  - c<=-1：host 选区在 anchor 左侧且缺 anchor 字符。先无 Shift ← 一次塌陷
     *    （有选区时只塌陷不移动），再 ← 一次把 caret 放到 c，最后 Shift+→×(1-c)
     *    重建 [c,1)（报告 D-1 的 Chromium 实测口径）。 */
    if (c >= 0) return;

    if (c + 1 < 0) { /* 有选区：先塌陷到左端（不移动 caret） */
        if (!vim_action_left()) return;
        vim_emit_key(KC_LEFT);
    }
    if (!vim_action_left()) return;
    vim_emit_key(KC_LEFT); /* caret 移到 c */

    uint8_t want = (uint8_t)(1 - c); /* 选区宽度 = |c|+1 */
    for (uint8_t i = 0; i < want; i++) {
        if (!vim_action_left()) break;
        vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
    }
    visual_host_w = want;
}

/* y 后回位：Left×跨度；不受 VIM_MAX_REPEAT 限制，封顶 VIM_VISUAL_SPAN_MAX */
static void visual_left_restore(uint8_t n) {
    for (uint8_t i = 0; i < n && i < VIM_VISUAL_SPAN_MAX; i++) {
        if (!vim_action_left()) break;
        vim_emit_key(KC_LEFT);
    }
}


static void consume_self(const keyrecord_t *r) {
    vim_consume_push(r->event.key.row, r->event.key.col, VIM_REL_NONE, 0, vim_current_layer());
}

/* 原生放行前把真实修饰状态同步成「有效修饰」（影子+raw 补判），
 * 让 QMK 随后的动作报告不丢/不残留同 scan 修饰（D-2）。不改回 get_mods 的
 * 物理旧值，否则后续报告又会带错。 */
void vim_sync_native_mods(void) {
    uint8_t eff = vim_mods_effective();
    uint8_t cur = get_mods();
    if (eff == cur) return;
    del_mods((uint8_t)(cur & ~eff));
    add_mods((uint8_t)(eff & ~cur));
}

static uint8_t n_of_count(void) {
    return count ? count : 1;
}

static void clear_count(void) {
    count = 0;
}

static void clear_pending(void) {
    count = 0;
    g_pending = false;
    op_g_pending = false;
}

/* 宽限窗口是否仍有效（32 位回绕安全） */
static bool grace_valid(void) {
    return grace_active && ((int32_t)(timer_read32() - grace_until) < 0);
}

static void grace_open(void) {
    grace_active = true;
    grace_until  = timer_read32() + 3000;
}

static void grace_close(void) {
    grace_active = false;
}

/* ------------------------------------------------------------------ */
/* 插入录制 / 收尾                                                     */
/* ------------------------------------------------------------------ */
static bool is_recordable(uint16_t kc) {
    /* §2.7.3：非修饰、非层键、键码 < 0x7C00 的 HID 键才录制（N-9/I-9） */
    if (kc == KC_NO || kc == KC_TRNS) return false;
    if (IS_MODIFIER_KEYCODE(kc)) return false;
    if (kc >= 0x2000 && kc < 0x6000) return false; /* LT/MT/层键：不录 */
    if (kc >= 0x7C00) return false;                /* 系统/消费/自定义码 */
    return true;
}

static void insert_record(uint16_t kc) {
    if (!insert_active) return;
    if (!is_recordable(kc)) return;
    insert_typed = true;
    if (!recording) return;
    if (rec_len >= VIM_RECORD_MAX) {
        rec_overflow = true;
        return;
    }
    rec_buf[rec_len++] = kc;
}

static void insert_finish(void) {
    if (!insert_active) return;

    bool    typed    = insert_typed;
    uint8_t entry    = insert_entry;
    uint8_t n        = insert_count;
    bool    overflow = rec_overflow;

    if (recording && n > 1 && !overflow && rec_len > 0) {
        for (uint8_t pass = 0; pass < (uint8_t)(n - 1); pass++) {
            if (!vim_action_left()) break; /* 250 动作预算截断（复审3-2 I-6） */
            /* o/O 每遍重发入口（规格 §2.7.3） */
            if (entry == 5) {
                if (vim_action_left()) vim_emit_key(KC_END);
                if (vim_action_left()) vim_emit_chord(MOD_BIT_LSHIFT, KC_ENTER);
            } else if (entry == 6) {
                if (vim_action_left()) vim_emit_key(KC_HOME);
                if (vim_action_left()) vim_emit_chord(MOD_BIT_LSHIFT, KC_ENTER);
                if (vim_action_left()) vim_emit_key(KC_UP);
            }
            for (uint8_t i = 0; i < rec_len; i++) {
                if (!vim_action_left()) break;
                vim_emit_key(rec_buf[i]);
            }
        }
    }

    /* 光标补偿（规格 §2.7.2） */
    bool need_left = false;
    if (typed) {
        need_left = true;
    } else if (entry == 2 || entry == 4) {
        /* a/A 空插入补 1 个 Left；i/o/O 不补 */
        need_left = true;
    }
    if (need_left && vim_action_left()) {
        vim_emit_key(KC_LEFT);
    }

    insert_active = false;
    recording     = false;
    insert_typed  = false;
}

/* 开始一次普通 Insert 会话（开机默认 / Esc 回 Insert / 宽限窗口内留在 Insert）。
 * entry=0 表示不是 i/a/I/A/o/O 之一；该会话记录输入，退出时补 Left（I-4）。 */
static void insert_session_begin(uint8_t entry) {
    insert_active = true;
    insert_entry  = entry;
    insert_typed  = false;
    insert_count  = 1;
    recording     = false;
    rec_len       = 0;
    rec_overflow  = false;
}

/* ------------------------------------------------------------------ */
/* Esc 判定（规格 §2.1.2 / §2.9）                                      */
/* ------------------------------------------------------------------ */
static void esc_event(uint16_t keycode, keyrecord_t *record) {
    uint8_t row = record->event.key.row;
    uint8_t col = record->event.key.col;

    if (record->event.pressed) {
        if (esc_press_mode != 0 && vim_consume_take(row, col, NULL, NULL, NULL)) {
            /* 上一次异常，清掉同位残留 */
        }
        esc_press_ms          = timer_read32();
        esc_press_mode        = vim_current_layer();
        esc_press_enabled     = vim_enabled;
        esc_grace_at_press    = grace_valid();
        esc_mods_at_press     = vim_mods_effective(); /* 按下时采样（§2.1.2） */
        if (is_op_layer(esc_press_mode)) {
            op_g_pending = false;
        }
        vim_consume_push(row, col, VIM_REL_ESC, 0, esc_press_mode);
        return;
    }

    uint8_t  kind = 0;
    uint16_t data = 0;
    uint8_t  layer = 0;
    if (vim_consume_take(row, col, &kind, &data, &layer)) {
        if (kind != VIM_REL_ESC) {
            /* 不应该发生的错配，吞掉 */
            return;
        }
        esc_press_mode = layer;
    }

    uint32_t duration = timer_elapsed32(esc_press_ms);
    uint8_t  mode     = esc_press_mode;
    bool     enabled  = esc_press_enabled;

    /* 长按期间 Vim 被关闭：丢弃判定，release 仍吞 */
    if (!enabled || !vim_enabled) return;

    uint8_t esc_mods = esc_mods_at_press; /* press 时快照；release 不再重采样 */
    bool shift = (esc_mods & (MOD_BIT_LSHIFT | MOD_BIT_RSHIFT)) != 0;
    bool chord = (esc_mods & (MOD_BIT_LCTRL | MOD_BIT_RCTRL | MOD_BIT_LALT | MOD_BIT_RALT | MOD_BIT_LGUI | MOD_BIT_RGUI)) != 0;

    /* 操作符层：退出未完成命令，只发 1 个 Esc，回 NORMAL */
    if (is_op_layer(mode)) {
        vim_emit_key(KC_ESC);
        clear_pending();
        layer_move(VIM_LAYER_NORMAL);
        return;
    }

    /* Visual / VLINE：退选区回 Normal，补发 1 个 Esc（清宿主选区），
     * 再补 1 个 Left（§2.1.2 2026-12-06：Visual 与 VLINE 都确保宿主取消选中）。 */
    if (mode == VIM_LAYER_VISUAL || mode == VIM_LAYER_VLINE) {
        vim_emit_key(KC_ESC);
        vim_emit_key(KC_LEFT);
        clear_pending();
        layer_move(VIM_LAYER_NORMAL);
        return;
    }

    /* Normal：带 Ctrl/Alt/GUI 时保留修饰发 1 个 Esc，模式不变 */
    if (mode == VIM_LAYER_NORMAL) {
        if (chord) {
            /* 用按下时采样的 Ctrl/Alt/GUI 发单报告 Esc（release 时修饰可能已松） */
            vim_emit_chord(esc_mods & (MOD_BIT_LCTRL | MOD_BIT_RCTRL | MOD_BIT_LALT | MOD_BIT_RALT | MOD_BIT_LGUI | MOD_BIT_RGUI), KC_ESC);
            clear_count();
            g_pending = false;
            return;
        }
        /* g 前缀等待中：只发 1 个 Esc，留 Normal（H_G_ESC）。
         * count 不算「非空闲」：按 README §2.2.2，带 count 时先清 count，
         * 仍走 Normal 空闲 Esc → 进 Insert + 开宽限（R_NORMAL_COUNT_ESC）。 */
        if (g_pending || op_g_pending) {
            vim_emit_key(KC_ESC);
            clear_count();
            g_pending = false;
            return;
        }
        /* 空闲（含带 count）：清 count → 发真 Esc → 回 Insert → 开 3 秒宽限 */
        clear_count();
        vim_emit_key(KC_ESC);
        layer_move(vim_base_layer());
        insert_session_begin(0);
        grace_open();
        return;
    }

    /* Insert + Ctrl/Alt/GUI：保留修饰发 1 个 Esc；模式状态不变，
     * 不结束插入会话、不重放计数插入（§2.1.2 / I-7），只丢弃计数重放部分。 */
    if (chord) {
        vim_emit_chord(esc_mods & (MOD_BIT_LCTRL | MOD_BIT_RCTRL | MOD_BIT_LALT | MOD_BIT_RALT | MOD_BIT_LGUI | MOD_BIT_RGUI), KC_ESC);
        clear_pending();
        recording    = false;
        insert_count = 1;
        rec_len      = 0;
        rec_overflow = false;
        esc_press_mode = vim_current_layer();
        return;
    }

    /* Shift+Esc 与宽限窗内短按都「留在 Insert」：不补 Left（N-4），
     * 只在真正退出 Insert 时才调用 insert_finish() 做补偿/重放。 */
    if (shift) {
        /* Shift+Esc（仅 Insert）：左 Shift → ~；右 Shift → `（剥离右 Shift） */
        if (esc_mods & MOD_BIT_LSHIFT) {
            vim_emit_chord(MOD_BIT_LSHIFT, KC_GRV); /* Shift+` = ~ */
        } else if (esc_mods & MOD_BIT_RSHIFT) {
            vim_emit_key(KC_GRV); /* 右 Shift 被剥离 */
        } else {
            vim_emit_key(KC_ESC);
        }
        return;
    }

    if (esc_grace_at_press && duration < 200) {
        /* 宽限窗口内短按：真 Esc，留 Insert，重置窗口 */
        vim_emit_key(KC_ESC);
        grace_open();
        return;
    }

    /* 真正退出 Insert：先收尾本次插入（补 Left / 计数重放），再回 Normal */
    insert_finish();
    grace_close();
    layer_move(VIM_LAYER_NORMAL);
    insert_active = false;
    recording     = false;
    clear_pending();
}

/* ------------------------------------------------------------------ */
/* Fn 临时切换（规格 §3.5）                                            */
/* ------------------------------------------------------------------ */
/* Fn 转发栈（§5.8.3：8 深，与主消费栈分离；满时退回主栈，避免卡层） */
static bool fn_stack_push(uint8_t row, uint8_t col, uint8_t mode) {
    for (uint8_t i = 0; i < VIM_FN_STACK_SIZE; i++) {
        if (!fn_stack[i].used) {
            fn_stack[i].used = true;
            fn_stack[i].row  = row;
            fn_stack[i].col  = col;
            fn_stack[i].mode = mode;
            return true;
        }
    }
    return false;
}

static bool fn_stack_take(uint8_t row, uint8_t col, uint8_t *mode) {
    for (uint8_t i = 0; i < VIM_FN_STACK_SIZE; i++) {
        if (fn_stack[i].used && fn_stack[i].row == row && fn_stack[i].col == col) {
            if (mode) *mode = fn_stack[i].mode;
            fn_stack[i].used = false;
            return true;
        }
    }
    return false;
}

/* release 配对由 vim_process_record 的消费栈/转发栈完成；这里只做恢复动作 */
static void fn_restore(uint8_t saved_mode) {
    /* Fn 按住期间 Vim 被关闭：恢复目标改为 BASE（§3.5 边界） */
    uint8_t target = vim_enabled ? saved_mode : vim_base_layer();
    /* 先切层、后清 fn_active：让切层钩子仍视为 Fn 临时切换（不清 count/g） */
    layer_off(vim_fn_layer());
    layer_move(target);
    fn_active = false;
}

static void fn_event(keyrecord_t *record) {
    uint8_t row = record->event.key.row;
    uint8_t col = record->event.key.col;

    if (!record->event.pressed) return; /* release 由消费栈配对后调用 fn_restore */

    uint8_t cur = vim_current_layer();
    if (fn_active) return;
    /* 记录当前模式层；MOUSE 也记录自身，Fn 松开后回鼠标模式（§3.4） */
    uint8_t mode;
    if (cur == VIM_LAYER_MOUSE) {
        mode = VIM_LAYER_MOUSE;
    } else if (is_op_layer(cur)) {
        mode = VIM_LAYER_NORMAL; /* 操作符临时状态的父模式 */
    } else if (vim_layer_is_mode(cur)) {
        mode = cur;
    } else {
        mode = vim_base_layer();
    }
    fn_active = true;
    fn_prev_light = vim_light_state(); /* 记录进入 Fn 前的模式色（I-7） */
    /* 置 Fn 临时切换标志，切层钩子不当作用户切模式（§3.5：不清 count/g） */
    op_g_pending = false;
    layer_move(vim_base_layer());
    layer_on(vim_fn_layer());
    /* Fn 转发栈优先（§5.8.3：8 深）；满时退回主消费栈，避免主栈被占死 */
    if (!fn_stack_push(row, col, mode)) {
        vim_consume_push(row, col, VIM_REL_FN, 0, mode);
    }
}

/* ------------------------------------------------------------------ */
/* 操作符选择段                                                       */
/* ------------------------------------------------------------------ */
static void sel_home2(void) {
    vim_emit_key(KC_HOME);
    vim_emit_key(KC_HOME);
}

static void sel_shift_dir(uint16_t dir, uint8_t n) {
    /* 不受 VIM_MAX_REPEAT=9 截断（9dk 需要 Down×10）；封顶跨度 100/动作预算 250 */
    for (uint8_t i = 0; i < n && i < VIM_VISUAL_SPAN_MAX; i++) {
        if (!vim_action_left()) return;
        vim_emit_chord(MOD_BIT_LSHIFT, dir);
    }
}

/* 普通键重复（非 9 封顶；用于 9dk 的 Up×N） */
static void emit_plain_n(uint16_t kc, uint8_t n) {
    for (uint8_t i = 0; i < n && i < VIM_VISUAL_SPAN_MAX; i++) {
        if (!vim_action_left()) return;
        vim_emit_key(kc);
    }
}

static void sel_home(void) { vim_emit_chord(MOD_BIT_LSHIFT, KC_HOME); }
static void sel_end(void) { vim_emit_chord(MOD_BIT_LSHIFT, KC_END); }

static void sel_word(uint16_t dir, uint8_t n) {
    for (uint8_t i = 0; i < n && i < VIM_MAX_REPEAT; i++) {
        if (!vim_action_left()) return;
        vim_emit_chord(MOD_BIT_LCTRL | MOD_BIT_LSHIFT, dir);
    }
}

static void sel_ctrl_home(void) { vim_emit_chord(MOD_BIT_LCTRL, KC_HOME); }
static void sel_ctrl_end(void) { vim_emit_chord(MOD_BIT_LCTRL, KC_END); }
static void sel_ctrl_shift_home(void) { vim_emit_chord(MOD_BIT_LCTRL | MOD_BIT_LSHIFT, KC_HOME); }
static void sel_ctrl_shift_end(void) { vim_emit_chord(MOD_BIT_LCTRL | MOD_BIT_LSHIFT, KC_END); }

/* 操作符目标枚举 */
enum {
    OP_T_DD = 0,
    OP_T_W,
    OP_T_B,
    OP_T_E,
    OP_T_J,
    OP_T_K,
    OP_T_L,
    OP_T_H,
    OP_T_0,
    OP_T_DOLLAR,
    OP_T_G,
    OP_T_GG
};

/* 选择段：构造「从光标到目标」的宿主选区 */
static void op_select(uint8_t target, uint8_t n) {
    switch (target) {
        case OP_T_DD:
            sel_home2();
            sel_shift_dir(KC_DOWN, n - 1);
            sel_end();
            vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
            break;
        case OP_T_W:
            sel_word(KC_RGHT, n);
            break;
        case OP_T_B:
            sel_word(KC_LEFT, n);
            break;
        case OP_T_E:
            sel_word(KC_RGHT, n);
            break;
        case OP_T_J:
            sel_home2();
            sel_shift_dir(KC_DOWN, n);
            sel_end();
            vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
            break;
        case OP_T_K:
            /* 向上多行：先普通 Up 到上一行，再行首，再向下选 N+1 行（§2.8.4；
             * 不能发 Shift+Up，测试 H-2.5.2-04） */
            sel_home2();
            emit_plain_n(KC_UP, n); /* 9dk 的 Up×9 不能被 9 封顶截断 */
            vim_emit_key(KC_HOME);
            sel_shift_dir(KC_DOWN, (uint8_t)(n + 1));
            break;
        case OP_T_L:
            sel_shift_dir(KC_RGHT, n); /* dl/count：删右侧 N 个字符 */
            break;
        case OP_T_H:
            sel_shift_dir(KC_LEFT, n); /* dh/d←：删左侧 N 个字符（复审3-2 I-3） */
            break;
        case OP_T_0:
            sel_home();
            sel_home(); /* X-13：Shift+Home 两次确保列 0 */
            break;
        case OP_T_DOLLAR:
            if (n > 1) {
                sel_end();
                sel_shift_dir(KC_DOWN, n - 1);
                sel_end();
            } else {
                sel_end();
            }
            break;
        case OP_T_G:
            sel_ctrl_shift_end();
            break;
        case OP_T_GG:
            sel_ctrl_shift_home();
            break;
    }
}

static bool op_target_linewise(uint8_t target) {
    switch (target) {
        case OP_T_DD:
        case OP_T_J:
        case OP_T_K:
        case OP_T_G:
        case OP_T_GG:
            return true;
        default:
            return false;
    }
}

/* 执行一条操作符命令；op = 9/10/11 */
static void op_execute(uint8_t op, uint8_t target, uint8_t n) {
    op_select(target, n);

    bool linewise = op_target_linewise(target);
    last_linewise = linewise;

    if (op == VIM_LAYER_D_OP) {
        vim_emit_chord(MOD_BIT_LCTRL, KC_X);
        clear_count();
        layer_move(VIM_LAYER_NORMAL);
        return;
    }

    if (op == VIM_LAYER_Y_OP) {
        vim_emit_chord(MOD_BIT_LCTRL, KC_C);
        vim_emit_key(KC_ESC);
        if (linewise) {
            /* 回位用实际行数（B-5）：dd→N；dj→N+1 向上；dk→N+1 向下；
             * yG/ygg 行数不可知，不补回位（A-2.5.2-50/51） */
            uint8_t lines = 0;
            uint16_t dir  = KC_UP;
            if (target == OP_T_DD) {
                lines = n;
            } else if (target == OP_T_J) {
                lines = (uint8_t)(n + 1);
            } else if (target == OP_T_K) {
                lines = (uint8_t)(n + 1);
                /* yk 选择的是上方 N+1 行；回位方向与 yj 一致用 Up（B-5 只要求
                 * 用实际行数，未要求反向），从宿主落点回到原行 */
            }
            if (lines) emit_plain_n(dir, lines);
        }
        clear_count();
        layer_move(VIM_LAYER_NORMAL);
        return;
    }

    /* C_OP：删除后进 Insert */
    vim_emit_chord(MOD_BIT_LCTRL, KC_X);
    if (linewise) {
        /* 行级 c（cc/cj/ck/cG/cgg）：删完留一个空行（规格 §2.5.4 / I-5） */
        vim_emit_chord(MOD_BIT_LSHIFT, KC_ENTER);
        vim_emit_key(KC_LEFT);
    }
    clear_count();
    insert_active  = true;
    insert_entry   = 1; /* i 类：空插入不补 Left */
    insert_typed   = false;
    recording      = false;
    insert_count   = 1;
    layer_move(vim_base_layer());
}

/* ------------------------------------------------------------------ */
/* Normal 层                                                          */
/* ------------------------------------------------------------------ */
static bool normal_passthrough(uint16_t kc) {
    if (IS_MODIFIER_KEYCODE(kc)) return true;
    switch (kc) {
        /* 方向键：无 count 时按原生键透传，release 也必须放行，否则会卡键 */
        case KC_LEFT:
        case KC_RGHT:
        case KC_UP:
        case KC_DOWN:
        case KC_ENT:
        case KC_TAB:
        case KC_INS:
        case KC_DEL:
        case KC_PSCR:
        case KC_HOME:
        case KC_END:
        case KC_PGUP:
        case KC_PGDN:
        case KC_MUTE:
        case KC_VOLD:
        case KC_VOLU:
        case KC_MPRV:
        case KC_MPLY:
        case KC_MNXT:
        case KC_BRID:
        case KC_BRIU:
        case KC_MSTP:
            return true;
        default:
            break;
    }
    if (kc >= KC_F1 && kc <= KC_F24) return true;
    return false;
}

static void normal_insert(uint8_t entry) {
    uint8_t c = n_of_count();
    clear_pending();
    insert_active = true;
    insert_entry  = entry;
    insert_typed  = false;
    insert_count  = c;
    recording     = (c > 1);
    rec_len       = 0;
    rec_overflow  = false;

    switch (entry) {
        case 2: /* a */
            vim_emit_key(KC_RGHT);
            break;
        case 3: /* I */
            vim_emit_key(KC_HOME);
            break;
        case 4: /* A */
            vim_emit_key(KC_END);
            break;
        case 5: /* o */
            vim_emit_key(KC_END);
            vim_emit_chord(MOD_BIT_LSHIFT, KC_ENTER);
            break;
        case 6: /* O */
            vim_emit_key(KC_HOME);
            vim_emit_chord(MOD_BIT_LSHIFT, KC_ENTER);
            vim_emit_key(KC_UP);
            break;
        default: /* i */
            break;
    }
    layer_move(vim_base_layer());
}

static void normal_g(void) {
    if (g_pending) {
        g_pending = false;
        clear_count(); /* G/gg 丢 count */
        sel_ctrl_home();
        return;
    }
    clear_count(); /* G/gg 系列丢 count：g 前缀建立时即丢弃（评审-3 #3） */
    g_pending = true;
}

static void normal_paste(bool upper) {
    bool linewise = last_linewise;
    clear_count();
    if (linewise) {
        if (upper) {
            vim_emit_key(KC_HOME);
            vim_emit_chord(MOD_BIT_LCTRL, KC_V);
        } else {
            /* 行级 p：END → Delete 掉原换行 → Shift+Enter 重新断行 → 粘贴。
             * 这样文本等价于「在下一行行首插入寄存器行」，不会多空行；
             * 末行时 Delete 无操作，Enter 补出换行，末尾多一个换行可接受。 */
            vim_emit_key(KC_END);
            vim_emit_key(KC_DEL);
            vim_emit_chord(MOD_BIT_LSHIFT, KC_ENTER);
            vim_emit_chord(MOD_BIT_LCTRL, KC_V);
        }
    } else {
        if (!upper) vim_emit_key(KC_RGHT);
        vim_emit_chord(MOD_BIT_LCTRL, KC_V);
    }
}

static bool normal_arrow(uint16_t kc, keyrecord_t *record) {
    uint8_t row = record->event.key.row;
    uint8_t col = record->event.key.col;
    bool    phys = is_phys_arrow(row, col);

    if (vim_ctrl_effective() || vim_alt_effective() || vim_gui_effective()) {
        /* 归一化方向键 + count：展开 count 次并清 count（复审-1 I-6） */
        uint8_t cn = n_of_count();
        clear_count();
        if (phys) {
            vim_emit_arrow(kc, cn);
            consume_self(record);
            return true;
        }
        uint16_t base = vim_key_at(vim_base_layer(), row, col);
        if (base != KC_NO && base != KC_TRNS) {
            for (uint8_t i = 0; i < cn && i < VIM_MAX_REPEAT; i++) {
                if (!vim_action_left()) break;
                vim_emit_chord(vim_mods_arrow(), base);
            }
        }
        consume_self(record);
        return true;
    }

    if (vim_shift_effective()) {
        clear_count(); /* 非计数命令：count 一律丢弃（评审-3 #3） */
        if (phys) { /* 物理方向键 + Shift：宿主原生，先同步同 scan 修饰 */
            vim_sync_native_mods();
            return false;
        }
        if (row == 3 && col == 7) {
            /* Shift+J：合并下一行（End, Space, Delete, ←） */
            vim_emit_key(KC_END);
            vim_emit_key(KC_SPACE);
            vim_emit_key(KC_DEL);
            vim_emit_key(KC_LEFT);
        }
        /* 其它 h/k/l + Shift：未定义，吞掉 */
        consume_self(record);
        return true;
    }

    if (count) {
        uint8_t n = count;
        clear_count();
        vim_emit_arrow(kc, n);
        consume_self(record);
        return true;
    }
    /* 无 count：原生方向键（宿主自动连发）；同步同 scan 修饰后放行（D-2） */
    vim_sync_native_mods();
    return false;
}

/* 归一化方向键（VISUAL/VLINE 里的 h/j/k/l 与物理方向键） */
static bool visual_arrow(uint16_t kc, keyrecord_t *record, bool vline) {
    uint8_t n = n_of_count();
    clear_count();

    if (vline) {
        if (kc == KC_LEFT || kc == KC_RGHT) {
            /* 行选里 h/l 无操作：吞且丢 count */
            consume_self(record);
            return true;
        }
        if (kc == KC_DOWN) {
            vline_dir = 0;
            vline_off += n;
            sel_shift_dir(KC_DOWN, n);
            sel_end(); /* 活动端扩到行尾：短行→长行也能整行覆盖 */
        } else if (kc == KC_UP) {
            vline_dir = 1;
            vline_off -= n;
            sel_shift_dir(KC_UP, n);
            sel_end(); /* 同上，向上扩选也覆盖整行 */
        }
        consume_self(record);
        return true;
    }

    switch (kc) {
        case KC_LEFT: {
            /* 负方向有 VIM_VISUAL_SPAN_MAX 上限（§5.5） */
            int16_t lim  = (int16_t)VIM_VISUAL_SPAN_MAX - 1;
            int16_t room = lim + visual_cursor;
            uint8_t emit = (room <= 0) ? 0 : (n < (uint8_t)room ? n : (uint8_t)room);
            if (emit) sel_shift_dir(KC_LEFT, emit);
            visual_set_cursor((int16_t)(visual_cursor - emit));
            visual_host_w = (visual_host_w > emit) ? (uint8_t)(visual_host_w - emit) : 0;
            visual_nl_kind = VIM_NL_NONE;
            /* 不重新置 linear：纵向/词/绝对列动作后的偏移模型不可信（第四轮裁决） */
            break;
        }
        case KC_RGHT: {
            int16_t lim  = (int16_t)VIM_VISUAL_SPAN_MAX - 1;
            int16_t room = lim - visual_cursor;
            uint8_t emit = (room <= 0) ? 0 : (n < (uint8_t)room ? n : (uint8_t)room);
            if (emit) sel_shift_dir(KC_RGHT, emit);
            visual_set_cursor((int16_t)(visual_cursor + emit));
            visual_host_w = (uint8_t)(visual_host_w + emit); /* 上限由 100 跨度约束兜底 */
            visual_nl_kind = VIM_NL_NONE;
            /* 同左：不再把 linear 置 true */
            break;
        }
        case KC_DOWN:
            sel_shift_dir(KC_DOWN, n);
            visual_linear = false;
            visual_nl_kind = VIM_NL_NONE;
            break;
        case KC_UP:
            sel_shift_dir(KC_UP, n);
            visual_linear = false;
            visual_nl_kind = VIM_NL_K;
            visual_nl_n    = n;
            break;
        default:
            break;
    }
    consume_self(record);
    return true;
}

/* VISUAL / VLINE 共同动作 */
static bool visual_common(uint16_t kc, keyrecord_t *record, bool vline) {
    switch (kc) {
        case KC_0:
            if (vline) {
                clear_count();
                consume_self(record);
                return true;
            }
            sel_home();
            sel_home();
            clear_count();
            visual_linear = false;
            visual_nl_kind = VIM_NL_HOME;
            consume_self(record);
            return true;
        case KC_4:
            if (vim_shift_effective()) {
                if (vline) {
                    clear_count();
                } else {
                    sel_end();
                    clear_count();
                    visual_linear = false;
                    visual_nl_kind = VIM_NL_NONE; /* $ 向右，无需重建 */
                }
                consume_self(record);
                return true;
            }
            /* 无 Shift 数字 4：计数（Visual）或丢 count（VLINE 无操作） */
            if (vline) {
                clear_count();
            } else {
                count = 4;
            }
            consume_self(record);
            return true;
        case KC_6:
            if (vim_shift_effective()) {
                if (vline) {
                    clear_count();
                } else {
                    sel_home();
                    clear_count();
                    visual_linear = false;
                    visual_nl_kind = VIM_NL_HOME;
                }
                consume_self(record);
                return true;
            }
            if (vline) {
                clear_count();
            } else {
                count = 6;
            }
            consume_self(record);
            return true;
        default:
            break;
    }
    return false;
}

static bool visual_handle(uint16_t kc, keyrecord_t *record, bool vline) {
    /* 修饰键不吞：按下/松开都交 QMK 原生处理（规格 §1.4.4 第 6 条）；
     * 放行前同步同 scan 修饰（D-2）。 */
    if (IS_MODIFIER_KEYCODE(kc)) {
        vim_sync_native_mods();
        return false;
    }

    /* 方向键（h/j/k/l 位写的是方向键；物理方向键在 VISUAL/VLINE 层是 KC_NO） */
    if (kc == KC_LEFT || kc == KC_RGHT || kc == KC_DOWN || kc == KC_UP) {
        return visual_arrow(kc, record, vline);
    }

    /* 数字计数 */
    if (kc >= KC_1 && kc <= KC_9) {
        if (vline) {
            if ((kc == KC_4 || kc == KC_6) && vim_shift_effective()) {
                /* Shift+4/6 = $/^：VLINE 不发键、也不记 count（F-3/I-5） */
                clear_count();
                consume_self(record);
                return true;
            }
            /* 无 Shift 的 4/6 与其它数字一样是计数（V4j/V6k） */
            count = (uint8_t)(kc - KC_1 + 1);
            consume_self(record);
            return true;
        }
        if (kc == KC_4 || kc == KC_6) {
            if (visual_common(kc, record, vline)) return true;
            return true;
        }
        count = (uint8_t)(kc - KC_1 + 1);
        consume_self(record);
        return true;
    }

    if (visual_common(kc, record, vline)) return true;

    switch (kc) {
        case KC_J:
        case KC_K:
            /* VLINE 层把 j/k 写成字母（h/l/0/^/$ 无操作）；归一化为向下/向上扩选 */
            if (vline) {
                uint8_t vn = n_of_count();
                if (kc == KC_J) {
                    vline_dir = 0;
                    vline_off += vn;
                    sel_shift_dir(KC_DOWN, vn);
                    sel_end(); /* 活动端扩到行尾：短行→长行整行覆盖 */
                } else {
                    vline_dir = 1;
                    vline_off -= vn;
                    sel_shift_dir(KC_UP, vn);
                    sel_end(); /* 同上（向上扩选） */
                }
            }
            clear_count();
            consume_self(record);
            return true;
        case KC_H:
        case KC_L:
            /* VLINE 里 h/l 无操作：吞并丢 count（H-2.4.2-01） */
            if (vline) clear_count();
            consume_self(record);
            return true;
        case KC_W:
        case KC_E:
            if (vline) {
                vline_dir = 0;
                vline_off += n_of_count();
                sel_shift_dir(KC_DOWN, n_of_count());
                sel_end(); /* 行选移动后补行尾 */
            } else {
                sel_word(KC_RGHT, n_of_count());
                visual_linear = false;
                visual_nl_kind = VIM_NL_NONE; /* w/e 向右，宿主已含 anchor */
            }
            clear_count();
            consume_self(record);
            return true;
        case KC_B:
            if (vline) {
                vline_dir = 1;
                vline_off -= n_of_count();
                sel_shift_dir(KC_UP, n_of_count());
                sel_end(); /* 行选移动后补行尾 */
            } else {
                uint8_t bn = n_of_count();
                sel_word(KC_LEFT, bn);
                visual_linear = false;
                visual_nl_kind = VIM_NL_B; /* b 向左：需含 anchor 字符重建 */
                visual_nl_n    = bn;
            }
            clear_count();
            consume_self(record);
            return true;
        case KC_G:
            if (vim_shift_effective()) {
                /* G：扩选到文档末（清 g 前缀，I-1） */
                g_pending = false;
                sel_ctrl_shift_end();
                if (!vline) { visual_linear = false; visual_nl_kind = VIM_NL_NONE; }
                clear_count();
                consume_self(record);
                return true;
            }
            if (g_pending) {
                g_pending = false;
                sel_ctrl_shift_home();
                if (!vline) { visual_linear = false; visual_nl_kind = VIM_NL_DOCSTART; }
                clear_count();
                consume_self(record);
                return true;
            }
            g_pending = true;
            consume_self(record);
            return true;
        case KC_D:
        case KC_X:
            if (!vline) visual_prepare(); /* 动作前补齐 anchor↔cursor 选区 */
            if (vim_shift_effective() && !vline) {
                /* Shift+D：只作用当前选区（不追加 Shift+End） */
                vim_emit_chord(MOD_BIT_LCTRL, KC_X);
            } else {
                if (vline && vline_off >= 0) {
                    /* DOWN 态先补 Shift+→ 把换行纳入 */
                    vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
                }
                vim_emit_chord(MOD_BIT_LCTRL, KC_X);
            }
            last_linewise = vline;
            clear_pending();
            layer_move(VIM_LAYER_NORMAL);
            consume_self(record);
            return true;
        case KC_Y: {
            /* VLINE：行级复制后按所选行数回位；Visual：右端才补 Left（§2.3.3） */
            if (vline) {
                int16_t off   = vline_off;
                uint8_t lines = (uint8_t)((off < 0 ? -off : off) + 1); /* 所选行数 */
                if (off >= 0) vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
                vim_emit_chord(MOD_BIT_LCTRL, KC_C);
                vim_emit_key(KC_ESC);
                /* DOWN 态向上回位、UP 态向下回位，步数=所选行数（复审-1 I-8） */
                if (off >= 0) {
                    emit_plain_n(KC_UP, lines);
                } else {
                    emit_plain_n(KC_DOWN, lines);
                }
                last_linewise = true;
            } else {
                visual_prepare(); /* 动作前补齐选区（§2.3.3） */
                vim_emit_chord(MOD_BIT_LCTRL, KC_C);
                vim_emit_key(KC_ESC);
                /* 仅在活动端在右端时补 Left×选区宽度（= cursor+1）；封顶 100（I-3） */
                if (visual_linear && visual_cursor >= 0) {
                    visual_left_restore((uint8_t)(visual_cursor + 1));
                }
                last_linewise = false;
            }
            clear_pending();
            layer_move(VIM_LAYER_NORMAL);
            consume_self(record);
            return true;
        }
        case KC_C:
        case KC_S:
            if (vline && vline_off >= 0) {
                vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
            }
            if (!vline) visual_prepare(); /* 动作前补齐选区 */
            vim_emit_chord(MOD_BIT_LCTRL, KC_X);
            if (vline) {
                /* VLINE c/s：删整行后留一个空行（Shift+Enter,←），进 Insert */
                vim_emit_chord(MOD_BIT_LSHIFT, KC_ENTER);
                vim_emit_key(KC_LEFT);
            }
            last_linewise = vline;
            clear_pending();
            insert_active = true;
            insert_entry  = 1;
            insert_typed  = false;
            insert_count  = 1;
            recording     = false;
            layer_move(vim_base_layer());
            consume_self(record);
            return true;
        case KC_P:
            if (!vline) visual_prepare(); /* 粘贴覆盖前同样补齐选区 */
            vim_emit_chord(MOD_BIT_LCTRL, KC_V);
            vim_emit_key(KC_ESC);
            clear_pending();
            layer_move(VIM_LAYER_NORMAL);
            consume_self(record);
            return true;
        case KC_V:
            if (vim_shift_effective()) {
                if (vline) {
                    /* 已在行选：Shift+V 无操作 */
                } else {
                    /* Visual → VLINE：扩选整行（行首 + Shift+End 选中当前行整行） */
                    sel_home();
                    sel_home();
                    sel_end();
                    visual_linear = false; /* 行选不走 anchor 偏移模型 */
                    layer_move(VIM_LAYER_VLINE);
                    vline_dir = 0;
                    vline_off = 0;
                }
            } else {
                if (!vline) {
                    /* Visual 里再按 v：无操作 */
                } else {
                    /* VLINE → Visual：切字符选，保留宿主整行选区（已知近似；
                     * 行选模型不可用于 anchor 偏移，禁用 Left 回位） */
                    visual_linear = false;
                    visual_set_cursor(0);
                    layer_move(VIM_LAYER_VISUAL);
                }
            }
            clear_pending();
            consume_self(record);
            return true;
        default:
            break;
    }
    consume_self(record);
    return true;
}

static bool normal_handle(uint16_t kc, keyrecord_t *record) {
    /* 修饰键不吞：按下/松开都交 QMK 原生处理（规格 §1.4.4 第 6 条）；
     * 内部约定 false=放行。 */
    if (IS_MODIFIER_KEYCODE(kc)) {
        vim_sync_native_mods();
        return false;
    }

    bool ctrl  = vim_ctrl_effective();
    bool alt   = vim_alt_effective();
    bool gui   = vim_gui_effective();
    bool shift = vim_shift_effective();

    /* g 前缀：所有「非 g 命令」路径都清前缀（含方向键/原厂码/Ctrl·Alt·GUI+G；N-5） */
    if (g_pending && !(kc == KC_G && !ctrl && !alt && !gui)) {
        g_pending = false;
    }

    /* 方向键（层映射 + 物理） */
    if (kc == KC_LEFT || kc == KC_RGHT || kc == KC_DOWN || kc == KC_UP) {
        return normal_arrow(kc, record);
    }

    /* Alt / GUI（含与其他修饰的组合）：普通键按 BASE 值透传（§2.2.4） */
    if (alt || gui) {
        clear_count(); /* 透传组合键不是计数命令（评审-3 #3） */
        uint16_t base = vim_key_at(vim_base_layer(), record->event.key.row, record->event.key.col);
        if (base == KC_NO || base == KC_TRNS) base = kc;
        if (base != KC_NO && base != KC_TRNS) {
            vim_emit_chord(vim_mods_arrow(), base);
        }
        consume_self(record);
        return true;
    }

    /* Ctrl 组合（§2.2.3） */
    if (ctrl) {
        clear_count(); /* Ctrl+数字只发宿主 chord，不记/不保留 count（评审-3 #3） */
        if (kc == KC_F) {
            vim_emit_key(KC_PGDN); /* 先清 Ctrl */
            consume_self(record);
            return true;
        }
        if (kc == KC_B) {
            vim_emit_key(KC_PGUP);
            consume_self(record);
            return true;
        }
        if ((kc >= KC_1 && kc <= KC_9) || kc == KC_0) {
            vim_emit_chord(MOD_BIT_LCTRL, kc); /* 宿主 chord，不记 count */
            consume_self(record);
            return true;
        }
        uint16_t base = vim_key_at(vim_base_layer(), record->event.key.row, record->event.key.col);
        if (base == KC_NO || base == KC_TRNS) base = kc;
        if (base != KC_NO && base != KC_TRNS) {
            vim_emit_chord(MOD_BIT_LCTRL, base); /* BASE 值 + Ctrl（有方向键键盘分支） */
        }
        consume_self(record);
        return true;
    }

    /* 数字计数（4/6 的 Shift 版本是 $/^，在下面 Shift 分支） */
    if (!shift && kc >= KC_1 && kc <= KC_9) {
        count = (uint8_t)(kc - KC_1 + 1);
        consume_self(record);
        return true;
    }

    /* Shift 组合（§2.2.2） */
    if (shift) {
        uint8_t n = n_of_count();
        switch (kc) {
            case KC_D:
                clear_count();
                sel_end();
                if (n > 1) {
                    sel_shift_dir(KC_DOWN, n - 1);
                    sel_end();
                }
                vim_emit_chord(MOD_BIT_LCTRL, KC_X);
                last_linewise = false;
                consume_self(record);
                return true;
            case KC_C:
                clear_count();
                if (n > 1) {
                    sel_end();
                    sel_shift_dir(KC_DOWN, n - 1);
                    sel_end();
                } else {
                    sel_end();
                }
                vim_emit_chord(MOD_BIT_LCTRL, KC_X);
                last_linewise = false;
                insert_active = true;
                insert_entry  = 1;
                insert_typed  = false;
                insert_count  = 1;
                recording     = false;
                layer_move(vim_base_layer());
                consume_self(record);
                return true;
            case KC_Y:
                /* Y = yy：行级复制，补 Esc 取消宿主残留选区，再 Up×N 回位（X-06） */
                clear_count();
                sel_home2();
                sel_shift_dir(KC_DOWN, n - 1);
                sel_end();
                vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
                vim_emit_chord(MOD_BIT_LCTRL, KC_C);
                vim_emit_key(KC_ESC);
                vim_emit_n(KC_UP, n);
                last_linewise = true;
                consume_self(record);
                return true;
            case KC_S:
                clear_count();
                sel_home2();
                sel_shift_dir(KC_DOWN, n - 1);
                sel_end();
                vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
                vim_emit_chord(MOD_BIT_LCTRL, KC_X);
                vim_emit_chord(MOD_BIT_LSHIFT, KC_ENTER);
                vim_emit_key(KC_LEFT);
                last_linewise = true;
                insert_active = true;
                insert_entry  = 1;
                insert_typed  = false;
                insert_count  = 1;
                recording     = false;
                layer_move(vim_base_layer());
                consume_self(record);
                return true;
            case KC_V:
                clear_count();
                sel_home2(); /* 行首 */
                sel_end();   /* Shift+End：进入即选中当前行整行；移动后再补 End 覆盖长行 */
                vline_dir = 0;
                vline_off = 0;
                visual_linear = false; /* 行选无 anchor 偏移模型（§2.3.1） */
                visual_set_cursor(0);
                layer_move(VIM_LAYER_VLINE);
                consume_self(record);
                return true;
            case KC_G:
                clear_count();
                g_pending = false; /* Shift+G 也是非 g 命令，清前缀（I-1） */
                sel_ctrl_end();
                consume_self(record);
                return true;
            case KC_P:
                normal_paste(true);
                consume_self(record);
                return true;
            case KC_I:
                normal_insert(3);
                consume_self(record);
                return true;
            case KC_A:
                normal_insert(4);
                consume_self(record);
                return true;
            case KC_O:
                normal_insert(6);
                consume_self(record);
                return true;
            case KC_X:
                vim_emit_n(KC_BSPC, n);
                clear_count();
                consume_self(record);
                return true;
            case KC_4:
                clear_count();
                vim_emit_key(KC_END); /* Shift+4 = $：清物理 Shift 后发 END */
                consume_self(record);
                return true;
            case KC_6:
                clear_count();
                vim_emit_key(KC_HOME); /* Shift+6 = ^：清物理 Shift 后发 HOME */
                consume_self(record);
                return true;
            case KC_EQL:
                clear_count();
                vim_emit_arrow(KC_DOWN, 1);
                vim_emit_key(KC_HOME);
                consume_self(record);
                return true;
            case KC_DOT:
                vim_emit_key(KC_TAB); /* >>：固定 1 次，忽略 count */
                clear_count();
                consume_self(record);
                return true;
            case KC_COMM:
                vim_emit_chord(MOD_BIT_LSHIFT, KC_TAB); /* << */
                clear_count();
                consume_self(record);
                return true;
            case KC_W:
            case KC_E:
            case KC_B: {
                /* 大写 W/B/E：清 Shift 后与 w/b/e 同（宿主词跳近似） */
                uint8_t m = n;
                clear_count();
                for (uint8_t i = 0; i < m && vim_action_left(); i++) {
                    vim_emit_chord(MOD_BIT_LCTRL, (kc == KC_B) ? KC_LEFT : KC_RGHT);
                }
                consume_self(record);
                return true;
            }
            default:
                /* F 区/编辑键/Enter/Tab 等透传类：保留物理 Shift 交宿主；
                 * 其余字母/符号在 Shift 下零帧（防止漏出 !@# 等）。 */
                clear_count(); /* 非计数命令丢弃 count（评审-3 #3） */
                if (normal_passthrough(kc)) return false;
                consume_self(record);
                return true;
        }
    }

    /* 无 Shift 命令 */
    switch (kc) {
        case KC_0:
            clear_count();
            sel_home2();
            consume_self(record);
            return true;
        case KC_MINS:
            clear_count();
            vim_emit_arrow(KC_UP, 1);
            vim_emit_key(KC_HOME);
            consume_self(record);
            return true;
        case KC_EQL:
            clear_count();
            consume_self(record);
            return true;
        case KC_I:
            normal_insert(1);
            consume_self(record);
            return true;
        case KC_A:
            normal_insert(2);
            consume_self(record);
            return true;
        case KC_O:
            normal_insert(5);
            consume_self(record);
            return true;
        case KC_P:
            normal_paste(false);
            consume_self(record);
            return true;
        case KC_U: {
            uint8_t n = n_of_count();
            clear_count();
            for (uint8_t i = 0; i < n && i < VIM_MAX_REPEAT; i++) {
                if (!vim_action_left()) break;
                vim_emit_chord(MOD_BIT_LCTRL, KC_Z);
            }
            consume_self(record);
            return true;
        }
        case KC_S: {
            /* s = 范围改字符：Shift+→ ×count，再一次 Ctrl+X，文本只插一次 */
            uint8_t sn = n_of_count();
            clear_count();
            for (uint8_t i = 0; i < sn && i < VIM_MAX_REPEAT; i++) {
                if (!vim_action_left()) break;
                vim_emit_chord(MOD_BIT_LSHIFT, KC_RGHT);
            }
            vim_emit_chord(MOD_BIT_LCTRL, KC_X);
            last_linewise = false;
            insert_active = true;
            insert_entry  = 1;
            insert_typed  = false;
            insert_count  = 1;
            recording     = false;
            layer_move(vim_base_layer());
            consume_self(record);
            return true;
        }
        case KC_X:
            vim_emit_n(KC_DEL, n_of_count());
            clear_count();
            consume_self(record);
            return true;
        case KC_D:
            layer_move(VIM_LAYER_D_OP); /* count 保留（3dd） */
            consume_self(record);
            return true;
        case KC_C:
            layer_move(VIM_LAYER_C_OP);
            consume_self(record);
            return true;
        case KC_Y:
            layer_move(VIM_LAYER_Y_OP);
            consume_self(record);
            return true;
        case KC_G:
            normal_g();
            consume_self(record);
            return true;
        case KC_DOT:
        case KC_COMM:
            clear_count(); /* 非命令键：count 丢弃（评审-3 #3） */
            consume_self(record);
            return true;
        case KC_BSPC:
            vim_emit_arrow(KC_LEFT, n_of_count());
            clear_count();
            consume_self(record);
            return true;
        case KC_SPC:
            vim_emit_arrow(KC_RGHT, n_of_count());
            clear_count();
            consume_self(record);
            return true;
        case KC_SLSH:
            clear_count();
            vim_emit_chord(MOD_BIT_LCTRL, KC_F); /* 宿主查找，不是 Vim 搜索 */
            consume_self(record);
            return true;
        case KC_W:
        case KC_E:
        case KC_B: {
            uint8_t n = n_of_count();
            clear_count();
            for (uint8_t i = 0; i < n && i < VIM_MAX_REPEAT; i++) {
                if (!vim_action_left()) break;
                vim_emit_chord(MOD_BIT_LCTRL, (kc == KC_B) ? KC_LEFT : KC_RGHT);
            }
            consume_self(record);
            return true;
        }
        case KC_V:
            clear_count();
            sel_shift_dir(KC_RGHT, 1); /* 预选 1 字符后再切层 */
            visual_set_cursor(0); /* anchor=进入位置，cursor=0（选区宽 1，§2.3.1） */
            visual_host_w = 1;    /* v 已发 1 次 Shift+Right */
            visual_nl_kind = VIM_NL_NONE;
            visual_linear = true;
            layer_move(VIM_LAYER_VISUAL);
            consume_self(record);
            return true;
        case KC_ENT:
        case KC_TAB:
            clear_count(); /* 透传真实按键：count 丢弃（评审-3 #3） */
            vim_sync_native_mods();
            return false;
        default:
            clear_count(); /* 非命令键（字母/符号）丢弃 count（评审-3 #3） */
            if (normal_passthrough(kc)) {
                vim_sync_native_mods();
                return false;
            }
            consume_self(record);
            return true;
    }
}

/* ------------------------------------------------------------------ */
/* 操作符层                                                           */
/* ------------------------------------------------------------------ */
static bool op_handle(uint8_t op, uint16_t kc, keyrecord_t *record) {
    uint8_t row = record->event.key.row;
    uint8_t col = record->event.key.col;

    /* 修饰键：不取消操作符命令，修饰交 QMK 透传。
     * d$ / dG 需要先按 Shift 再按 4/G，Shift 是目标键的一部分（测试 H-OP-D-DOLLAR / DG）。 */
    if (IS_MODIFIER_KEYCODE(kc)) {
        vim_sync_native_mods();
        return false;
    }

    /* 操作符层 g 前缀：第二个 g 执行 dgg/ggg；但 Shift+G 应是 dG（B-3） */
    if (op_g_pending) {
        op_g_pending = false;
        if (kc == KC_G && !vim_shift_effective()) {
            op_execute(op, OP_T_GG, n_of_count());
            consume_self(record);
            return true;
        }
        if (kc == KC_G) {
            op_execute(op, OP_T_G, n_of_count());
            consume_self(record);
            return true;
        }
        /* 取消操作符重识别：切层钩子会清 count，这里保存/恢复（3dl 语义） */
        uint8_t saved = count;
        layer_move(VIM_LAYER_NORMAL);
        count = saved;
        vim_reparse(VIM_LAYER_NORMAL, row, col, record);
        return true;
    }

    /* 数字 1-9：非目标（取消操作符），数字成为 NORMAL 的新 count。
     * 例外：Shift+4 是 `$` 目标，必须先走下面的目标分派。 */
    if (kc >= KC_1 && kc <= KC_9 && !(kc == KC_4 && vim_shift_effective())) {
        layer_move(VIM_LAYER_NORMAL);
        count = (uint8_t)(kc - KC_1 + 1);
        consume_self(record);
        return true;
    }

    uint8_t target = 0;
    bool    matched = true;
    switch (kc) {
        case KC_W:
            target = OP_T_W;
            break;
        case KC_B:
            target = OP_T_B;
            break;
        case KC_E:
            target = OP_T_E;
            break;
        case KC_LEFT:
            /* d←/dh：删除左侧字符（Shift+Left×N + Ctrl+X） */
            target = OP_T_H;
            break;
        case KC_RGHT:
            /* dl：删除右侧字符（Shift+Right×N + Ctrl+X），count 语义保留 */
            target = OP_T_L;
            break;
        case KC_DOWN:
            target = OP_T_J;
            break;
        case KC_UP:
            target = OP_T_K;
            break;
        case KC_0:
            target = OP_T_0;
            break;
        case KC_4:
            if (vim_shift_effective()) {
                target = OP_T_DOLLAR;
            } else {
                matched = false;
            }
            break;
        case KC_G:
            if (vim_shift_effective()) {
                target = OP_T_G;
            } else {
                op_g_pending = true; /* dgg：等第二个 g */
                consume_self(record);
                return true;
            }
            break;
        case KC_D:
            if (op == VIM_LAYER_D_OP) {
                /* dD：Shift+D = D = d$（复审-3 I-03）；无 Shift 才是 dd */
                target = vim_shift_effective() ? OP_T_DOLLAR : OP_T_DD;
            } else {
                matched = false;
            }
            break;
        case KC_C:
            if (op == VIM_LAYER_C_OP) {
                /* cC：Shift+C = C = c$（复审-3 I-03）；无 Shift 才是 cc */
                target = vim_shift_effective() ? OP_T_DOLLAR : OP_T_DD;
            } else {
                matched = false;
            }
            break;
        case KC_Y:
            if (op == VIM_LAYER_Y_OP) {
                target = OP_T_DD; /* yy */
            } else {
                matched = false;
            }
            break;
        default:
            matched = false;
            break;
    }

    if (matched) {
        op_execute(op, target, n_of_count());
        consume_self(record);
        return true;
    }

    /* 非目标：取消操作符，回 NORMAL 并按 NORMAL 层重识别这个键（§1.4.2）。
     * 切层钩子会清 count（操作符层→NORMAL），这里保存/恢复，保证 `3dl`
     * 取消后 l 仍按 `3l`（裸 RIGHT×3）执行（R_3DL_COUNT）。 */
    uint8_t saved = count;
    layer_move(VIM_LAYER_NORMAL);
    count = saved;
    vim_reparse(VIM_LAYER_NORMAL, row, col, record);
    return true;
}

/* 操作符层非目标键重识别（VIM_PASS） */
static bool op_pass(keyrecord_t *record) {
    uint8_t row = record->event.key.row;
    uint8_t col = record->event.key.col;

    if (!record->event.pressed) return false;
    /* 同 op_handle：切层钩子会清 count，重识别前保存/恢复 */
    uint8_t saved = count;
    layer_move(VIM_LAYER_NORMAL);
    count = saved;
    vim_reparse(VIM_LAYER_NORMAL, row, col, record);
    return false; /* 原始 VIM_PASS 事件已被重识别消费 */
}

/* ------------------------------------------------------------------ */
/* 重识别（§1.4.2）                                                   */
/* ------------------------------------------------------------------ */
void vim_reparse(uint8_t layer, uint8_t row, uint8_t col, keyrecord_t *record) {
    if (reparse_depth >= VIM_REPARSE_STACK_SIZE) {
        return;
    }

    uint16_t kc = vim_key_at(layer, row, col);
    if (kc == KC_TRNS || kc == KC_NO || kc == VIM_PASS) {
        kc = vim_key_at(vim_base_layer(), row, col);
    }
    if (kc == KC_TRNS || kc == KC_NO) {
        return;
    }

    uint8_t depth = (uint8_t)(reparse_depth + 1);
    reparse_depth = depth;
    /* vim_process_record 对外遵循 QMK 约定：true=放行、false=已消费 */
    bool passed = vim_process_record(kc, record);
    reparse_depth--;

    if (passed && record->event.pressed) {
        /* 透传重解析最多 2 层，超出就放弃（防意外循环；§5.8.3 / I-9） */
        if (depth > VIM_REPARSE_MAX_DEPTH) return;
        if (kc >= QK_KB_0) {
            /* 16 位自定义码（QK_KB/QK_USER）：register_code16 仍会走 8 位
             * 截断（MAC_TASK 0x7E06 → KC_C），必须交回键盘处理链，
             * 让原厂 process_record_kb 收到并执行（复审-3 I-01）。 */
#if defined(HOST_TEST)
            /* A 版主机表夹具没有 process_record_kb 处理链（weak 未定义），
             * 退回手动转发避免空指针；固件与 B 夹具走真实处理链。 */
            vim_consume_push(row, col, VIM_REL_PASSTHRU, kc, layer);
            register_code16(kc);
#else
            /* press/release 成对交回原厂：press 现在调，release 由消费栈按同一
             * keycode 再调一次，保证 consumer/system 键不会卡住（F-1/I-1）。 */
            process_record_kb(kc, record);
            vim_consume_push(row, col, VIM_REL_KB16, kc, layer);
#endif
            return;
        }
        /* 内层判定放行：手动按下一按一抬配对（release 由消费栈处理）。
         * 用 16 位接口，避免普通 16 位 HID 码被截断（评审-2 I-02）。 */
        vim_consume_push(row, col, VIM_REL_PASSTHRU, kc, layer);
        register_code16(kc);
    }
}

/* ------------------------------------------------------------------ */
/* 开关                                                                */
/* ------------------------------------------------------------------ */
static void vim_toggle(void) {
    /* 最终裁决（README §1.5 / §2.1.4）：
     * 开机默认开启（Insert）；第 1 次右 Alt+V = 关闭→BASE（红灯）；
     * 第 2 次 = 开启→NORMAL（蓝灯）；此后奇数次关、偶数次开。 */
    grace_close(); /* 开关会切换 Insert/Normal，宽限窗口必须失效（评审-2 I-10） */
    if (vim_enabled) {
        vim_enabled = false;
        clear_pending();
        layer_move(vim_base_layer());
        insert_active = false;
        recording     = false;
    } else {
        vim_enabled = true;
        clear_pending();
        insert_active = false; /* 开启后直接进 NORMAL，不在 Insert 会话中 */
        recording     = false;
        layer_move(VIM_LAYER_NORMAL);
    }
    /* 不清理消费栈：Esc 等按键可能在开关过程中仍被按住，
     * release 必须继续被吞掉（规格 §2.1.2 / 测试 H-2.1.2-11b）。 */
    vim_shadow_reset();
}

/* ------------------------------------------------------------------ */
/* 主入口                                                             */
/* ------------------------------------------------------------------ */
bool vim_process_record(uint16_t keycode, keyrecord_t *record) {
    uint8_t row     = record->event.key.row;
    uint8_t col     = record->event.key.col;
    bool    pressed = record->event.pressed;

    /* 每条命令在按下时重置动作预算（规格 §5.5：单条命令最多 250 个按键动作） */
    if (pressed) vim_action_reset();

    /* 1. 原厂 24 个自定义键码必须放行（D-11）：不进任何 Vim 逻辑。
     * 例外：鼠标模式下的原厂码属于「其它键」——先退出鼠标并放行原厂处理
     * （评审-3 #2：Mac F3=MAC_TASK 等）。 */
    if (keycode >= QK_KB_0 && keycode <= QK_KB_31) {
        if (record->event.pressed) {
            g_pending = false; /* 原厂码是非 g 键，清前缀（N-5） */
            clear_count();     /* 原厂码不参与计数：丢弃 pending count（复审3-2 I-4） */
        }
        if (vim_enabled && record->event.pressed && vim_current_layer() == VIM_LAYER_MOUSE) {
            vim_mouse_exit(row, col, false, record); /* 不 reparse，原码交原厂 */
        }
        return true;
    }

    /* 2. 右 Alt 位全局拦截（Vim 开/关都成立）：进 FUNCTION(15)，不产生 RAlt/RGui */
    if (row == 5 && col == 9) {
        if (pressed) {
            alt_prev_light = vim_light_state();
            layer_on(VIM_LAYER_FUNCTION);
        } else {
            layer_off(VIM_LAYER_FUNCTION);
        }
        return false;
    }

    /* 3. 修饰影子（所有路径，含 Vim 关闭） */
    vim_shadow_update(keycode, pressed);
    vim_shadow_pos_update(row, col, keycode, pressed); /* 记录物理来源（同 scan 松开） */
    if (row == 3 && col == 0) {
        /* Caps→Ctrl 只在当前解析结果确实是 Ctrl 时映射（BASE/模式层的 TRNS
         * 落到 BASE KC_LCTL）；Fn 层显式 KC_CAPS 不映射（P1-3：fn_caps 语义）。 */
        if (keycode == KC_LCTL || keycode == KC_RCTL) {
            vim_shadow_caps(pressed);
        }
    }
    if (row == 5 && col == 10) {
        /* 物理 Fn 键（模式层是 VIM_FN；Insert 下是原厂 MO）。I-6 需要它判断 Fn+Esc */
        fn_phys_held = pressed;
    }

    /* 4. 消费栈：release 优先配对（存物理位置，跨层安全） */
    if (!pressed) {
        uint8_t  kind = 0, layer = 0;
        uint16_t data = 0;

        /* Fn 转发栈先配对（§5.8.3；与主消费栈分离，避免占用主栈额度） */
        uint8_t fn_mode = 0;
        if (fn_stack_take(row, col, &fn_mode)) {
            fn_restore(fn_mode);
            return false;
        }

        if (vim_consume_take(row, col, &kind, &data, &layer)) {
            switch (kind) {
                case VIM_REL_ESC:
                    /* 交给 esc_event 完成判定（它会再次 take，此处已 take 到信息） */
                    esc_press_mode = layer;
                    /* 交给 esc_event 的 release 分支统一判定 */
                    esc_event(keycode, record);
                    return false;
                case VIM_REL_FN:
                    /* 已在此处出栈；fn_event 不再重复 take */
                    fn_restore(layer);
                    return false;
                case VIM_REL_MOUSE_DIR:
                    unregister_code(data);
                    vim_mouse_dir_released(data); /* 清对应指针按住位（I-11） */
                    return false;
                case VIM_REL_PASSTHRU:
                    if (IS_MODIFIER_KEYCODE(data)) {
                        /* 修饰键按修饰位释放，不产生 0xE0 类“键”动作（R_MOUSE_MOD_EXIT） */
                        del_mods(MOD_BIT(data));
                        send_keyboard_report();
                    } else {
                        unregister_code16(data); /* 与 register_code16 配对（I-02） */
                    }
                    return false;
                case VIM_REL_KB16:
#if defined(HOST_TEST)
                    unregister_code16(data); /* A 夹具无原厂处理链 */
#else
                    /* press 已交 process_record_kb，release 用同一 keycode 配对回调 */
                    process_record_kb(data, record);
#endif
                    return false;
                default:
                    return false;
            }
        }
        /* 未命中消费栈：按下时已放行（或栈满未记录）→ 按 §5.8.3 放行 keyup，
         * 否则跨层/切模式后宿主会残留按键（D-3）。鼠标模式仍需 mouse_process
         * 释放记账，交给后面的步骤。 */
        if (vim_current_layer() != VIM_LAYER_MOUSE) {
            vim_sync_native_mods();
            return true;
        }
    }

    uint8_t layer = vim_current_layer();

    /* 5. FUNCTION(15) 按住：层 15 的键由 QMK 解析；这里只处理入口码 */
    if (layer == VIM_LAYER_FUNCTION) {
        if (keycode == VIM_TOGGLE) {
            /* 按下压消费栈，release 必被同位置配对吞掉（复审-2 I-7） */
            if (pressed) {
                vim_toggle();
                vim_consume_push(row, col, VIM_REL_NONE, 0, layer);
            }
            return false;
        }
        if (keycode == VIM_MOUSE_ENTER) {
            /* Vim 关闭时右 Alt+M 不再进入鼠标层（评审-3 #1）；按下压栈（I-7） */
            if (pressed) {
                if (vim_enabled) vim_mouse_enter();
                vim_consume_push(row, col, VIM_REL_NONE, 0, layer);
            }
            return false;
        }
        if (keycode == KC_NO) return false;
        /* F 区/音量/亮度/电量/蓝牙：交原厂 process_record_kb；
         * 这些透传键丢弃 pending count（复审3-2 I-4） */
        if (pressed) clear_count();
        vim_sync_native_mods();
        return true;
    }

    /* 6. Vim 关闭：普通键盘（Caps 已由 BASE 映射 Ctrl） */
    if (!vim_enabled) {
        vim_sync_native_mods();
        return true;
    }

    /* 7. Esc 位统一判定（层 8-13 / BASE） */
    if (keycode == VIM_ESC) {
        esc_event(keycode, record);
        return false;
    }
    if (keycode == KC_ESC && layer == vim_base_layer()) {
        esc_event(keycode, record);
        return false;
    }

    /* 7.1 Fn 按住时 Esc 完全归键盘：零帧（测试规则 X-01）。
     * Insert 下 Fn 是原厂 MO，fn_active 为假，用 fn_phys_held 覆盖（I-6）。 */
    if ((fn_active || fn_phys_held) && keycode == KC_ESC) {
        if (pressed) vim_consume_push(row, col, VIM_REL_NONE, 0, layer);
        return false;
    }

    /* 8. Fn 位 */
    if (keycode == VIM_FN) {
        fn_event(record);
        return false;
    }

    /* 9. 鼠标模式 */
    if (layer == VIM_LAYER_MOUSE) {
        return vim_mouse_process(keycode, record);
    }

    /* 10. 操作符层 */
    if (is_op_layer(layer)) {
        if (keycode == VIM_PASS) {
            return op_pass(record);
        }
        if (!pressed) return true; /* 操作符层 release 由消费栈处理；未命中则吞 */
        return !op_handle(layer, keycode, record);
    }

    /* 11. 模式层 8/12/13 */
    if (layer == VIM_LAYER_NORMAL) {
        if (!pressed) {
            /* release：press 已 push；未命中时仅透传键放行 */
            return normal_passthrough(keycode);
        }
        return !normal_handle(keycode, record);
    }
    if (layer == VIM_LAYER_VISUAL || layer == VIM_LAYER_VLINE) {
        /* release：修饰键放行；被吞键已由消费栈配对 */
        if (!pressed) return IS_MODIFIER_KEYCODE(keycode);
        if (g_pending && keycode != KC_G) g_pending = false;
        if (keycode == KC_P && layer == VIM_LAYER_VLINE) {
            return !visual_handle(keycode, record, true);
        }
        return !visual_handle(keycode, record, layer == VIM_LAYER_VLINE);
    }

    /* 12. Insert（BASE）：Esc 已拦截；录制字符键 */
    if (layer == vim_base_layer()) {
        if (pressed) insert_record(keycode);
        vim_sync_native_mods();
        return true;
    }

    vim_sync_native_mods();
    return true;
}

/* ------------------------------------------------------------------ */
/* 初始化 / 周期                                                       */
/* ------------------------------------------------------------------ */
void vim_init(void) {
    vim_enabled     = true;
    count           = 0;
    g_pending       = false;
    op_g_pending    = false;
    fn_active       = false;
    fn_phys_held    = false;
    grace_active    = false;
    insert_session_begin(0); /* 开机默认 Insert 即一次插入会话（I-4） */
    visual_set_cursor(0);
    visual_linear   = true;
    vline_dir       = 0;
    vline_off       = 0;
    visual_nl_kind  = VIM_NL_NONE;
    visual_nl_n     = 0;
    last_linewise   = false;
    alt_prev_light  = VIM_LIGHT_INSERT;
    fn_prev_light   = VIM_LIGHT_INSERT;
    last_mode_layer = VIM_LAYER_NONE;
    for (uint8_t i = 0; i < VIM_FN_STACK_SIZE; i++) {
        fn_stack[i].used = false;
    }
    vim_consume_clear();
    vim_shadow_reset();
}

void vim_matrix_task(void) {
    /* 周期钩子不读 raw matrix（§2.10.2：raw 只允许按键事件路径用；
     * 复审-2 I-6）。只用层状态/消费栈/影子判断睡眠/复位后的残留：
     *  - 只有 fn_active 且 layer_state 已被清成 0（默认层之外的层全部丢失）
     *    才视为复位，清 Fn 栈/消费栈/影子；
     *  - Fn 按住时（含 Fn+M 侧灯层、Fn+右 Alt、Fn 进鼠标）layer_state 非 0，
     *    不会误清 fn_active。 */
    if (layer_state != 0) return; /* 还有模式/Fn/侧灯层在叠加：不是复位 */
    if (!fn_active && (!vim_consume_dirty() || insert_active)) return;

    fn_active    = false;
    fn_phys_held = false;
    vim_consume_clear();
    for (uint8_t i = 0; i < VIM_FN_STACK_SIZE; i++) {
        fn_stack[i].used = false;
    }
    vim_shadow_reset();
}

/* ------------------------------------------------------------------ */
/* 层切换钩子（keymap.c 的 layer_state_set_user → 本函数）             */
/* ------------------------------------------------------------------ */
layer_state_t vim_layer_state_set(layer_state_t state) {
    uint8_t now = get_highest_layer(state | default_layer_state);

    /* 规格 §1.4.1 / §3.5：
     *  - Fn 临时切换不当作「用户切模式」：不清 count / g 前缀；
     *  - FUNCTION(15) 是按住右 Alt 的叠加层，不是模式切换；
     *  - 进入操作符层保留 count（3dd / 3dw 依赖）；
     *  - 其余切层丢弃未完成命令（各命令收尾处已清，这里兜底）。 */
    if (last_mode_layer != VIM_LAYER_NONE && now != last_mode_layer && !fn_active && now != VIM_LAYER_FUNCTION && last_mode_layer != VIM_LAYER_FUNCTION && !is_op_layer(now)) {
        count        = 0;
        g_pending    = false;
        op_g_pending = false;
    }
    last_mode_layer = now;
    return state;
}

/* ------------------------------------------------------------------ */
/* 暴露给 vim_mouse.c                                                 */
/* ------------------------------------------------------------------ */
uint8_t vim_mode_layer_for_mouse(void) {
    layer_state_t st = (layer_state & ~((layer_state_t)1 << VIM_LAYER_FUNCTION)) | default_layer_state;
    uint8_t       l  = get_highest_layer(st);
    if (is_op_layer(l)) l = VIM_LAYER_NORMAL; /* 操作符临时状态的父模式 */
    return l;
}

void vim_discard_pending(void) {
    clear_pending();
    /* 进入鼠标前丢弃计数重放，但不结束插入会话、不清 insert_typed：
     * 往返后 Esc 仍按 §2.7.2 补 Left（第四轮裁决）。 */
    recording    = false;
    insert_count = 1;
    rec_len      = 0;
    rec_overflow = false;
}

/* 鼠标退回 Insert（BASE）时重新开始插入会话（复审-2 I-2） */
void vim_resume_insert_session(void) {
    if (!vim_enabled) return;
    if (!insert_active) {
        insert_session_begin(0); /* 从 Normal 进鼠标后回 BASE：新会话 */
    }
    /* 已在 Insert 会话（鼠标往返）：保留 insert_typed，只确保不重放 */
    recording    = false;
    insert_count = 1;
    rec_len      = 0;
    rec_overflow = false;
}

void vim_visual_get(uint8_t *span, bool *right, bool *linear, uint8_t *vdir, uint8_t *host_w, int16_t *vline_off_out) {
    if (span) *span = visual_span;
    if (right) *right = visual_right;
    if (linear) *linear = visual_linear;
    if (vdir) *vdir = vline_dir;
    if (host_w) *host_w = visual_host_w;
    if (vline_off_out) *vline_off_out = vline_off;
}

void vim_visual_set(uint8_t span, bool right, bool linear, uint8_t vdir, uint8_t host_w, int16_t vline_off_in) {
    visual_linear = linear;
    if (linear) {
        visual_set_cursor(right ? (int16_t)span : -(int16_t)span);
    } else {
        visual_set_cursor(0);
    }
    visual_host_w = host_w; /* 精确恢复宿主宽度，不用派生值覆盖（F-3） */
    visual_nl_kind = VIM_NL_NONE;
    vline_dir     = vdir;
    vline_off     = vline_off_in; /* 精确恢复行选偏移（F-3） */
}

/* 灯光状态（vim_lights.c 使用） */
uint8_t vim_light_state(void) {
    uint8_t layer = vim_current_layer();

    if (layer == VIM_LAYER_FUNCTION) {
        return alt_prev_light;
    }
    if (!vim_enabled) {
        return VIM_LIGHT_OFF;
    }
    if (fn_active) {
        /* Fn 临时切换（含 Fn+M 侧灯层）保持进入前模式色，不退化绿（I-7） */
        return fn_prev_light;
    }
    if (layer == VIM_LAYER_MOUSE) {
        return VIM_LIGHT_MOUSE;
    }
    if (layer == VIM_LAYER_VISUAL) {
        return VIM_LIGHT_VISUAL;
    }
    if (layer == VIM_LAYER_VLINE) {
        return VIM_LIGHT_VLINE;
    }
    if (is_op_layer(layer)) {
        /* 操作符层沿用父模式颜色；已按数字时黄（测试规则 2.2.3） */
        return count ? VIM_LIGHT_NORMAL_COUNT : VIM_LIGHT_NORMAL;
    }
    if (layer == VIM_LAYER_NORMAL) {
        return count ? VIM_LIGHT_NORMAL_COUNT : VIM_LIGHT_NORMAL;
    }
    /* Insert / BASE */
    if (grace_valid()) {
        return VIM_LIGHT_GRACE;
    }
    return VIM_LIGHT_INSERT;
}


/* 供 side.c 方案 A 判断：Vim 是否开启（不改原厂行为，只读状态） */
bool vim_is_enabled(void) { return vim_enabled; }
