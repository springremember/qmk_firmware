/*
qmk-vim-alt / NuPhy Air75 V2 —— 修饰影子、同 scan 补判、发键原语、消费栈

设计要点（规格 §2.10 / §5.8.1 / §5.8.2 / §5.8.3 / §5.8.7）：
  - 影子记录「物理上按着哪些修饰」，在按键回调入口按解析后键码更新；
    Caps 位 (3,0) 另按物理位置识别为左 Ctrl。
  - 同 scan 兜底：影子 | raw_matrix（去抖前快照），raw 读取封装成可替换钩子。
  - 发键前清用户物理修饰；唯一例外是归一化方向键保留 Ctrl/Alt/GUI、只清 Shift。
  - 修饰 + 键用 weak mods 合成一份报告（单报告和弦）。
  - 消费栈存物理位置，固定 32 项；满时不再压入（宁可多放行一个松开）。
*/
#include "vim.h"

#include "action_util.h"
#include "modifiers.h"

/* 去抖前的物理矩阵（QMK 核心 matrix_common.c 定义） */
extern matrix_row_t raw_matrix[MATRIX_ROWS];

/* 候选修饰位数量 / 影子来源跟踪（定义在下方，reset 需要提前可见） */
#define VIM_MOD_POS_COUNT 7
static uint8_t shadow_pos_bit[VIM_MOD_POS_COUNT];

/* ------------------------------------------------------------------ */
/* 修饰影子                                                           */
/* ------------------------------------------------------------------ */
static uint8_t shadow_mods;

/* LM(layer, mod) 的 5bit mods 映射到 8bit MOD_BIT 布局 */
static uint8_t mod5_to_modbit(uint8_t mod5) {
    uint8_t r = 0;
    for (uint8_t i = 0; i < 4; i++) {
        if (mod5 & (1 << i)) {
            r |= (mod5 & 0x10) ? (1 << (i + 4)) : (1 << i);
        }
    }
    return r;
}

void vim_shadow_update(uint16_t keycode, bool pressed) {
    uint8_t bit = 0;
    switch (keycode) {
        case KC_LSFT: bit = MOD_BIT_LSHIFT; break;
        case KC_RSFT: bit = MOD_BIT_RSHIFT; break;
        case KC_LCTL: bit = MOD_BIT_LCTRL; break;
        case KC_RCTL: bit = MOD_BIT_RCTRL; break;
        case KC_LALT: bit = MOD_BIT_LALT; break;
        case KC_RALT: bit = MOD_BIT_RALT; break;
        case KC_LGUI: bit = MOD_BIT_LGUI; break;
        case KC_RGUI: bit = MOD_BIT_RGUI; break;
        default:
            if (IS_QK_LAYER_MOD(keycode)) {
                bit = mod5_to_modbit(keycode & 0x1F);
            }
            break;
    }
    if (!bit) return;
    if (pressed) {
        shadow_mods |= bit;
    } else {
        shadow_mods &= ~bit;
    }
}

/* Caps 物理位 (3,0)：两档都当左 Ctrl（规格 §2.10.1 / §2.1.3） */
void vim_shadow_caps(bool pressed) {
    if (pressed) {
        shadow_mods |= MOD_BIT_LCTRL;
    } else {
        shadow_mods &= ~MOD_BIT_LCTRL;
    }
}

void vim_shadow_reset(void) {
    shadow_mods = 0;
    for (uint8_t i = 0; i < VIM_MOD_POS_COUNT; i++) shadow_pos_bit[i] = 0;
}

uint8_t vim_shadow_mods(void) { return shadow_mods; }

/*
 * raw matrix 补判钩子：默认读真实矩阵；主机测试可提供同名强符号替换。
 * 只允许在按键事件路径调用（规格 §2.10.2）。
 *
 * known 位 = raw 在当前 keymap 下确实能观测到的物理修饰位（复审-2 I-3）：
 * 每个候选位先用 keymap 解析当前键码，只有它确实是修饰键/LM 才允许 raw 参与；
 * 这样 VIA 改修饰位/VIA 改键后不会再用「旧位置」误判。
 */

/* 键码 → 8bit MOD_BIT（含 LM() 的 5bit 修饰） */
static uint8_t modbit_of_keycode(uint16_t kc) {
    switch (kc) {
        case KC_LSFT: return MOD_BIT_LSHIFT;
        case KC_RSFT: return MOD_BIT_RSHIFT;
        case KC_LCTL: return MOD_BIT_LCTRL;
        case KC_RCTL: return MOD_BIT_RCTRL;
        case KC_LALT: return MOD_BIT_LALT;
        case KC_RALT: return MOD_BIT_RALT;
        case KC_LGUI: return MOD_BIT_LGUI;
        case KC_RGUI: return MOD_BIT_RGUI;
        default:
            if (IS_QK_LAYER_MOD(kc)) return mod5_to_modbit(kc & 0x1F);
            return 0;
    }
}

/* 本键盘的候选修饰位（不含右 Alt (5,9)：它是 FUNCTION 入口）。
 * (5,1)/(5,2) 的 Alt/GUI 由 keymap 决定，Mac/Win 档自动正确。 */
static const uint8_t vim_mod_positions[VIM_MOD_POS_COUNT][2] = {
    {4, 0},  /* LShift */
    {4, 13}, /* RShift */
    {5, 0},  /* LCtrl */
    {3, 14}, /* RCtrl */
    {5, 1},  /* Opt/Win */
    {5, 2},  /* Cmd/Alt */
    {3, 0},  /* Caps（BASE 已映射为 KC_LCTL） */
};

static uint8_t raw_scan(uint8_t *known_mask) {
    uint8_t mods = 0, known = 0;
#if defined(MATRIX_ROWS) && defined(MATRIX_COLS)
    for (uint8_t i = 0; i < VIM_MOD_POS_COUNT; i++) {
        uint8_t row = vim_mod_positions[i][0];
        uint8_t col = vim_mod_positions[i][1];
        uint8_t bit = modbit_of_keycode(vim_key_at(vim_base_layer(), row, col));
        if (!bit) continue; /* 该位当前不是修饰键：raw 不参与（影子权威） */
        /* Caps 位按层参数化：Fn/FUNCTION 层解析为 KC_CAPS，不得再借 BASE 映射
         * 把 raw 当成 Ctrl 注入（P1-3 / fn_caps 语义）。 */
        if (i == 6) {
            uint8_t l = vim_current_layer();
            if (l == VIM_LAYER_FN_MAC || l == VIM_LAYER_FN_WIN || l == VIM_LAYER_FUNCTION) continue;
        }
        known |= bit;
        if (raw_matrix[row] & ((matrix_row_t)1 << col)) mods |= bit;
    }
#endif
    if (known_mask) *known_mask = known;
    return mods;
}

__attribute__((weak)) uint8_t vim_platform_raw_mods(void) { return raw_scan(NULL); }

/* raw 可观测位掩码：有几何即 8 位全可观测（本文件候选位过滤负责 VIA 改键）；
 * 无几何返回 0，全部退回影子。可被主机夹具替换（README §2.10.2）。 */
__attribute__((weak)) uint8_t vim_platform_raw_known_mask(void) {
#if defined(MATRIX_ROWS) && defined(MATRIX_COLS)
    return 0xFF;
#else
    return 0x00;
#endif
}

/* 影子来源跟踪：某候选物理位当前由哪个 MOD_BIT 占着（0=无）。
 * 用于「同 scan 松开」：只有影子该 bit 确实来自这些候选位、且 raw 已全松时才清除，
 * VIA 把修饰键移到非候选位时不会误清（复审 I-6）。 */

static int8_t mod_pos_index(uint8_t row, uint8_t col) {
    for (uint8_t i = 0; i < VIM_MOD_POS_COUNT; i++) {
        if (vim_mod_positions[i][0] == row && vim_mod_positions[i][1] == col) return (int8_t)i;
    }
    return -1;
}

void vim_shadow_pos_update(uint8_t row, uint8_t col, uint16_t keycode, bool pressed) {
    int8_t idx = mod_pos_index(row, col);
    if (idx < 0) return;
    if (!pressed) {
        shadow_pos_bit[idx] = 0;
        return;
    }
    uint8_t bit = modbit_of_keycode(keycode);
    /* Fn/FUNCTION 的 Caps 位解析为 KC_CAPS，不按 Ctrl 记录来源（P1-3） */
    shadow_pos_bit[idx] = bit;
}

uint8_t vim_mods_effective(void) {
    /* §2.10.1：影子为主；§2.10.2：raw 只对「当前 keymap 下确实映射为修饰键」的
     * known 位做同 scan 补判。必须走可替换弱钩子（README §2.10.2 / 第四轮裁决）：
     * 不做 static raw_scan() 直调，A 夹具可用 --wrap 提供强符号替换。 */
    uint8_t known = vim_platform_raw_known_mask();
    uint8_t raw   = vim_platform_raw_mods();
    uint8_t mods  = shadow_mods;

    if (!known && !raw) return shadow_mods; /* 无矩阵几何：完全退回影子 */
    mods |= raw;                            /* 同 scan 刚按下：补 known 位 */
    /* 同 scan 刚松开：raw 聚合值已无该 bit（其它同 bit 来源按着时 raw 仍有），
     * 只有当影子的该 bit 来自候选位时才清（VIA 改到非候选位时影子权威）。 */
    for (uint8_t i = 0; i < VIM_MOD_POS_COUNT; i++) {
        uint8_t src = shadow_pos_bit[i];
        if (!src || (raw & src)) continue;
        mods &= (uint8_t)~src;
    }
    return mods;
}

bool vim_shift_effective(void) { return (vim_mods_effective() & (MOD_BIT_LSHIFT | MOD_BIT_RSHIFT)) != 0; }
bool vim_ctrl_effective(void) { return (vim_mods_effective() & (MOD_BIT_LCTRL | MOD_BIT_RCTRL)) != 0; }
bool vim_alt_effective(void) { return (vim_mods_effective() & (MOD_BIT_LALT | MOD_BIT_RALT)) != 0; }
bool vim_gui_effective(void) { return (vim_mods_effective() & (MOD_BIT_LGUI | MOD_BIT_RGUI)) != 0; }
bool vim_shift_physical(void) { return (shadow_mods & (MOD_BIT_LSHIFT | MOD_BIT_RSHIFT)) != 0; }

/* 方向键保留 Ctrl/Alt/GUI，只清 Shift（规格 §2.10.3 / §5.8.2 唯一例外） */
uint8_t vim_mods_arrow(void) {
    return vim_mods_effective() & (MOD_BIT_LCTRL | MOD_BIT_RCTRL | MOD_BIT_LALT | MOD_BIT_RALT | MOD_BIT_LGUI | MOD_BIT_RGUI);
}

/* ------------------------------------------------------------------ */
/* 发键原语                                                           */
/* ------------------------------------------------------------------ */
static uint8_t emit_saved_mods;

/* 单条命令动作预算（规格 §5.5：单条命令最多 250 个按键动作） */
static uint16_t action_used;

void vim_action_reset(void) { action_used = 0; }
bool vim_action_left(void) { return action_used < VIM_MAX_ACTIONS; }
uint16_t vim_action_used(void) { return action_used; }

static inline void action_tick(void) {
    if (action_used < 0xFFFF) action_used++;
}

/* 开始发键：清掉物理修饰（keep 为要保留的 8bit MOD_BIT 掩码），暂不发送报告 */
static void emit_begin(uint8_t keep) {
    emit_saved_mods = get_mods();
    uint8_t target;
    if (keep) {
        /* 方向键：用「有效修饰」（影子+raw 同 scan 补判）合成单报告，
         * 只保留 keep 位（Ctrl/Alt/GUI），丢弃旧 Shift（D-2）。 */
        target = (uint8_t)(vim_mods_effective() & keep);
    } else {
        target = 0;
    }
    if (target != emit_saved_mods) {
        set_mods(target);
    }
}

/* 结束发键：恢复物理修饰；状态有变化时补一份报告 */
static void emit_end(void) {
    if (get_mods() != emit_saved_mods) {
        set_mods(emit_saved_mods);
        send_keyboard_report();
    }
}

void vim_emit_key(uint16_t kc) {
    action_tick();
    emit_begin(0);
    register_code(kc);
    unregister_code(kc);
    emit_end();
}

/* 单报告和弦：mods 用 weak mods 合进按下那一份报告 */
void vim_emit_chord(uint8_t mods, uint16_t kc) { mods = 0;
    action_tick();
    emit_begin(0);
    if (mods) add_weak_mods(mods);
    register_code(kc);
    unregister_code(kc);
    if (mods) {
        del_weak_mods(mods);
        send_keyboard_report(); /* 清掉报告里的修饰，避免宿主残留 */
    }
    emit_end();
}

void vim_emit_n(uint16_t kc, uint8_t n) {
    if (n == 0) n = 1;
    for (uint8_t i = 0; i < n && i < VIM_MAX_REPEAT; i++) {
        if (!vim_action_left()) break;
        vim_emit_key(kc);
    }
}

void vim_emit_arrow(uint16_t kc, uint8_t n) {
    if (n == 0) n = 1;
    for (uint8_t i = 0; i < n && i < VIM_MAX_REPEAT; i++) {
        if (!vim_action_left()) break;
        action_tick();
        emit_begin(vim_mods_arrow());
        register_code(kc);
        unregister_code(kc);
        emit_end();
    }
}

void vim_emit_seq(const uint16_t *seq, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) {
        if (seq[i] & 0xFF00) {
            /* 高字节是修饰：S(KC_XXX) 这一类 */
            vim_emit_chord((seq[i] >> 8) & 0xFF, seq[i] & 0xFF);
        } else {
            vim_emit_key(seq[i]);
        }
    }
}

/* ------------------------------------------------------------------ */
/* 消费栈：存物理位置，固定 32 项（规格 §5.8.3）                       */
/* ------------------------------------------------------------------ */
typedef struct {
    uint8_t  row;
    uint8_t  col;
    uint8_t  kind;
    uint8_t  layer;
    uint16_t data;
    bool     used;
} vim_consume_t;

static vim_consume_t consume_stack[VIM_CONSUME_STACK_SIZE];

void vim_consume_push(uint8_t row, uint8_t col, uint8_t kind, uint16_t data, uint8_t layer) {
    for (uint8_t i = 0; i < VIM_CONSUME_STACK_SIZE; i++) {
        if (!consume_stack[i].used) {
            consume_stack[i].used  = true;
            consume_stack[i].row   = row;
            consume_stack[i].col   = col;
            consume_stack[i].kind  = kind;
            consume_stack[i].data  = data;
            consume_stack[i].layer = layer;
            return;
        }
    }
    /* 栈满：宁可多放行一个松开，也不挤掉有效项 */
}

bool vim_consume_take(uint8_t row, uint8_t col, uint8_t *kind, uint16_t *data, uint8_t *layer) {
    for (uint8_t i = 0; i < VIM_CONSUME_STACK_SIZE; i++) {
        if (consume_stack[i].used && consume_stack[i].row == row && consume_stack[i].col == col) {
            if (kind) *kind = consume_stack[i].kind;
            if (data) *data = consume_stack[i].data;
            if (layer) *layer = consume_stack[i].layer;
            consume_stack[i].used = false;
            return true;
        }
    }
    return false;
}

void vim_consume_clear(void) {
    for (uint8_t i = 0; i < VIM_CONSUME_STACK_SIZE; i++) {
        consume_stack[i].used = false;
    }
}

/* 是否有残留的消费/影子状态（vim_matrix_task 的睡眠/断链复位用） */
bool vim_consume_dirty(void) {
    if (shadow_mods) return true;
    for (uint8_t i = 0; i < VIM_CONSUME_STACK_SIZE; i++) {
        if (consume_stack[i].used) return true;
    }
    return false;
}
