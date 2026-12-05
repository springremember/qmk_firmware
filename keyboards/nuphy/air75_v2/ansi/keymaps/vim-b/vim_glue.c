/* Air75 V2 Vim 键图（B 版）——Vim glue 实现
 *
 * 内容分层（单文件自洽，便于独立编译与审查）：
 *   1. 基础工具：层号/物理位置/修饰影子/同 scan 原始矩阵钩子
 *   2. 发键接口：单键、和弦、序列、修饰隔离/恢复（register/unregister，不用 tap_code16）
 *   3. 消费栈：按物理位置配对（固定表 32 项），项可带释放动作
 *   4. 状态机：Insert / Normal / 操作符 / Visual / VLINE / 鼠标 / FUNCTION / VIM_FN
 *   5. Esc 判定：press 吞、release 判定，32 位计时 + 3 秒宽限
 *   6. 灯光状态：Esc(LED0) + Space(LED80) 双锚点
 *
 * 硬约束：不改原厂驱动源码；不启用 STRICT_LAYER_RELEASE；零周期发键；
 * 原厂 24 个 QK_KB_0..23 自定义码一律放行（process_record_kb 自行处理）。
 */
#include QMK_KEYBOARD_H
#include "matrix.h"
#include "vim_config.h"

/* ===== 编译期断言（规格 §1.2.3 / §5.8.8 / 承接报告 D-14） ===== */
_Static_assert(sizeof(layer_state_t) == 4, "LAYER_STATE_32BIT 未生效：layer_state_t 不是 32 位");
_Static_assert(MAX_LAYER == 16, "MAX_LAYER 必须为 16");
_Static_assert(DYNAMIC_KEYMAP_LAYER_COUNT == 8, "VIA 动态键图必须只管 0-7 层");
_Static_assert(VIM_LAYER_COUNT == 16, "keymap 必须 16 层");

/* ===== 物理位置（矩阵行列，规格 §5.8.3：消费栈存位置不存键码） ===== */
#define POS_ESC_ROW 0
#define POS_ESC_COL 0
#define POS_FN_ROW 5
#define POS_FN_COL 10
#define POS_RALT_ROW 5
#define POS_RALT_COL 9
#define POS_CAPS_ROW 3
#define POS_CAPS_COL 0
#define POS_SPC_ROW 5
#define POS_SPC_COL 6
#define POS_ENT_ROW 3
#define POS_ENT_COL 13

/* ===== 修饰影子位（规格 §2.10.1：物理修饰记录，不依赖 get_mods） ===== */
#define SH_LCTL 0x01
#define SH_LSFT 0x02
#define SH_LALT 0x04
#define SH_LGUI 0x08
#define SH_RCTL 0x10
#define SH_RSFT 0x20
#define SH_RALT 0x40
#define SH_RGUI 0x80

/* ===== 释放动作 ===== */
enum vim_rel_kind {
    REL_NONE = 0, /* 只配对吞掉，无释放动作 */
    REL_UNREG,    /* 松开时 unregister_code16(kc) */
    REL_MOUSE,    /* 松开时 unregister_code((uint8_t)kc)（鼠标专用码） */
    REL_KB,       /* 松开时把事件转交 process_record_kb(kc)（原厂自定义码） */
};

typedef struct {
    uint8_t row;
    uint8_t col;
    uint8_t kind;
    uint16_t kc;
} vim_consume_t;

/* ===== 运行期状态（全部 RAM，规格 §5.8.8：不落 EEPROM） ===== */
static bool vim_enabled = true; /* Vim 开关，默认开启，开机 Insert */

/* Fn 临时切换（规格 §3.5：不清 count/g，不当作模式切换） */
static bool fn_hold = false;
static uint8_t fn_return_layer = VIM_NO_LAYER;

/* 计数 / 前缀 / 寄存器类型（规格 §2.6 / §2.9 / §2.7.4） */
static uint8_t vim_count = 0;   /* 0=未按数字；1-9 */
static bool vim_g_pending = false;
static bool vim_op_g_pending = false; /* 操作符层 dgg/cgg/ygg 的 gg 前缀 */
static uint8_t vim_reg_linewise = 0;  /* 0=字符级（外部复制默认），1=行级 */

/* 鼠标模式（规格第四章） */
static bool vim_mouse_active = false;
static uint8_t vim_mouse_return = VIM_NO_LAYER; /* 进入前模式层；VIM_NO_LAYER=Insert */

/* Visual 选区模型（近似；规格 §2.3.3：只有偏移可信时才补 Left） */
static int16_t vim_vis_offset = 0;
static bool vim_vis_offset_valid = false;
static bool vim_vis_line_down = true;
static int16_t vim_mouse_saved_offset = 0;
static bool vim_mouse_saved_valid = false;
static bool vim_mouse_saved_down = true;

/* Insert 跟踪：计数插入录制与退出补偿（规格 §2.7.2 / §2.7.3） */
enum vim_ins_kind { INS_NONE = 0, INS_I, INS_A, INS_I_UPPER, INS_A_UPPER, INS_O, INS_O_UPPER, INS_CHAR, INS_LINE };
static bool ins_active = false;
static uint8_t ins_kind = INS_NONE;
static uint8_t ins_repeat = 1;
static bool ins_nonempty = false;
static uint16_t ins_rec[VIM_INSERT_REC_MAX];
static uint8_t ins_rec_n = 0;
static bool ins_overflow = false; /* 第 65 个字符键：只插一遍、不重复（§2.7.3） */

/* Esc 判定（规格 §2.1.2：press 吞、release 判定） */
static bool esc_active = false;
static uint32_t esc_start = 0;
static uint8_t esc_mode = VIM_NO_LAYER; /* press 时模式；VIM_NO_LAYER=Insert */
static bool esc_shift_left = false;
static bool esc_shift_right = false;
static bool esc_ext_mods = false; /* Ctrl/Alt/GUI（不含 Shift） */

/* 3 秒宽限（只由 Normal 空闲 Esc 回 Insert 开启） */
static bool vim_grace_active = false;
static uint32_t vim_grace_time = 0;

/* 修饰影子 */
static uint8_t vim_shadow = 0;

/* 消费栈 */
static vim_consume_t vim_consume[VIM_CONSUME_MAX];
static uint8_t vim_consume_n = 0;

/* 发键会话（避免每条命令重复清/恢复物理修饰） */
static uint8_t vim_emit_saved = 0;
static bool vim_emit_session = false;

/* 重放保护：replay 时直接让 process_record_kb 处理，避免递归 */
static bool vim_in_replay = false;

/* ===== 1. 基础工具 ===== */

static inline bool vim_pos_is(keyrecord_t *r, uint8_t row, uint8_t col) {
    return r->event.key.row == row && r->event.key.col == col;
}

static inline uint8_t vim_base_layer(void) {
    return (default_layer_state & ((layer_state_t)1 << VIM_LAYER_WIN_BASE)) ? VIM_LAYER_WIN_BASE : VIM_LAYER_MAC_BASE;
}

static inline uint8_t vim_fn_layer(void) {
    return vim_base_layer() == VIM_LAYER_WIN_BASE ? VIM_LAYER_WIN_FN : VIM_LAYER_MAC_FN;
}

/* 当前 Vim 模式层（不把 15 当模式；15 是按住叠加的最高层） */
static uint8_t vim_mode_layer(void) {
    static const uint8_t order[] = {VIM_LAYER_MOUSE, VIM_LAYER_VLINE, VIM_LAYER_VISUAL, VIM_LAYER_Y_OP, VIM_LAYER_C_OP, VIM_LAYER_D_OP, VIM_LAYER_NORMAL};
    for (uint8_t i = 0; i < ARRAY_SIZE(order); i++) {
        if (layer_state & ((layer_state_t)1 << order[i])) return order[i];
    }
    return VIM_NO_LAYER;
}

static inline bool vim_function_active(void) {
    return (layer_state & ((layer_state_t)1 << VIM_LAYER_FUNCTION)) != 0;
}

static inline bool vim_layer_is_op(uint8_t layer) {
    return layer == VIM_LAYER_D_OP || layer == VIM_LAYER_C_OP || layer == VIM_LAYER_Y_OP;
}

/* 解析某层的键码（透明时回落到 BASE；用于操作符重识别与鼠标退出重识别） */
static uint16_t vim_resolve_on(uint8_t layer, uint8_t row, uint8_t col) {
    keypos_t pos = {.row = row, .col = col};
    uint16_t kc  = keymap_key_to_keycode(layer, pos);
    if (kc == KC_TRNS) kc = keymap_key_to_keycode(vim_base_layer(), pos);
    return kc;
}

/* 影子更新：按解析后的键码记录物理修饰（Caps 位由 BASE 的 KC_LCTL 覆盖） */
static void vim_shadow_update(uint16_t keycode, bool pressed) {
    uint8_t bit = 0;
    switch (keycode) {
        case KC_LCTL: bit = SH_LCTL; break;
        case KC_LSFT: bit = SH_LSFT; break;
        case KC_LALT: bit = SH_LALT; break;
        case KC_LGUI: bit = SH_LGUI; break;
        case KC_RCTL: bit = SH_RCTL; break;
        case KC_RSFT: bit = SH_RSFT; break;
        case KC_RALT: bit = SH_RALT; break;
        case KC_RGUI: bit = SH_RGUI; break;
        default: return;
    }
    if (pressed) vim_shadow |= bit;
    else vim_shadow &= (uint8_t)~bit;
}

/* 同 scan 兜底钩子（规格 §2.10.2）：只读不去抖的原始矩阵；
 * 主机测试无矩阵几何时可用同名 weak 实现替换。 */
extern matrix_row_t raw_matrix[MATRIX_ROWS];

__attribute__((weak)) bool vim_raw_key_down(uint8_t row, uint8_t col) {
#ifdef MATRIX_ROWS
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) return false;
    return (raw_matrix[row] & ((matrix_row_t)1 << col)) != 0;
#else
    return false;
#endif
}

/* 物理位置上的修饰键是否按下（影子为主；同 scan 用 raw matrix 补判） */
static bool vim_pos_mod_down(uint8_t row, uint8_t col) {
    uint8_t bit = 0;
    if (row == 4 && col == 0) bit = SH_LSFT;
    else if (row == 4 && col == 13) bit = SH_RSFT;
    else if (row == 5 && col == 0) bit = SH_LCTL;
    else if (row == 3 && col == 14) bit = SH_RCTL;
    else if (row == 3 && col == 0) bit = SH_LCTL; /* Caps=Ctrl（非 Fn 层） */
    else if (row == 5 && col == 1) bit = (vim_base_layer() == VIM_LAYER_WIN_BASE) ? SH_LGUI : SH_LALT;
    else if (row == 5 && col == 2) bit = (vim_base_layer() == VIM_LAYER_WIN_BASE) ? SH_LALT : SH_LGUI;
    else return false;
    return (vim_shadow & bit) || vim_raw_key_down(row, col);
}

static bool vim_shift_left_down(void) {
    return (vim_shadow & SH_LSFT) || vim_raw_key_down(4, 0);
}
static bool vim_shift_right_down(void) {
    return (vim_shadow & SH_RSFT) || vim_raw_key_down(4, 13);
}
static bool vim_shift_down(void) {
    return vim_shift_left_down() || vim_shift_right_down();
}
static bool vim_ctrl_down(void) {
    return (vim_shadow & (SH_LCTL | SH_RCTL)) || vim_pos_mod_down(5, 0) || vim_pos_mod_down(3, 14) || vim_pos_mod_down(3, 0);
}
static bool vim_alt_down(void) {
    if (vim_base_layer() == VIM_LAYER_WIN_BASE) {
        return (vim_shadow & SH_LALT) || vim_pos_mod_down(5, 2);
    }
    return (vim_shadow & SH_LALT) || vim_pos_mod_down(5, 1);
}
static bool vim_gui_down(void) {
    if (vim_base_layer() == VIM_LAYER_WIN_BASE) {
        return (vim_shadow & SH_LGUI) || vim_pos_mod_down(5, 1);
    }
    return (vim_shadow & SH_LGUI) || vim_pos_mod_down(5, 2);
}
static bool vim_any_ext_mod(void) {
    return vim_ctrl_down() || vim_alt_down() || vim_gui_down();
}

/* ===== 2. 发键接口（规格 §5.8.7） ===== */

/* 序列内部：清掉用户物理修饰，发完恢复（调用方用 begin/end 成对包裹） */
static void vim_emit_begin(void) {
    if (!vim_emit_session) {
        vim_emit_saved   = get_mods() | get_weak_mods();
        vim_emit_session = true;
        clear_mods();
        clear_weak_mods();
    }
}
static void vim_emit_end(void) {
    if (vim_emit_session) {
        clear_mods();
        clear_weak_mods();
        if (vim_emit_saved) add_mods(vim_emit_saved);
        vim_emit_session = false;
    }
}

/* 单键：press 立即 -> release 紧跟（无延迟、无队列） */
static void vim_tap(uint16_t kc) {
    register_code16(kc);
    unregister_code16(kc);
}
/* 和弦：修饰 + 键合成一份报告（修饰用 QMK 的 register_mods 合成） */
static void vim_tap_chord(uint8_t mods, uint16_t kc) {
    if (mods) register_mods(mods);
    vim_tap(kc);
    if (mods) unregister_mods(mods);
}
/* 序列内使用的原子动作（假定已在 vim_emit_begin/end 会话中） */
static void vim_seq_tap(uint16_t kc) { vim_tap(kc); }
static void vim_seq_chord(uint8_t mods, uint16_t kc) { vim_tap_chord(mods, kc); }

/* 独立单键/和弦：自带清理与恢复 */
static void vim_key(uint16_t kc) {
    vim_emit_begin();
    vim_seq_tap(kc);
    vim_emit_end();
}

/* 方向键：保留物理 Ctrl/Alt/GUI，只清 Shift（规格 §2.10.3 / §5.8.2 例外） */
static void vim_arrow(uint16_t kc) {
    uint8_t saved = get_mods();
    uint8_t sh    = saved & MOD_MASK_SHIFT;
    if (sh) del_mods(sh);
    vim_tap(kc);
    if (sh) add_mods(sh);
}

/* 计数限制与动作预算（§5.5 / GAP-12：到达 250 后同向不再扩展） */
static uint8_t vim_norm_count(void) {
    uint8_t n = vim_count ? vim_count : 1;
    vim_count = 0;
    return n;
}
static uint16_t vim_action_budget = 0;
static bool vim_budget_ok(void) {
    if (vim_action_budget >= VIM_ACTION_MAX) return false;
    vim_action_budget++;
    return true;
}

/* ===== 3. 消费栈（固定表，按物理位置匹配，不要求 LIFO） ===== */

static void vim_consume_push(uint8_t row, uint8_t col, uint8_t kind, uint16_t kc) {
    if (vim_consume_n >= VIM_CONSUME_MAX) return; /* 满时宁可不压，不挤掉有效项 */
    vim_consume[vim_consume_n].row  = row;
    vim_consume[vim_consume_n].col  = col;
    vim_consume[vim_consume_n].kind = kind;
    vim_consume[vim_consume_n].kc   = kc;
    vim_consume_n++;
}

/* 找到并按物理位置抵消（顺序无关） */
static bool vim_consume_pop(uint8_t row, uint8_t col, vim_consume_t *out) {
    for (uint8_t i = 0; i < vim_consume_n; i++) {
        if (vim_consume[i].row == row && vim_consume[i].col == col) {
            if (out) *out = vim_consume[i];
            vim_consume[i] = vim_consume[vim_consume_n - 1];
            vim_consume_n--;
            return true;
        }
    }
    return false;
}

/* 消费一个 press 并登记释放动作 */
static bool vim_consume_key(keyrecord_t *record, uint8_t kind, uint16_t kc) {
    vim_consume_push(record->event.key.row, record->event.key.col, kind, kc);
    return false;
}

/* ===== 4. 状态清理与层切换 ===== */

static void vim_clear_command_state(void) {
    vim_count         = 0;
    vim_g_pending     = false;
    vim_op_g_pending  = false;
}

static void vim_enter_normal_clear(void) {
    vim_clear_command_state();
    layer_move(VIM_LAYER_NORMAL);
}

static void vim_enter_insert(uint8_t kind, uint8_t repeat) {
    vim_grace_active = false; /* 其余进入 Insert 的路径都没有宽限（§2.1.2） */
    ins_active    = true;
    ins_kind      = kind;
    ins_repeat    = repeat ? repeat : 1;
    ins_nonempty  = false;
    ins_rec_n     = 0;
    ins_overflow  = false;
    vim_clear_command_state();
    layer_clear(); /* 回 BASE（default_layer 提供 Mac/Win 档） */
}

static void vim_enter_visual(void) {
    vim_clear_command_state();
    vim_vis_offset       = 1; /* v 先预选光标下 1 个字符，anchor=0、活动端=1 */
    vim_vis_offset_valid = true;
    vim_vis_line_down    = true;
    vim_emit_begin();
    vim_seq_chord(MOD_LSFT, KC_RGHT); /* 先发 Shift+→ 预选光标下 1 个字符 */
    layer_move(VIM_LAYER_VISUAL);
    vim_emit_end();
}

static void vim_enter_vline(void) {
    vim_clear_command_state();
    vim_vis_offset_valid = false;
    vim_vis_line_down    = true;
    vim_emit_begin();
    vim_seq_tap(KC_HOME);
    vim_seq_tap(KC_HOME);
    vim_seq_chord(MOD_LSFT, KC_END);
    layer_move(VIM_LAYER_VLINE);
    vim_emit_end();
}

static void vim_enter_mouse(void) {
    vim_mouse_return = vim_mode_layer(); /* VIM_NO_LAYER = Insert */
    if (vim_layer_is_op(vim_mouse_return)) vim_mouse_return = VIM_LAYER_NORMAL; /* 临时操作符态退出回父模式 */
    vim_mouse_saved_offset = vim_vis_offset;
    vim_mouse_saved_valid  = vim_vis_offset_valid;
    vim_mouse_saved_down   = vim_vis_line_down;
    layer_off(VIM_LAYER_FUNCTION);
    layer_move(VIM_LAYER_MOUSE);
    vim_mouse_active = true;
    vim_clear_command_state();
}

static void vim_exit_mouse(bool restore_visual) {
    uint8_t back = vim_mouse_return;
    vim_mouse_active = false;
    if (back == VIM_NO_LAYER) layer_clear();
    else layer_move(back);
    if (restore_visual && (back == VIM_LAYER_VISUAL || back == VIM_LAYER_VLINE)) {
        vim_vis_offset       = vim_mouse_saved_offset;
        vim_vis_offset_valid = vim_mouse_saved_valid;
        vim_vis_line_down    = vim_mouse_saved_down;
    }
}

static void vim_toggle(void) {
    if (vim_enabled) {
        vim_enabled = false;
        vim_clear_command_state();
        fn_hold = false;
        ins_active = false;
        vim_mouse_active = false;
        vim_grace_active = false;
        layer_clear();
    } else {
        vim_enabled = true;
        vim_enter_normal_clear();
    }
}

/* Fn 按下/松开（规格 §3.5） */
static void vim_fn_press(void) {
    fn_return_layer = vim_mode_layer(); /* VIM_NO_LAYER = Insert */
    fn_hold         = true;
    layer_clear();
    layer_on(vim_fn_layer());
}
static void vim_fn_release(void) {
    if (!fn_hold) return;
    fn_hold = false;
    layer_off(vim_fn_layer());
    if (!vim_enabled) {
        layer_clear();
    } else if (fn_return_layer == VIM_NO_LAYER) {
        layer_clear();
    } else {
        layer_move(fn_return_layer);
    }
}

/* ===== 5. Esc 判定 ===== */

static bool vim_grace_window(void) {
    return vim_grace_active && timer_elapsed32(vim_grace_time) < VIM_GRACE_MS;
}

/* Insert 退出后的计数插入重放与光标补偿（§2.7.2 / §2.7.3） */
static void vim_insert_replay_entry(void) {
    switch (ins_kind) {
        case INS_O:
            vim_emit_begin();
            vim_seq_tap(KC_END);
            vim_seq_chord(MOD_LSFT, KC_ENT);
            vim_emit_end();
            break;
        case INS_O_UPPER:
            vim_emit_begin();
            vim_seq_tap(KC_HOME);
            vim_seq_chord(MOD_LSFT, KC_ENT);
            vim_seq_tap(KC_UP);
            vim_emit_end();
            break;
        case INS_LINE:
        case INS_A:
        case INS_A_UPPER:
        default:
            break;
    }
}

static void vim_insert_finalize(void) {
    if (!ins_active) {
        ins_nonempty = false;
        return;
    }
    uint8_t reps = ins_repeat ? ins_repeat : 1;
    if (ins_nonempty && reps > 1 && !ins_overflow) {
        for (uint8_t r = 1; r < reps; r++) {
            vim_insert_replay_entry();
            for (uint8_t i = 0; i < ins_rec_n; i++) vim_key(ins_rec[i]);
        }
    }
    /* 光标补偿：非空插入补 1 个 Left；空插入仅 a/A 补 1 个 Left */
    if (ins_nonempty) {
        vim_key(KC_LEFT);
    } else if (ins_kind == INS_A || ins_kind == INS_A_UPPER) {
        vim_key(KC_LEFT);
    }
    ins_active   = false;
    ins_kind     = INS_NONE;
    ins_repeat   = 1;
    ins_nonempty = false;
    ins_rec_n    = 0;
    ins_overflow = false;
}

/* 进入 Insert 的入口动作（§2.7.1） */
static void vim_insert_entry(uint8_t kind, uint8_t repeat) {
    vim_emit_begin();
    switch (kind) {
        case INS_A: vim_seq_tap(KC_RGHT); break;
        case INS_I_UPPER: vim_seq_tap(KC_HOME); break;
        case INS_A_UPPER: vim_seq_tap(KC_END); break;
        case INS_O:
            vim_seq_tap(KC_END);
            vim_seq_chord(MOD_LSFT, KC_ENT);
            break;
        case INS_O_UPPER:
            vim_seq_tap(KC_HOME);
            vim_seq_chord(MOD_LSFT, KC_ENT);
            vim_seq_tap(KC_UP);
            break;
        default: break;
    }
    vim_emit_end();
    vim_enter_insert(kind, repeat);
}

/* Esc press：吞掉并记录（所有模式共用；release 再判定） */
static bool vim_esc_press(keyrecord_t *record) {
    esc_active      = true;
    esc_start       = timer_read32();
    esc_mode        = vim_mode_layer();
    esc_shift_left  = vim_shift_left_down();
    esc_shift_right = vim_shift_right_down();
    esc_ext_mods    = vim_any_ext_mod();
    return false; /* 不压消费栈：release 由 esc_active 配对，避免残留项 */
}

/* Esc release：按 §2.1.2 判定表 */
static bool vim_esc_release(void) {
    bool was = esc_active;
    esc_active = false;
    if (!was) return false;
    if (!vim_enabled) return false; /* press/release 之间关闭 Vim：release 仍吞 */

    /* 修饰保留分支：Insert/Normal + Ctrl/Alt/GUI -> 保留修饰发 1 个 Esc */
    if (esc_ext_mods) {
        vim_tap(KC_ESC); /* 物理修饰仍在，宿主收到 Ctrl+Esc 等 */
        vim_clear_command_state();
        return false;
    }

    uint8_t layer = esc_mode;

    if (layer == VIM_NO_LAYER) {
        /* Insert */
        if (esc_shift_left || esc_shift_right) {
            if (esc_shift_left) {
                vim_tap(KC_GRV); /* 左 Shift 仍在 -> ~ */
            } else {
                uint8_t m = get_mods();
                del_mods(MOD_BIT(KC_RSFT));
                vim_tap(KC_GRV); /* 右 Shift 被剥离 -> ` */
                add_mods(m & MOD_BIT(KC_RSFT));
            }
            return false;
        }
        uint32_t dur = timer_elapsed32(esc_start);
        if (vim_grace_window() && dur < VIM_ESC_TAP_MS) {
            vim_tap(KC_ESC);
            vim_grace_time = timer_read32(); /* 重置窗口 */
            return false;
        }
        vim_grace_active = false;
        vim_enter_normal_clear();
        vim_insert_finalize();
        return false;
    }

    if (vim_layer_is_op(layer)) {
        layer_move(VIM_LAYER_NORMAL);
        vim_clear_command_state();
        vim_key(KC_ESC); /* 只发恰好 1 个 Esc */
        return false;
    }

    if (layer == VIM_LAYER_VISUAL || layer == VIM_LAYER_VLINE) {
        layer_move(VIM_LAYER_NORMAL);
        vim_clear_command_state();
        vim_vis_offset_valid = false;
        vim_key(KC_ESC);
        return false;
    }

    /* Normal 空闲 Esc */
    if (vim_g_pending) {
        vim_g_pending = false;
        vim_count     = 0;
        vim_key(KC_ESC);
        return false;
    }
    vim_count = 0;
    vim_key(KC_ESC);
    vim_enter_insert(INS_NONE, 1);
    vim_grace_active = true;
    vim_grace_time   = timer_read32();
    return false;
}

/* ===== 6. 方向键归一化（§2.10.3） ===== */

static inline bool vim_is_hjkl_pos(keyrecord_t *r) {
    return r->event.key.row == 3 && r->event.key.col >= 6 && r->event.key.col <= 9;
}

/* ===== 7. Normal 命令实现 ===== */

static void vim_move_word(uint8_t dir, uint8_t n) {
    vim_emit_begin();
    for (uint8_t i = 0; i < n && vim_budget_ok(); i++) {
        vim_seq_chord(MOD_LCTL, dir ? KC_LEFT : KC_RGHT);
    }
    vim_emit_end();
}

/* Visual 扩选：Shift+方向，按 count 重复；同一 scan 内逐次和弦（§5.8.7 允许） */
static void vim_visual_move(uint16_t kc, uint8_t n) {
    vim_emit_begin();
    for (uint8_t i = 0; i < n; i++) {
        if (vim_action_budget >= VIM_SELECTION_MAX) break; /* 跨度上限：到达后同向不再扩展 */
        vim_seq_chord(MOD_LSFT, kc);
        vim_action_budget++;
    }
    vim_emit_end();
}
static void vim_visual_word(uint8_t dir, uint8_t n) {
    vim_emit_begin();
    for (uint8_t i = 0; i < n; i++) {
        if (vim_action_budget >= VIM_SELECTION_MAX) break;
        vim_seq_chord(MOD_LCTL | MOD_LSFT, dir ? KC_LEFT : KC_RGHT);
        vim_action_budget++;
    }
    vim_emit_end();
}

/* 行级操作序列：向下/向上多行选择 + 动作（§2.8.4） */
static void vim_line_select(uint8_t lines, bool upward) {
    vim_emit_begin();
    vim_seq_tap(KC_HOME);
    vim_seq_tap(KC_HOME);
    if (upward) {
        for (uint8_t i = 0; i + 1 < lines; i++) vim_seq_tap(KC_UP);
        vim_seq_tap(KC_HOME);
        for (uint8_t i = 0; i < lines; i++) vim_seq_chord(MOD_LSFT, KC_DOWN);
    } else {
        for (uint8_t i = 0; i + 1 < lines; i++) vim_seq_chord(MOD_LSFT, KC_DOWN);
        vim_seq_chord(MOD_LSFT, KC_END);
        vim_seq_chord(MOD_LSFT, KC_RGHT); /* 把行尾换行纳入半开选区 */
    }
    vim_emit_end();
}

/* 行级删除/复制/修改；kind: 'd' / 'y' / 'c' */
static void vim_line_op(char kind, uint8_t lines, bool upward) {
    if (lines < 1) lines = 1;
    if (lines > VIM_SELECTION_MAX) lines = VIM_SELECTION_MAX;
    vim_line_select(lines, upward);
    vim_emit_begin();
    if (kind == 'y') {
        vim_seq_chord(MOD_LCTL, KC_C);
        vim_seq_tap(KC_ESC);
        vim_emit_end();
        vim_reg_linewise = 1;
        vim_enter_normal_clear();
        return;
    }
    vim_seq_chord(MOD_LCTL, KC_X);
    if (kind == 'c') {
        /* 行级 c/S：留一个空行，再进 Insert */
        vim_seq_chord(MOD_LSFT, KC_ENT);
        vim_seq_tap(KC_LEFT);
        vim_emit_end();
        vim_reg_linewise = 1;
        vim_enter_insert(INS_LINE, 1);
        return;
    }
    vim_emit_end();
    vim_reg_linewise = 1;
    vim_enter_normal_clear();
}

/* 字符级操作：dir: 0=w,1=b,2=e,3=l,4=0,5=$,6=G,7=gg,8=j,9=k */
static void vim_char_op(char kind, uint8_t target, uint8_t n) {
    vim_emit_begin();
    switch (target) {
        case 0: /* w */
        case 2: /* e */
            for (uint8_t i = 0; i < n; i++) vim_seq_chord(MOD_LCTL | MOD_LSFT, KC_RGHT);
            break;
        case 1: /* b */
            for (uint8_t i = 0; i < n; i++) vim_seq_chord(MOD_LCTL | MOD_LSFT, KC_LEFT);
            break;
        case 3: /* l */
            for (uint8_t i = 0; i < n; i++) vim_seq_chord(MOD_LSFT, KC_RGHT);
            break;
        case 4: /* 0 */
            vim_seq_chord(MOD_LSFT, KC_HOME);
            vim_seq_chord(MOD_LSFT, KC_HOME);
            break;
        case 5: /* $ */
            if (n > 1) {
                vim_seq_chord(MOD_LSFT, KC_END);
                for (uint8_t i = 1; i < n; i++) vim_seq_chord(MOD_LSFT, KC_DOWN);
                vim_seq_chord(MOD_LSFT, KC_END);
            } else {
                vim_seq_chord(MOD_LSFT, KC_END);
            }
            break;
        case 6: /* G */
            vim_seq_chord(MOD_LCTL | MOD_LSFT, KC_END);
            break;
        case 7: /* gg */
            vim_seq_chord(MOD_LCTL | MOD_LSFT, KC_HOME);
            break;
        default: break;
    }
    if (kind == 'y') {
        vim_seq_chord(MOD_LCTL, KC_C);
        vim_emit_end();
        vim_key(KC_ESC);
        vim_reg_linewise = 0;
        vim_enter_normal_clear();
        return;
    }
    vim_seq_chord(MOD_LCTL, KC_X);
    vim_emit_end();
    vim_reg_linewise = 0;
    if (kind == 'c') {
        vim_enter_insert(INS_CHAR, 1);
    } else {
        vim_enter_normal_clear();
    }
}

/* d/c/y 目标分发（层 9/10/11）。layer 决定自叠键；target 由键码决定。 */
static void vim_operator_target(uint8_t layer, uint16_t kc, bool shift) {
    uint8_t n = vim_count ? vim_count : 1;
    char kind = (layer == VIM_LAYER_D_OP) ? 'd' : (layer == VIM_LAYER_C_OP ? 'c' : 'y');

    /* 自叠：同层 d/c/y */
    if ((layer == VIM_LAYER_D_OP && kc == VIM_D) || (layer == VIM_LAYER_C_OP && kc == VIM_C) ||
        (layer == VIM_LAYER_Y_OP && kc == VIM_Y)) {
        vim_count = 0;
        vim_line_op(kind, n, false);
        return;
    }
    if (kc == VIM_G) {
        if (shift) {
            vim_count = 0;
            vim_char_op(kind, 6, 1);
        } else if (vim_op_g_pending) {
            vim_op_g_pending = false;
            vim_count = 0;
            vim_char_op(kind, 7, 1);
        } else {
            vim_op_g_pending = true; /* 等第二个 g */
        }
        return;
    }
    vim_count = 0;
    switch (kc) {
        case VIM_W: vim_char_op(kind, 0, n); return;
        case VIM_B: vim_char_op(kind, 1, n); return;
        case VIM_E: vim_char_op(kind, 2, n); return;
        case VIM_L: vim_char_op(kind, 3, n); return;
        case VIM_0: vim_char_op(kind, 4, 1); return;
        case VIM_DOLLAR: vim_char_op(kind, 5, n); return;
        case VIM_J: vim_line_op(kind, n + 1, false); return; /* dj = N+1 行 */
        case VIM_K: vim_line_op(kind, n + 1, true); return;  /* dk = N+1 行 */
        default: break;
    }
}

/* 普通（非操作符）单键动作 */
static void vim_normal_key(uint16_t kc, keyrecord_t *record) {
    bool shift   = vim_shift_down();
    uint8_t n    = vim_count ? vim_count : 1;
    uint8_t row0 = record->event.key.row;
    uint8_t col0 = record->event.key.col;

    if (vim_g_pending && kc != VIM_G) vim_g_pending = false;

    /* h/j/k/l 归一化（物理方向键在别的位置，走原样透传） */
    if (vim_is_hjkl_pos(record)) {
        uint8_t dir = vim_count ? vim_norm_count() : 1;
        if (shift) {
            /* Shift+J = 合并下一行；其它 Shift+方向键无定义 -> 吞 */
            if (kc == KC_DOWN) {
                vim_count = 0;
                vim_emit_begin();
                vim_seq_tap(KC_END);
                vim_seq_tap(KC_SPC);
                vim_seq_tap(KC_DEL);
                vim_seq_tap(KC_LEFT);
                vim_emit_end();
            } else {
                vim_count = 0;
            }
            return;
        }
        vim_count = 0;
        uint16_t arrow = (kc == KC_LEFT) ? KC_LEFT : (kc == KC_DOWN ? KC_DOWN : (kc == KC_UP ? KC_UP : KC_RGHT));
        for (uint8_t i = 0; i < dir && vim_action_budget < VIM_ACTION_MAX; i++) {
            vim_arrow(arrow);
            vim_action_budget++;
        }
        return;
    }

    /* Shift 组合（§2.2.2；大写用编译期分支，不依赖发键时 Shift） */
    if (shift) {
        if (row0 == 1 && col0 == 4) { vim_count = 0; vim_key(KC_END); return; }  /* $ */
        if (row0 == 1 && col0 == 6) { vim_count = 0; vim_key(KC_HOME); return; } /* ^ */
        if (row0 == 1 && col0 == 12) { vim_count = 0; vim_emit_begin(); vim_seq_tap(KC_DOWN); vim_seq_tap(KC_HOME); vim_emit_end(); return; } /* Shift+= */
        switch (kc) {
            case VIM_D: { /* D = d$，带 count：光标到第 N 行行尾 */
                uint8_t c = vim_norm_count();
                vim_char_op('d', 5, c);
                return;
            }
            case VIM_C: {
                uint8_t c = vim_norm_count();
                vim_char_op('c', 5, c);
                return;
            }
            case VIM_Y: vim_line_op('y', vim_norm_count(), false); return; /* Y = yy */
            case VIM_W: vim_move_word(1, vim_norm_count()); return;        /* W */
            case VIM_B: vim_move_word(0, vim_norm_count()); return;        /* B */
            case VIM_E: vim_move_word(1, vim_norm_count()); return;        /* E */
            case VIM_J: { /* J：合并下一行 */
                vim_count = 0;
                vim_emit_begin();
                vim_seq_tap(KC_END);
                vim_seq_tap(KC_SPC);
                vim_seq_tap(KC_DEL);
                vim_seq_tap(KC_LEFT);
                vim_emit_end();
                return;
            }
            case VIM_S: vim_line_op('c', vim_norm_count(), false); return; /* S = cc */
            case VIM_V: vim_enter_vline(); return;                         /* V */
            case VIM_G: {                                                  /* G = 文档末 */
                vim_count = 0;
                vim_emit_begin();
                vim_seq_chord(MOD_LCTL, KC_END);
                vim_emit_end();
                return;
            }
            case VIM_P: { /* P 粘贴到前/上方 */
                uint8_t c = vim_norm_count();
                (void)c; /* GAP-15：p/P 忽略 count */
                vim_emit_begin();
                if (vim_reg_linewise) vim_seq_tap(KC_HOME);
                vim_seq_chord(MOD_LCTL, KC_V);
                vim_emit_end();
                return;
            }
            case VIM_I: vim_insert_entry(INS_I_UPPER, n); return;
            case VIM_A: vim_insert_entry(INS_A_UPPER, n); return;
            case VIM_O: vim_insert_entry(INS_O_UPPER, n); return;
            case VIM_X: { /* X = 删光标前一字符 */
                uint8_t c = vim_norm_count();
                vim_emit_begin();
                for (uint8_t i = 0; i < c; i++) vim_seq_tap(KC_BSPC);
                vim_emit_end();
                return;
            }
            case VIM_DOLLAR: vim_count = 0; vim_key(KC_END); return; /* Shift+4 = $ */
            case VIM_CARET: vim_count = 0; vim_key(KC_HOME); return; /* Shift+6 = ^ */
            case VIM_COMM: vim_count = 0; vim_emit_begin(); vim_seq_tap(KC_TAB); vim_emit_end(); return; /* >> */
            case VIM_DOT: vim_count = 0; vim_emit_begin(); vim_seq_chord(MOD_LSFT, KC_TAB); vim_emit_end(); return; /* << */
            default: vim_count = 0; return; /* 其它 Shift+符号吞掉 */
        }
    }

    switch (kc) {
        case VIM_0: vim_count = 0; vim_emit_begin(); vim_seq_tap(KC_HOME); vim_seq_tap(KC_HOME); vim_emit_end(); return;
        case VIM_W: vim_move_word(0, vim_norm_count()); return;
        case VIM_B: vim_move_word(1, vim_norm_count()); return;
        case VIM_E: vim_move_word(0, vim_norm_count()); return;
        case VIM_G:
            if (vim_g_pending) {
                vim_g_pending = false;
                vim_count     = 0;
                vim_emit_begin();
                vim_seq_chord(MOD_LCTL, KC_HOME);
                vim_emit_end();
            } else {
                vim_g_pending = true;
            }
            return;
        case VIM_I: vim_insert_entry(INS_I, n); return;
        case VIM_A: vim_insert_entry(INS_A, n); return;
        case VIM_O: vim_insert_entry(INS_O, n); return;
        case VIM_P: { /* p：按寄存器类型定位 */
            vim_count = 0;
            vim_emit_begin();
            if (vim_reg_linewise) {
                vim_seq_tap(KC_END);
                vim_seq_tap(KC_RGHT);
            } else {
                vim_seq_tap(KC_RGHT);
            }
            vim_seq_chord(MOD_LCTL, KC_V);
            vim_emit_end();
            return;
        }
        case VIM_U: {
            uint8_t c = vim_norm_count();
            vim_emit_begin();
            for (uint8_t i = 0; i < c; i++) vim_seq_chord(MOD_LCTL, KC_Z);
            vim_emit_end();
            return;
        }
        case VIM_S: { /* s：改字符（范围 count） */
            uint8_t c = vim_norm_count();
            vim_emit_begin();
            for (uint8_t i = 0; i < c; i++) vim_seq_chord(MOD_LSFT, KC_RGHT);
            vim_seq_chord(MOD_LCTL, KC_X);
            vim_emit_end();
            vim_reg_linewise = 0;
            vim_enter_insert(INS_CHAR, 1);
            return;
        }
        case VIM_X: {
            uint8_t c = vim_norm_count();
            vim_emit_begin();
            for (uint8_t i = 0; i < c; i++) vim_seq_tap(KC_DEL);
            vim_emit_end();
            return;
        }
        case VIM_D: vim_g_pending = false; layer_move(VIM_LAYER_D_OP); return; /* 进操作符层，count 保留 */
        case VIM_C: vim_g_pending = false; layer_move(VIM_LAYER_C_OP); return;
        case VIM_Y: vim_g_pending = false; layer_move(VIM_LAYER_Y_OP); return;
        case VIM_V: vim_enter_visual(); return;
        case VIM_COMM: vim_count = 0; return; /* 无 Shift 吞 */
        case VIM_DOT: vim_count = 0; return;
        case VIM_SLSH:
            vim_count = 0;
            vim_emit_begin();
            vim_seq_chord(MOD_LCTL, KC_F);
            vim_emit_end();
            return;
        case VIM_SPACE:
            vim_count = 0;
            vim_arrow(KC_RGHT);
            return;
        case VIM_COUNT: {
            /* 物理列决定数字；4/6 位 + Shift 已在 Shift 分支处理 */
            uint8_t digit = record->event.key.col; /* (1,1)..(1,9) */
            vim_count = (digit >= 1 && digit <= VIM_COUNT_MAX) ? digit : 0;
            return;
        }
        case VIM_FN: vim_fn_press(); return;
        default:
            /* 数字 0 之外：MINS/EQL/BKSP/COMM/DOT/SLSH 等由位置处理 */
            break;
    }

    /* 位置特例（这些格用原生键码，避免额外占用 Vim 专用码） */
    uint8_t row = row0, col = col0;
    if (row == 1 && col == 11) { /* -：上一行行首 */
        vim_count = 0;
        vim_emit_begin();
        vim_seq_tap(KC_UP);
        vim_seq_tap(KC_HOME);
        vim_emit_end();
        return;
    }
    if (row == 1 && col == 12) { /* =：Shift 时下一行行首，无 Shift 吞 */
        vim_count = 0;
        if (shift) {
            vim_emit_begin();
            vim_seq_tap(KC_DOWN);
            vim_seq_tap(KC_HOME);
            vim_emit_end();
        }
        return;
    }
    if (row == 1 && col == 13) { /* Backspace：左移 */
        vim_count = 0;
        vim_arrow(KC_LEFT);
        return;
    }

    /* 其余：F 区/媒体/Enter/Tab/物理方向键/修饰键 -> 原样交给 QMK */
    vim_count = 0;
}

/* ===== 8. Visual / VLINE ===== */

static void vim_visual_key(uint16_t kc, keyrecord_t *record) {
    bool shift = vim_shift_down();
    uint8_t n  = vim_count ? vim_count : 1;
    uint8_t col = record->event.key.col;
    bool vline  = vim_mode_layer() == VIM_LAYER_VLINE;

    if (kc == VIM_G && !shift) {
        if (vim_g_pending) {
            vim_g_pending = false;
            vim_count = 0;
            vim_emit_begin();
            vim_seq_chord(MOD_LCTL | MOD_LSFT, KC_HOME);
            vim_emit_end();
        } else {
            vim_g_pending = true;
        }
        return;
    }
    if (kc == VIM_V) {
        if (vline && !shift) {
            /* VLINE -> 字符选（保持宿主选区，已知近似） */
            vim_count = 0;
            layer_move(VIM_LAYER_VISUAL);
            vim_vis_offset_valid = false;
        } else if (!vline && shift) {
            /* VISUAL -> VLINE：把字符选区扩成整行（GAP-09） */
            vim_count = 0;
            vim_emit_begin();
            vim_seq_chord(MOD_LSFT, KC_HOME);
            vim_seq_chord(MOD_LSFT, KC_HOME);
            vim_seq_chord(MOD_LSFT, KC_END);
            layer_move(VIM_LAYER_VLINE);
            vim_emit_end();
            vim_vis_line_down = true;
            vim_vis_offset_valid = false;
        }
        return;
    }
    switch (kc) {
        case VIM_COUNT: {
            uint8_t digit = col;
            vim_count = (digit >= 1 && digit <= VIM_COUNT_MAX) ? digit : 0;
            return;
        }
        case VIM_0:
            vim_count = 0;
            if (vline) return; /* VLINE 0 无操作，丢 count */
            vim_emit_begin();
            vim_seq_chord(MOD_LSFT, KC_HOME);
            vim_seq_chord(MOD_LSFT, KC_HOME);
            vim_emit_end();
            vim_vis_offset_valid = false;
            return;
        case VIM_DOLLAR:
            if (!shift) { vim_count = 4; return; }
            vim_count = 0;
            if (vline) return;
            vim_emit_begin();
            vim_seq_chord(MOD_LSFT, KC_END);
            vim_emit_end();
            vim_vis_offset_valid = false;
            return;
        case VIM_CARET:
            if (!shift) { vim_count = 6; return; }
            vim_count = 0;
            if (vline) return;
            vim_emit_begin();
            vim_seq_chord(MOD_LSFT, KC_HOME);
            vim_emit_end();
            vim_vis_offset_valid = false;
            return;
        case VIM_H:
            vim_count = 0;
            if (vline) return; /* 行选 h 不发键 */
            vim_visual_move(KC_LEFT, n);
            if (vim_vis_offset_valid) vim_vis_offset -= n;
            return;
        case VIM_L:
            vim_count = 0;
            if (vline) return;
            vim_visual_move(KC_RGHT, n);
            if (vim_vis_offset_valid) vim_vis_offset += n;
            return;
        case VIM_J:
            vim_count = 0;
            vim_visual_move(KC_DOWN, n);
            vim_vis_offset_valid = false;
            if (vline) vim_vis_line_down = true;
            return;
        case VIM_K:
            vim_count = 0;
            vim_visual_move(KC_UP, n);
            vim_vis_offset_valid = false;
            if (vline) vim_vis_line_down = false;
            return;
        case VIM_W:
        case VIM_E:
            vim_count = 0;
            if (vline) {
                vim_visual_move(KC_DOWN, n);
                vim_vis_line_down = true;
            } else {
                vim_visual_word(0, n);
            }
            vim_vis_offset_valid = false;
            return;
        case VIM_B:
            vim_count = 0;
            if (vline) {
                vim_visual_move(KC_UP, n);
                vim_vis_line_down = false;
            } else {
                vim_visual_word(1, n);
            }
            vim_vis_offset_valid = false;
            return;
        case VIM_G: /* Shift+G：文档末扩选 */
            vim_count = 0;
            vim_emit_begin();
            vim_seq_chord(MOD_LCTL | MOD_LSFT, KC_END);
            vim_emit_end();
            vim_vis_offset_valid = false;
            return;
        case VIM_D:
        case VIM_X: {
            vim_count = 0;
            if (vline && vim_vis_line_down) {
                vim_emit_begin();
                vim_seq_chord(MOD_LSFT, KC_RGHT);
                vim_emit_end();
            }
            vim_emit_begin();
            vim_seq_chord(MOD_LCTL, KC_X);
            vim_emit_end();
            vim_reg_linewise = vline ? 1 : 0;
            layer_move(VIM_LAYER_NORMAL);
            return;
        }
        case VIM_Y: {
            vim_count = 0;
            if (vline && vim_vis_line_down) {
                vim_emit_begin();
                vim_seq_chord(MOD_LSFT, KC_RGHT);
                vim_emit_end();
            }
            vim_emit_begin();
            vim_seq_chord(MOD_LCTL, KC_C);
            vim_emit_end();
            vim_key(KC_ESC);
            vim_reg_linewise = vline ? 1 : 0;
            /* 字符选：偏移可信且活动端在右端时补 Left×(hi-lo) 回选区起点 */
            if (!vline && vim_vis_offset_valid && vim_vis_offset > 0) {
                for (int16_t i = 0; i < vim_vis_offset; i++) vim_key(KC_LEFT);
            }
            vim_vis_offset_valid = false;
            layer_move(VIM_LAYER_NORMAL);
            return;
        }
        case VIM_C:
        case VIM_S: {
            vim_count = 0;
            if (vline && vim_vis_line_down) {
                vim_emit_begin();
                vim_seq_chord(MOD_LSFT, KC_RGHT);
                vim_emit_end();
            }
            vim_emit_begin();
            vim_seq_chord(MOD_LCTL, KC_X);
            if (vline) {
                vim_seq_chord(MOD_LSFT, KC_ENT);
                vim_seq_tap(KC_LEFT);
            }
            vim_emit_end();
            vim_reg_linewise = vline ? 1 : 0;
            vim_enter_insert(vline ? INS_LINE : INS_CHAR, 1);
            return;
        }
        case VIM_P: {
            vim_count = 0;
            vim_emit_begin();
            vim_seq_chord(MOD_LCTL, KC_V);
            vim_seq_tap(KC_ESC);
            vim_emit_end();
            layer_move(VIM_LAYER_NORMAL);
            return;
        }
        case VIM_FN: vim_fn_press(); return;
        default: break;
    }
    /* 未列出的键：吞掉留在原模式（GAP-07）；物理方向键/Enter/Tab 等也是 KC_NO */
    vim_count = 0;
}

/* ===== 9. 鼠标层 ===== */

static bool vim_mouse_is_dir_pos(uint8_t row, uint8_t col, uint16_t *kc_out) {
    if (row == 5 && col == 13) { *kc_out = MS_LEFT; return true; }
    if (row == 5 && col == 14) { *kc_out = MS_DOWN; return true; }
    if (row == 5 && col == 15) { *kc_out = MS_RGHT; return true; }
    if (row == 4 && col == 14) { *kc_out = MS_UP; return true; }
    return false;
}

/* 鼠标退出后把原键重识别（返回层内重新解析再走一遍处理） */
static void vim_replay_key(uint16_t kc, keyrecord_t *record);

static bool vim_mouse_press(uint16_t kc, keyrecord_t *record) {
    uint16_t mdir = 0;
    uint8_t row = record->event.key.row, col = record->event.key.col;

    /* 方向键按物理位置解析，必须排在「是否鼠标键」之前 */
    if (vim_mouse_is_dir_pos(row, col, &mdir)) {
        register_code((uint8_t)mdir);
        return vim_consume_key(record, REL_MOUSE, mdir);
    }
    if (vim_pos_is(record, POS_ESC_ROW, POS_ESC_COL)) {
        vim_exit_mouse(false); /* Esc：专用退出，零帧，不恢复选区模型 */
        return vim_consume_key(record, REL_NONE, 0);
    }
    if (kc == VIM_FN) {
        vim_fn_press();
        return vim_consume_key(record, REL_NONE, 0);
    }
    if (kc == MS_LEFT || kc == MS_DOWN || kc == MS_UP || kc == MS_RGHT) {
        uint16_t out = kc;
        if (vim_shift_down()) {
            if (kc == MS_DOWN) out = MS_WHLD;
            else if (kc == MS_UP) out = MS_WHLU;
        }
        register_code((uint8_t)out);
        return vim_consume_key(record, REL_MOUSE, out);
    }
    if (kc == MS_BTN1 || kc == MS_BTN2) {
        register_code((uint8_t)kc); /* 按住 = 拖动，松开 = 单击 */
        return vim_consume_key(record, REL_MOUSE, kc);
    }
    /* Shift 不退出，正常发给宿主 */
    if (kc == KC_LSFT || kc == KC_RSFT) return true;

    /* 其它键/Ctrl/Alt/GUI/Caps：退出鼠标模式并重新识别该键码（非 Esc 退出恢复选区模型） */
    vim_exit_mouse(true);
    uint8_t back = vim_mode_layer();
    uint8_t lookup = (back == VIM_NO_LAYER) ? vim_base_layer() : back;
    uint16_t resolved = vim_resolve_on(lookup, row, col);
    if (resolved == KC_NO || resolved == KC_TRNS) {
        return vim_consume_key(record, REL_NONE, 0);
    }
    vim_replay_key(resolved, record);
    return false;
}

/* ===== 10. 重识别 / 透传重放 ===== */

/* 在目标层解析出的键码上重新执行一次按键处理。
 * 注意：这里不依赖 QMK 的 action（此时 QMK 已按旧层解析过动作缓存），
 * 自定义码转交 process_record_kb（带重放保护），普通键手动 register/unregister。 */
static void vim_replay_key(uint16_t kc, keyrecord_t *record) {
    /* Vim 专用码：按目标模式层重新分发 press */
    if (kc == VIM_ESC) {
        vim_esc_press(record);
        return;
    }
    if (kc == VIM_FN) {
        vim_fn_press();
        return;
    }
    if (kc >= QK_USER_0 && kc <= QK_USER_31) {
        uint8_t mode = vim_mode_layer();
        if (mode == VIM_LAYER_NORMAL) {
            vim_normal_key(kc, record);
            bool found = false;
            for (uint8_t i = 0; i < vim_consume_n; i++) {
                if (vim_consume[i].row == record->event.key.row && vim_consume[i].col == record->event.key.col) found = true;
            }
            if (!found) vim_consume_key(record, REL_NONE, 0);
        } else if (mode == VIM_LAYER_VISUAL || mode == VIM_LAYER_VLINE) {
            vim_visual_key(kc, record);
            bool found = false;
            for (uint8_t i = 0; i < vim_consume_n; i++) {
                if (vim_consume[i].row == record->event.key.row && vim_consume[i].col == record->event.key.col) found = true;
            }
            if (!found) vim_consume_key(record, REL_NONE, 0);
        } else {
            vim_consume_key(record, REL_NONE, 0);
        }
        return;
    }
    if (kc == KC_NO) {
        vim_consume_key(record, REL_NONE, 0);
        return;
    }
    /* 原厂自定义码（QK_KB_0..QK_KB_23）：转交 process_record_kb，release 再转交一次 */
    if (kc >= QK_KB_0 && kc <= QK_KB_23) {
        vim_in_replay = true;
        process_record_kb(kc, record);
        vim_in_replay = false;
        vim_consume_key(record, REL_KB, kc);
        return;
    }
    /* 普通键/修饰键：手动按住，release 时松开 */
    register_code16(kc);
    vim_consume_key(record, REL_UNREG, kc);
}

/* ===== 11. 按键入口 ===== */

static bool vim_press(uint16_t keycode, keyrecord_t *record) {
    uint8_t row = record->event.key.row, col = record->event.key.col;
    vim_action_budget = 0; /* 单条命令动作预算复位（§5.5 / GAP-12） */

    /* 右 Alt 全局拦截（Vim 开/关都成立；不产生 RAlt/RGui 修饰） */
    if (row == POS_RALT_ROW && col == POS_RALT_COL) {
        layer_on(VIM_LAYER_FUNCTION);
        return false;
    }

    if (fn_hold) return true; /* Fn 按住：原厂 Fn 层原生解析（GAP-03 原厂优先） */

    /* FUNCTION(15)：除功能键外全部 KC_NO -> 吞掉 */
    if (vim_function_active()) {
        if (keycode == VIM_TOGGLE) {
            vim_toggle();
            return vim_consume_key(record, REL_NONE, 0);
        }
        if (keycode == VIM_MOUSE_ENTER) {
            if (vim_mode_layer() == VIM_LAYER_MOUSE) {
                vim_exit_mouse(true);
            } else {
                vim_enter_mouse();
            }
            return vim_consume_key(record, REL_NONE, 0);
        }
        if (keycode == KC_NO) return vim_consume_key(record, REL_NONE, 0);
        return true; /* F1-F12 / 音量亮度 / BAT_SHOW / LNK_* 等原厂键 */
    }

    if (!vim_enabled) return true;

    /* Vim 模式层 */
    uint8_t mode = vim_mode_layer();
    if (mode == VIM_NO_LAYER) {
        /* Insert */
        if (vim_pos_is(record, POS_ESC_ROW, POS_ESC_COL)) return vim_esc_press(record);
        /* 计数插入录制：入口后、Esc 前发出的字符键（非修饰/非层键，<0x7C00） */
        if (ins_active && ins_repeat > 1 && keycode < 0x0100 && keycode != KC_NO && keycode != KC_TRNS &&
            !IS_MODIFIER_KEYCODE(keycode)) {
            ins_nonempty = true;
            if (ins_rec_n < VIM_INSERT_REC_MAX) ins_rec[ins_rec_n++] = keycode;
            else ins_overflow = true;
        } else if (keycode < 0x0100 && keycode != KC_NO && keycode != KC_TRNS && !IS_MODIFIER_KEYCODE(keycode)) {
            ins_nonempty = true;
        }
        return true;
    }

    if (mode == VIM_LAYER_MOUSE) return vim_mouse_press(keycode, record);

    /* 模式层 Esc 位统一走 Esc 判定 */
    if (keycode == VIM_ESC) return vim_esc_press(record);

    /* VIM_FN 位 */
    if (keycode == VIM_FN) {
        vim_fn_press();
        return vim_consume_key(record, REL_NONE, 0);
    }

    /* Ctrl/Alt/GUI 组合（§2.2.3 / §2.2.4）：普通键按 BASE 值透传，命令不执行 */
    if (mode == VIM_LAYER_NORMAL && vim_any_ext_mod()) {
        bool ctrl_only = vim_ctrl_down() && !vim_alt_down() && !vim_gui_down();
        vim_count     = 0;
        vim_g_pending = false;
        if (ctrl_only && (keycode == VIM_COUNT || keycode == VIM_0)) {
            uint8_t digit = (keycode == VIM_0) ? 0 : col; /* (1,1)..(1,9) */
            if (digit <= 9) {
                uint16_t kc = KC_1 + (digit ? digit - 1 : 9); /* 1..9,0 -> KC_1..KC_0 */
                vim_tap(kc);                                 /* 物理 Ctrl 仍在 -> Ctrl+数字 */
                return vim_consume_key(record, REL_NONE, 0);
            }
        }
        if (ctrl_only && vim_pos_is(record, 2, 2)) { /* Ctrl+f = PageDown */
            uint8_t m = get_mods();
            del_mods(m & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL)));
            vim_tap(KC_PGDN);
            add_mods(m & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL)));
            return vim_consume_key(record, REL_NONE, 0);
        }
        if (ctrl_only && vim_pos_is(record, 4, 6)) { /* Ctrl+b = PageUp */
            uint8_t m = get_mods();
            del_mods(m & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL)));
            vim_tap(KC_PGUP);
            add_mods(m & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL)));
            return vim_consume_key(record, REL_NONE, 0);
        }
        uint16_t base = vim_resolve_on(vim_base_layer(), row, col);
        if (base != KC_NO && base != KC_TRNS) {
            vim_tap(base); /* 保留物理修饰（Ctrl/Alt/GUI/Shift）发 BASE 值 */
            return vim_consume_key(record, REL_NONE, 0);
        }
        return vim_consume_key(record, REL_NONE, 0);
    }

    if (vim_layer_is_op(mode)) {
        /* 操作符层：修饰键位不取消命令，按 BASE 修饰键按住/松开 */
        if (row == 4 && (col == 0 || col == 13)) {
            uint16_t m = (col == 0) ? KC_LSFT : KC_RSFT;
            register_code16(m);
            return vim_consume_key(record, REL_UNREG, m);
        }
        if (row == 5 && (col == 0 || col == 1 || col == 2)) {
            uint16_t m = vim_resolve_on(vim_base_layer(), row, col);
            if (m != KC_NO && m != KC_TRNS && IS_MODIFIER_KEYCODE(m)) {
                register_code16(m);
                return vim_consume_key(record, REL_UNREG, m);
            }
            return vim_consume_key(record, REL_NONE, 0);
        }
        if (row == 3 && col == 14) { /* 右 Ctrl */
            register_code16(KC_RCTL);
            return vim_consume_key(record, REL_UNREG, KC_RCTL);
        }
        if (row == 3 && col == 0) { /* Caps = Ctrl（操作符层按非目标重识别前先按 Ctrl 处理） */
            register_code16(KC_LCTL);
            return vim_consume_key(record, REL_UNREG, KC_LCTL);
        }

        /* 方向键（KC_TRNS 解析成 Normal 的箭头）当目标：→/←=l，↓=j，↑=k */
        if (keycode == KC_LEFT || keycode == KC_RGHT) { vim_operator_target(mode, VIM_L, vim_shift_down()); return vim_consume_key(record, REL_NONE, 0); }
        if (keycode == KC_DOWN) { vim_operator_target(mode, VIM_J, vim_shift_down()); return vim_consume_key(record, REL_NONE, 0); }
        if (keycode == KC_UP) { vim_operator_target(mode, VIM_K, vim_shift_down()); return vim_consume_key(record, REL_NONE, 0); }

        if (keycode == VIM_DOLLAR) {
            if (vim_shift_down()) {
                vim_operator_target(mode, VIM_DOLLAR, true);
            } else {
                layer_move(VIM_LAYER_NORMAL);
                vim_count = 4; /* GAP-05：d4 取消命令，4 成为 Normal 新 count */
            }
            return vim_consume_key(record, REL_NONE, 0);
        }
        if (vim_op_g_pending && keycode != VIM_G) vim_op_g_pending = false;
        if (keycode == VIM_PASS) {
            /* 非目标键：切回原模式层重新识别（§1.4.2） */
            layer_move(VIM_LAYER_NORMAL);
            uint16_t resolved = vim_resolve_on(VIM_LAYER_NORMAL, row, col);
            vim_op_g_pending = false;
            vim_replay_key(resolved, record);
            return false;
        }
        vim_operator_target(mode, keycode, vim_shift_down());
        return vim_consume_key(record, REL_NONE, 0);
    }

    if (mode == VIM_LAYER_VISUAL || mode == VIM_LAYER_VLINE) {
        if (IS_MODIFIER_KEYCODE(keycode)) return true; /* 修饰键原生透传，不吞 */
        vim_visual_key(keycode, record);
        /* visual 命令可能已经切换了层/登记了消费；统一保证 release 配对 */
        for (uint8_t i = 0; i < vim_consume_n; i++) {
            if (vim_consume[i].row == row && vim_consume[i].col == col) return false;
        }
        return vim_consume_key(record, REL_NONE, 0);
    }

    /* Normal：g 前缀时其它键回到原模式重新识别（这里直接按 Normal 处理即可） */
    if (keycode == KC_NO) {
        /* 字母/符号：吞掉并清未完成命令 */
        vim_g_pending = false;
        vim_count     = 0;
        return vim_consume_key(record, REL_NONE, 0);
    }
    /* 修饰键/物理方向键/Enter/Tab/F 区等：原样透传 */
    if (IS_MODIFIER_KEYCODE(keycode) || keycode == KC_ENT || keycode == KC_TAB || keycode == KC_HOME ||
        keycode == KC_END || keycode == KC_PGUP || keycode == KC_PGDN || keycode == KC_INS || keycode == KC_DEL ||
        keycode == KC_ESC) {
        return true;
    }
    /* F 行 / Print / Ins / Del / Home / End / PgUp / PgDn / Tab / Enter：按位置原样透传 */
    if (row == 0 || (row == 2 && (col == 14 || col == 15 || col == 16)) || (row == 1 && (col == 15 || col == 16)) ||
        (row == 2 && col == 0) || (row == 3 && col == 13)) {
        return true;
    }
    if ((keycode == KC_UP || keycode == KC_DOWN || keycode == KC_LEFT || keycode == KC_RGHT) && !vim_is_hjkl_pos(record)) {
        /* 物理方向键：原样透传 */
        return true;
    }
    vim_normal_key(keycode, record);
    /* 命令是否已登记消费（Esc/Fn 等已在前面返回） */
    for (uint8_t i = 0; i < vim_consume_n; i++) {
        if (vim_consume[i].row == row && vim_consume[i].col == col) return false;
    }
    return vim_consume_key(record, REL_NONE, 0);
}

static bool vim_release(uint16_t keycode, keyrecord_t *record) {
    uint8_t row = record->event.key.row, col = record->event.key.col;

    if (row == POS_RALT_ROW && col == POS_RALT_COL) {
        layer_off(VIM_LAYER_FUNCTION);
        return false;
    }
    if (fn_hold && row == POS_FN_ROW && col == POS_FN_COL) {
        vim_fn_release();
        return false;
    }
    if (row == POS_ESC_ROW && col == POS_ESC_COL && esc_active) {
        return vim_esc_release();
    }

    vim_consume_t item;
    if (vim_consume_pop(row, col, &item)) {
        switch (item.kind) {
            case REL_UNREG: unregister_code16(item.kc); break;
            case REL_MOUSE: unregister_code((uint8_t)item.kc); break;
            case REL_KB:
                vim_in_replay = true;
                process_record_kb(item.kc, record);
                vim_in_replay = false;
                break;
            default: break;
        }
        return false;
    }
    return true; /* 未被吞的按键交给 QMK（按下时缓存的层解析） */
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    /* Fn 重放（process_record_kb 递归进入）时直接放行，避免二次拦截 */
    if (vim_in_replay) return true;

    /* 影子更新：右 Alt 位不记录（它不产生修饰，只进 FUNCTION 层） */
    if (!(record->event.key.row == POS_RALT_ROW && record->event.key.col == POS_RALT_COL)) {
        vim_shadow_update(keycode, record->event.pressed);
    }

    if (record->event.pressed) return vim_press(keycode, record);
    return vim_release(keycode, record);
}

/* ===== 12. 灯光状态（§2.1.5；落点见承接报告 §3.2：LED0 + LED80） ===== */

static void vim_state_color(uint8_t *r, uint8_t *g, uint8_t *b) {
    uint8_t mode = vim_mode_layer();
    bool grace   = vim_enabled && mode == VIM_NO_LAYER && vim_grace_window();
    if (!vim_enabled) { *r = 128; *g = 0; *b = 0; return; }          /* 红：Vim 关闭 */
    if (mode == VIM_LAYER_MOUSE) { *r = 0; *g = 127; *b = 128; return; }   /* 青：鼠标 */
    if (mode == VIM_LAYER_VISUAL) { *r = 63; *g = 0; *b = 128; return; }  /* 紫：字符选 */
    if (mode == VIM_LAYER_VLINE) { *r = 128; *g = 0; *b = 127; return; }  /* 洋红：行选 */
    if (mode == VIM_LAYER_NORMAL) {
        if (vim_count) { *r = 127; *g = 128; *b = 0; return; } /* 黄：Normal + 数字 */
        *r = 0; *g = 0; *b = 128; return;                     /* 蓝：Normal 空闲 */
    }
    if (grace) { *r = 128; *g = 63; *b = 0; return; }          /* 橙：3 秒宽限 */
    *r = 0; *g = 128; *b = 0;                                 /* 绿：Insert */
}

void vim_indicators(void) {
#ifdef RGB_MATRIX_ENABLE
    uint8_t r, g, b;
    vim_state_color(&r, &g, &b);
    /* 跟随用户亮度（rgb_matrix_set_color 不做缩放），并设下限避免状态灯消失 */
    uint8_t val   = rgb_matrix_get_val();
    uint8_t scale = val < 24 ? 24 : val;
    uint8_t rr    = (uint8_t)(((uint16_t)r * scale) / 255);
    uint8_t gg    = (uint8_t)(((uint16_t)g * scale) / 255);
    uint8_t bb    = (uint8_t)(((uint16_t)b * scale) / 255);
#if RGB_MATRIX_LED_COUNT > 0
    rgb_matrix_set_color(0, rr, gg, bb); /* 主锚点：Esc */
#endif
#if RGB_MATRIX_LED_COUNT > 80
    rgb_matrix_set_color(80, rr / 2, gg / 2, bb / 2); /* 辅锚点：Space（V=64） */
#endif
#endif
}

/* ===== 13. 初始化 ===== */

void vim_init(void) {
    vim_enabled          = true;
    fn_hold              = false;
    fn_return_layer      = VIM_NO_LAYER;
    vim_count            = 0;
    vim_g_pending        = false;
    vim_op_g_pending     = false;
    vim_reg_linewise     = 0;
    vim_mouse_active     = false;
    vim_mouse_return     = VIM_NO_LAYER;
    vim_vis_offset       = 0;
    vim_vis_offset_valid = false;
    vim_vis_line_down    = true;
    ins_active           = true; /* 开机即 Insert：跟踪本次插入会话 */
    ins_kind             = INS_NONE;
    ins_repeat           = 1;
    ins_nonempty         = false;
    ins_rec_n            = 0;
    ins_overflow         = false;
    esc_active           = false;
    vim_grace_active     = false;
    vim_shadow           = 0;
    vim_consume_n        = 0;
    vim_emit_session     = false;
    vim_in_replay        = false;
}
