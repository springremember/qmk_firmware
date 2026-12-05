/*
 * qmk-vim-alt / NuPhy Air75 V2 / A 版实现（vim-a）
 *
 * Vim 运行期引擎：把「一条 Vim 命令」翻译成一串真实按键，并在所有模式下
 * 接管按键事件。结构：
 *
 *   1. 物理修饰影子 + 同 scan 补判（raw matrix 钩子）
 *   2. 发键接口（单键 / 重复 / 和弦 / 序列 / 修饰按住 / 清修饰与恢复）
 *   3. 消费栈（按物理位置配对，固定 32 项）
 *   4. 模式状态机（Insert / Normal / 操作符 / Visual / VLINE / 鼠标 / FUNCTION）
 *   5. Esc 判定与 3 秒宽限期
 *   6. 插入录制与计数插入重放
 *   7. 灯光状态（Esc LED0 + Space LED80）
 *
 * 约束（README §5.8）：
 *   - 零周期钩子：所有发键都在按键事件内同步完成，没有队列、没有后台排空；
 *   - 命令只在 press 执行一次；release 只做消费栈配对；
 *   - 发键前清物理修饰、发完恢复；方向键例外（保留 Ctrl/Alt/GUI，只清 Shift）；
 *   - 不用 tap_code16（TAP_CODE_DELAY=8 会拖慢无线），一律 register/unregister。
 */

#include QMK_KEYBOARD_H

#include "vim_engine.h"
#include "vim_keycodes.h"

#ifdef DYNAMIC_KEYMAP_ENABLE
#    include "dynamic_keymap.h"
#endif

/* keymap.c 中的 16 层静态层表（层 8-15 走静态表；0-7 走 VIA 动态键图）。 */
extern const uint16_t keymaps[][MATRIX_ROWS][MATRIX_COLS];

/* quantum/matrix_common.c:22 —— 去抖前的物理矩阵快照，用于同 scan 补判。 */
extern matrix_row_t raw_matrix[MATRIX_ROWS];

/* ------------------------------------------------------------------------- */
/* 可替换的物理矩阵钩子（README §2.10.2）                                      */
/* ------------------------------------------------------------------------- */

__attribute__((weak)) bool vim_raw_available(void) {
    return true;
}

__attribute__((weak)) bool vim_raw_pressed(uint8_t row, uint8_t col) {
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) {
        return false;
    }
    return (raw_matrix[row] & ((matrix_row_t)1 << col)) != 0;
}

/* ------------------------------------------------------------------------- */
/* 常量                                                                       */
/* ------------------------------------------------------------------------- */

#define VIM_MODS_CTRL (MOD_LCTL | MOD_RCTL)
#define VIM_MODS_SHIFT (MOD_LSFT | MOD_RSFT)
#define VIM_MODS_ALT (MOD_LALT | MOD_RALT)
#define VIM_MODS_GUI (MOD_LGUI | MOD_RGUI)

/* 插入入口类型：决定退出插入时的光标补偿与计数插入重放方式。 */
enum {
    VIM_INS_I = 0,
    VIM_INS_A,
    VIM_INS_I_UPPER,
    VIM_INS_A_UPPER,
    VIM_INS_O,
    VIM_INS_O_UPPER,
    VIM_INS_S,  /* s：改字符（字符级，不补空行） */
    VIM_INS_C,  /* C：c$（字符级，不补空行） */
    VIM_INS_CC, /* cc / S / 行选 c：已自带 SEN,←，不再补 Left */
};

/* 消费栈类型。 */
enum {
    VIM_STK_PLAIN = 0,  /* 普通被吞键：release 只出栈 */
    VIM_STK_MOUSE_DIR,  /* 鼠标模式物理方向键：release 时 unregister MS_* */
    VIM_STK_WHEEL,      /* 鼠标滚轮：release 只出栈 */
};

/* ------------------------------------------------------------------------- */
/* 运行期状态（全部在 RAM，不进 EEPROM）                                       */
/* ------------------------------------------------------------------------- */

static bool vim_on = true; /* Vim 开关；默认开启（Insert） */

static uint8_t vim_count;      /* 单数字计数 1-9，0 = 无 */
static bool g_pending;         /* Normal/Visual 的 g 前缀 */
static bool op_g_pending;      /* 操作符层的 g 前缀（dgg） */

static bool fn_active;         /* Fn 临时切换中 */
static uint8_t fn_return_layer;/* Fn 松开后要恢复的层 */

static bool switch_internal;   /* 引擎内部切层：layer_state hook 不重复清理状态 */

static uint8_t mouse_return_layer; /* 鼠标模式进入前的模式层 */
static bool mouse_sel_saved;       /* 进入鼠标时保存了可视选区模型 */
static bool mouse_esc_swallow;     /* 鼠标 Esc 的 release 需吞掉 */

/* 可视选区模型（字符选偏移；行选方向）。 */
static bool sel_valid;
static int16_t sel_offset;
static bool sel_down;
static bool saved_sel_valid;
static int16_t saved_sel_offset;
static bool saved_sel_down;

/* Esc 判定（只看 Esc 自身 press→release）。 */
static bool esc_down;
static uint32_t esc_time;
static uint8_t esc_mode;
static bool esc_vim_on;

/* 3 秒宽限期：只由「Normal 空闲 Esc 回 Insert」开启。 */
static bool grace_valid;
static uint32_t grace_start;

/* 插入状态与计数插入录制。 */
static bool insert_active;
static uint8_t insert_kind;
static bool insert_empty;
static uint8_t insert_repeat;
static uint16_t rec_buf[VIM_RECORD_CAP];
static uint8_t rec_len;
static bool rec_overflow;

/* 物理修饰影子（顺序语义用；raw 可用时以 raw 为准）。 */
static uint8_t shadow_mods;
static uint8_t synth_mods; /* LM(层, 修饰) 的合成修饰 */

/* 消费栈：按物理位置配对，不是 LIFO。 */
typedef struct {
    uint8_t row;
    uint8_t col;
    uint8_t kind;
    uint8_t aux;
} vim_stack_entry_t;

static vim_stack_entry_t vim_stack[VIM_STACK_CAP];
static uint8_t vim_stack_len;

/* 单条命令动作预算。 */
static uint16_t action_count;

/* 发键时保存的用户物理修饰。 */
static uint8_t emit_saved_mods;

/* ------------------------------------------------------------------------- */
/* 工具                                                                       */
/* ------------------------------------------------------------------------- */

static uint16_t vim_key_at(uint8_t layer, uint8_t row, uint8_t col) {
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) {
        return KC_NO;
    }
#ifdef DYNAMIC_KEYMAP_ENABLE
    /* 0-7 层读 VIA 动态键图；8-15 由 QMK 核心补丁回落到静态 keymap。 */
    return keycode_at_keymap_location(layer, row, col);
#else
    return keymaps[layer][row][col];
#endif
}

/* 当前拨档对应的 BASE 层（Mac=0 / Win=2，按 default_layer 动态取，不写死）。 */
static uint8_t vim_base_layer(void) {
    uint8_t layer = get_highest_layer(default_layer_state);
    if (layer == VIM_LAYER_WIN_BASE || layer == VIM_LAYER_WIN_FN) {
        return VIM_LAYER_WIN_BASE;
    }
    return VIM_LAYER_BASE;
}

static uint8_t vim_fn_layer(void) {
    return vim_base_layer() == VIM_LAYER_WIN_BASE ? VIM_LAYER_WIN_FN : VIM_LAYER_FN;
}

/* 当前有效层，剥掉 FUNCTION(15) 叠加位（灯光与模式判定用）。 */
static uint8_t vim_active_layer(void) {
    layer_state_t state = layer_state | default_layer_state;
    state &= ~((layer_state_t)1 << VIM_LAYER_FUNCTION);
    return get_highest_layer(state);
}

static bool vim_function_held(void) {
    return ((layer_state | default_layer_state) & ((layer_state_t)1 << VIM_LAYER_FUNCTION)) != 0;
}

/* 当前模式（把操作符层归到 Normal 的父模式）。 */
typedef enum {
    VIM_MODE_INSERT = 0,
    VIM_MODE_NORMAL,
    VIM_MODE_D_OP,
    VIM_MODE_C_OP,
    VIM_MODE_Y_OP,
    VIM_MODE_VISUAL,
    VIM_MODE_VLINE,
    VIM_MODE_MOUSE,
} vim_mode_t;

static vim_mode_t vim_current_mode(void) {
    uint8_t layer = vim_active_layer();
    switch (layer) {
        case VIM_LAYER_NORMAL:
            return VIM_MODE_NORMAL;
        case VIM_LAYER_D_OP:
            return VIM_MODE_D_OP;
        case VIM_LAYER_C_OP:
            return VIM_MODE_C_OP;
        case VIM_LAYER_Y_OP:
            return VIM_MODE_Y_OP;
        case VIM_LAYER_VISUAL:
            return VIM_MODE_VISUAL;
        case VIM_LAYER_VLINE:
            return VIM_MODE_VLINE;
        case VIM_LAYER_MOUSE:
            return VIM_MODE_MOUSE;
        default:
            return VIM_MODE_INSERT;
    }
}

static bool vim_is_operator_mode(vim_mode_t mode) {
    return mode == VIM_MODE_D_OP || mode == VIM_MODE_C_OP || mode == VIM_MODE_Y_OP;
}

/* 切层（内部切换标志：不触发外部清理逻辑）。 */
static void vim_move_layer(uint8_t layer) {
    switch_internal = true;
    layer_move(layer);
    switch_internal = false;
}

/* 进入插入（模式命令执行完时调用）。 */
static void vim_enter_insert(uint8_t kind, uint8_t repeat) {
    insert_active = true;
    insert_kind = kind;
    insert_empty = true;
    insert_repeat = repeat;
    rec_len = 0;
    rec_overflow = false;
    vim_count = 0;
    g_pending = false;
    op_g_pending = false;
    grace_valid = false;
    sel_valid = true;
    sel_offset = 0;
    vim_move_layer(vim_base_layer());
}

/* 位置是否在 h/j/k/l 的矩阵行（(3,6)-(3,9)）。 */
static bool vim_is_hjkl_pos(uint8_t row, uint8_t col) {
    return row == 3 && col >= 6 && col <= 9;
}

/* 位置是否物理方向键：↑(4,14)、←(5,13)、↓(5,14)、→(5,15)。 */
static bool vim_is_arrow_pos(uint8_t row, uint8_t col) {
    return (row == 4 && col == 14) || (row == 5 && (col == 13 || col == 14 || col == 15));
}

/* 物理方向键位置 → 方向键码。 */
static uint16_t vim_arrow_key_at(uint8_t row, uint8_t col) {
    if (row == 4 && col == 14) return KC_UP;
    if (row == 5 && col == 13) return KC_LEFT;
    if (row == 5 && col == 14) return KC_DOWN;
    if (row == 5 && col == 15) return KC_RGHT;
    return KC_NO;
}

/* ------------------------------------------------------------------------- */
/* 物理修饰判定（影子 + 同 scan raw 补判）                                     */
/* ------------------------------------------------------------------------- */

static uint8_t vim_keycode_mod_bit(uint16_t keycode) {
    switch (keycode) {
        case KC_LSFT: return MOD_LSFT;
        case KC_RSFT: return MOD_RSFT;
        case KC_LCTL: return MOD_LCTL;
        case KC_RCTL: return MOD_RCTL;
        case KC_LALT: return MOD_LALT;
        case KC_RALT: return MOD_RALT;
        case KC_LGUI: return MOD_LGUI;
        case KC_RGUI: return MOD_RGUI;
        default: return 0;
    }
}

/* 影子在按键回调入口按「解析后的键码」更新（LM 的合成修饰单独记录）。 */
static void vim_shadow_update(uint16_t keycode, bool pressed) {
    if (IS_QK_LAYER_MOD(keycode)) {
        uint8_t mods = QK_LAYER_MOD_GET_MODS(keycode);
        if (pressed) {
            synth_mods |= mods;
        } else {
            synth_mods &= ~mods;
        }
        return;
    }
    uint8_t bit = vim_keycode_mod_bit(keycode);
    if (!bit) {
        return;
    }
    if (pressed) {
        shadow_mods |= bit;
    } else {
        shadow_mods &= ~bit;
    }
}

/* 扫一遍 raw matrix，按 BASE 层键码识别物理修饰（同 scan 的权威来源）。
 * 右 Alt 位 (5,9) 被全局拦截进层 15，永远不产生修饰，必须跳过。 */
static uint8_t vim_raw_mods(void) {
    uint8_t mods = 0;
    uint8_t base = vim_base_layer();
    if (!vim_raw_available()) {
        return shadow_mods;
    }
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            if (!vim_raw_pressed(row, col)) {
                continue;
            }
            if (row == 5 && col == 9) {
                continue;
            }
            mods |= vim_keycode_mod_bit(vim_key_at(base, row, col));
        }
    }
    return mods;
}

static uint8_t vim_mods(void) {
    return (uint8_t)(synth_mods | vim_raw_mods());
}

static bool vim_shift_held(uint8_t mods) {
    return (mods & VIM_MODS_SHIFT) != 0;
}

static bool vim_ctrl_held(uint8_t mods) {
    return (mods & VIM_MODS_CTRL) != 0;
}

static bool vim_alt_held(uint8_t mods) {
    return (mods & VIM_MODS_ALT) != 0;
}

static bool vim_gui_held(uint8_t mods) {
    return (mods & VIM_MODS_GUI) != 0;
}

/* 方向键保留的修饰：Ctrl/Alt/GUI（不含 Shift）。 */
static uint8_t vim_direction_mods(uint8_t mods) {
    return (uint8_t)(mods & (VIM_MODS_CTRL | VIM_MODS_ALT | VIM_MODS_GUI));
}

/* ------------------------------------------------------------------------- */
/* 发键接口（README §5.8.7）                                                   */
/* ------------------------------------------------------------------------- */

static bool vim_take_action(void) {
    if (action_count >= VIM_ACTION_CAP) {
        return false;
    }
    action_count++;
    return true;
}

static void vim_emit_begin(void) {
    emit_saved_mods = get_mods();
    clear_mods();
}

static void vim_emit_end(void) {
    /* 恢复用户物理修饰并发报告：否则发键流程自己按住的修饰会残留在宿主。 */
    set_mods(emit_saved_mods);
    send_keyboard_report();
}

/* 单键按下→抬起。修饰+键合成一份报告（先 set_mods，再 register_code）。 */
static void vim_emit_tap(uint16_t keycode) {
    if (keycode == KC_NO) {
        return;
    }
    if (!vim_take_action()) {
        return;
    }
    vim_emit_begin();
    if (keycode < 0x100) {
        register_code((uint8_t)keycode);
        unregister_code((uint8_t)keycode);
    } else if (keycode >= QK_KB_0 && keycode <= QK_KB_31) {
        /* 原厂自定义码不能经 register_code 发出（会被截断成 8 位）；
         * 这类键只在「重识别」路径里出现，记录为已知限制，直接放弃。 */
    } else {
        register_code16(keycode);
        unregister_code16(keycode);
    }
    vim_emit_end();
}

/* 和弦：mods 为 MOD_* 位，与键码合成一份报告。 */
static void vim_emit_chord(uint8_t mods, uint16_t keycode) {
    if (keycode == KC_NO) {
        return;
    }
    if (!vim_take_action()) {
        return;
    }
    vim_emit_begin();
    if (mods) {
        set_mods(mods);
    }
    if (keycode < 0x100) {
        register_code((uint8_t)keycode);
        unregister_code((uint8_t)keycode);
    } else {
        register_code16(keycode);
        unregister_code16(keycode);
    }
    set_mods(0);
    vim_emit_end();
}

static void vim_emit_ctrl(uint16_t keycode) {
    vim_emit_chord(MOD_LCTL, keycode);
}

/* 方向键：保留 Ctrl/Alt/GUI、只清 Shift。 */
static void vim_emit_direction(uint16_t keycode) {
    uint8_t keep = vim_direction_mods(vim_mods());
    vim_emit_chord(keep, keycode);
}

/* 重复 n 次（0 次按 1 次处理由调用方决定）。 */
static void vim_emit_repeat(uint16_t keycode, uint8_t n) {
    for (uint8_t i = 0; i < n; i++) {
        vim_emit_tap(keycode);
    }
}

static void vim_emit_repeat_chord(uint8_t mods, uint16_t keycode, uint8_t n) {
    for (uint8_t i = 0; i < n; i++) {
        vim_emit_chord(mods, keycode);
    }
}

static void vim_emit_repeat_direction(uint16_t keycode, uint8_t n) {
    for (uint8_t i = 0; i < n; i++) {
        vim_emit_direction(keycode);
    }
}

/* 把 BASE 层的真实键码按给定修饰透传（重识别 / Ctrl+字母 / Alt+字母等）。 */
static void vim_emit_base_key(uint8_t row, uint8_t col, uint8_t mods) {
    uint16_t base = vim_key_at(vim_base_layer(), row, col);
    if (base == KC_NO || base == KC_TRNS || base == KC_TRANSPARENT) {
        return;
    }
    vim_emit_chord(mods, base);
}

/* ------------------------------------------------------------------------- */
/* 消费栈                                                                     */
/* ------------------------------------------------------------------------- */

static void vim_stack_clear(void) {
    vim_stack_len = 0;
}

static void vim_stack_push(uint8_t row, uint8_t col, uint8_t kind, uint8_t aux) {
    if (vim_stack_len >= VIM_STACK_CAP) {
        /* 主配对表满：不挤掉有效项（宁可多放行一个 release）。 */
        return;
    }
    vim_stack[vim_stack_len].row  = row;
    vim_stack[vim_stack_len].col  = col;
    vim_stack[vim_stack_len].kind = kind;
    vim_stack[vim_stack_len].aux  = aux;
    vim_stack_len++;
}

/* 按物理位置查找（与按下/松开顺序无关）。返回 -1 表示未找到。 */
static int8_t vim_stack_find(uint8_t row, uint8_t col) {
    for (uint8_t i = 0; i < vim_stack_len; i++) {
        if (vim_stack[i].row == row && vim_stack[i].col == col) {
            return (int8_t)i;
        }
    }
    return -1;
}

/* 出栈并返回条目（复制到 out）。 */
static bool vim_stack_pop(uint8_t index, vim_stack_entry_t *out) {
    if (index < 0 || index >= vim_stack_len) {
        return false;
    }
    *out = vim_stack[index];
    for (uint8_t i = (uint8_t)index; i + 1 < vim_stack_len; i++) {
        vim_stack[i] = vim_stack[i + 1];
    }
    vim_stack_len--;
    return true;
}

/* ------------------------------------------------------------------------- */
/* 前向声明                                                                   */
/* ------------------------------------------------------------------------- */

static bool vim_dispatch_press(uint8_t layer, uint16_t keycode, uint8_t row, uint8_t col, uint8_t depth);
static void vim_cancel_operator(void);
static void vim_finish_insert(void);
static void vim_mouse_exit(bool by_esc);
static void vim_toggle_vim(void);
static void vim_enter_fn(void);
static void vim_leave_fn(void);
static void vim_enter_mouse(void);

/* ------------------------------------------------------------------------- */
/* 计数 / g 前缀                                                              */
/* ------------------------------------------------------------------------- */

static void vim_clear_pending(void) {
    vim_count    = 0;
    g_pending    = false;
    op_g_pending = false;
}

/* 数字键（Normal/Visual/VLINE 的 1-9）：数值 = 物理列号。 */
static uint8_t vim_digit_value(uint8_t col) {
    if (col >= 1 && col <= 9) {
        return col;
    }
    return 0;
}

/* ------------------------------------------------------------------------- */
/* 插入录制与退出补偿                                                          */
/* ------------------------------------------------------------------------- */

static bool vim_insert_recordable(uint16_t keycode) {
    if (keycode >= 0x7C00) {
        return false;
    }
    if (keycode == KC_ESC) {
        return false; /* Esc 由 Esc 判定单独处理，不参与录制 */
    }
    if (keycode >= KC_LCTL && keycode <= KC_RGUI) {
        return false; /* 修饰键 */
    }
    if (IS_MOUSEKEY(keycode)) {
        return false;
    }
    if (keycode < 0x04) {
        return false; /* 非 HID 键 */
    }
    return true;
}

static void vim_insert_record(uint16_t keycode) {
    if (!insert_active) {
        return;
    }
    if (!vim_insert_recordable(keycode)) {
        return;
    }
    insert_empty = false;
    if (rec_len < VIM_RECORD_CAP) {
        rec_buf[rec_len++] = keycode;
    } else {
        rec_overflow = true; /* 第 65 个字符键：只插一遍，不再重放 */
    }
}

/* 退出插入：计数插入重放 + 光标补偿（README §2.7.2 / §2.7.3）。 */
static void vim_finish_insert(void) {
    if (!insert_active) {
        return;
    }

    if (insert_repeat > 1 && rec_len > 0 && !rec_overflow) {
        for (uint8_t copy = 1; copy < insert_repeat; copy++) {
            /* o/O 每遍都要重发入口 */
            if (insert_kind == VIM_INS_O) {
                vim_emit_tap(KC_END);
                vim_emit_chord(MOD_LSFT, KC_ENTER);
            } else if (insert_kind == VIM_INS_O_UPPER) {
                vim_emit_tap(KC_HOME);
                vim_emit_chord(MOD_LSFT, KC_ENTER);
                vim_emit_tap(KC_UP);
            }
            for (uint8_t i = 0; i < rec_len; i++) {
                vim_emit_tap(rec_buf[i]);
            }
        }
    }

    /* 光标补偿：非空插入补 1 个 Left；a/A 空插入也补；i/o/O/cc/S 空插入不补。
     * cc/S 的空行已自带 Shift+Enter,←（由入口序列保证）。 */
    if (!insert_empty) {
        vim_emit_tap(KC_LEFT);
    } else if (insert_kind == VIM_INS_A || insert_kind == VIM_INS_A_UPPER) {
        vim_emit_tap(KC_LEFT);
    }

    insert_active = false;
    insert_repeat = 0;
    rec_len       = 0;
    rec_overflow  = false;
    insert_empty  = true;
}

/* ------------------------------------------------------------------------- */
/* 行选择 / 操作符目标序列                                                     */
/* ------------------------------------------------------------------------- */

/* 整行选择：Home,Home,Shift+Down×(n-1),Shift+End,Shift+→（README §2.8.4）。 */
static void vim_select_lines(uint8_t n, bool home_twice) {
    if (n == 0) {
        n = 1;
    }
    if (home_twice) {
        vim_emit_tap(KC_HOME);
    }
    vim_emit_tap(KC_HOME);
    for (uint8_t i = 1; i < n; i++) {
        vim_emit_chord(MOD_LSFT, KC_DOWN);
    }
    vim_emit_chord(MOD_LSFT, KC_END);
    vim_emit_chord(MOD_LSFT, KC_RGHT);
}

/* dj：向下 n 行再含本行 = n+1 行（README §2.5.2）。 */
static void vim_select_down(uint8_t n) {
    vim_emit_tap(KC_HOME);
    vim_emit_tap(KC_HOME);
    for (uint8_t i = 0; i < n; i++) {
        vim_emit_chord(MOD_LSFT, KC_DOWN);
    }
    vim_emit_chord(MOD_LSFT, KC_END);
    vim_emit_chord(MOD_LSFT, KC_RGHT);
}

/* dk：先上 n 行，再从行首向下选 n+1 行（README §2.8.4 特殊约束）。 */
static void vim_select_up(uint8_t n) {
    vim_emit_tap(KC_HOME);
    vim_emit_tap(KC_HOME);
    for (uint8_t i = 0; i < n; i++) {
        vim_emit_tap(KC_UP);
    }
    vim_emit_tap(KC_HOME);
    for (uint8_t i = 0; i < n + 1u; i++) {
        vim_emit_chord(MOD_LSFT, KC_DOWN);
    }
}

/* d$/c$/y$ 的选择段：count>1 时扩展到第 N 行行尾（不先 Home）。 */
static void vim_select_dollar(uint8_t n) {
    vim_emit_chord(MOD_LSFT, KC_END);
    for (uint8_t i = 1; i < n; i++) {
        vim_emit_chord(MOD_LSFT, KC_DOWN);
        vim_emit_chord(MOD_LSFT, KC_END);
    }
}

/* 行级删除 / 复制后补 Esc（取消宿主残留选区）。 */
static void vim_emit_escape(void) {
    vim_emit_tap(KC_ESC);
}

/* 执行操作符动作。linewise 只影响寄存器类型，不影响发键。 */
static void vim_operator_action(uint8_t op_layer, bool linewise) {
    uint8_t base = vim_base_layer();
    (void)linewise;
    if (op_layer == VIM_LAYER_D_OP) {
        vim_emit_ctrl(KC_X);
        vim_move_layer(VIM_LAYER_NORMAL);
    } else if (op_layer == VIM_LAYER_Y_OP) {
        vim_emit_ctrl(KC_C);
        vim_emit_escape();
        vim_move_layer(VIM_LAYER_NORMAL);
    } else { /* C_OP */
        vim_emit_ctrl(KC_X);
        vim_move_layer(base);
        vim_enter_insert(VIM_INS_C, 0);
    }
}

/* 操作符自叠（dd / cc / yy）。cc 留一个空行并进 Insert。 */
static void vim_operator_self(uint8_t op_layer) {
    uint8_t n = vim_count ? vim_count : 1;

    if (op_layer == VIM_LAYER_Y_OP) {
        /* yy：整行复制，不删除；复制后补 Esc 取消宿主残留选区 */
        vim_set_register(true);
        vim_emit_tap(KC_HOME);
        vim_emit_tap(KC_HOME);
        for (uint8_t i = 1; i < n; i++) {
            vim_emit_chord(MOD_LSFT, KC_DOWN);
        }
        vim_emit_chord(MOD_LSFT, KC_END);
        vim_emit_chord(MOD_LSFT, KC_RGHT);
        vim_emit_ctrl(KC_C);
        vim_emit_escape();
        vim_count = 0;
        vim_move_layer(VIM_LAYER_NORMAL);
        return;
    }

    /* dd / cc：整行选择 → 一次删除 */
    vim_set_register(true);
    vim_select_lines(n, true);
    vim_emit_ctrl(KC_X);
    vim_count = 0;

    if (op_layer == VIM_LAYER_D_OP) {
        vim_move_layer(VIM_LAYER_NORMAL);
    } else {
        /* cc：删完留一个空行（Shift+Enter,←），再进 Insert */
        vim_emit_chord(MOD_LSFT, KC_ENTER);
        vim_emit_tap(KC_LEFT);
        vim_move_layer(vim_base_layer());
        vim_enter_insert(VIM_INS_CC, 0);
    }
}

/* ------------------------------------------------------------------------- */
/* 寄存器类型（README §2.7.4）                                                 */
/* ------------------------------------------------------------------------- */

static bool reg_linewise; /* 最近一次复制/删除是否整行 */
static bool reg_known;    /* 尚未复制/删除时按字符级处理 */

static void vim_set_register(bool linewise) {
    reg_linewise = linewise;
    reg_known    = true;
}

/* p / P：按寄存器类型定位（README §2.7.4）。 */
static void vim_paste(bool before) {
    if (!reg_known) {
        reg_linewise = false; /* 用户从别处复制的内容无法判断，默认字符级 */
    }
    if (reg_linewise) {
        if (before) {
            vim_emit_tap(KC_HOME);
            vim_emit_ctrl(KC_V);
        } else {
            vim_emit_tap(KC_END);
            vim_emit_tap(KC_RGHT);
            vim_emit_chord(MOD_LSFT, KC_ENTER);
            vim_emit_ctrl(KC_V);
        }
    } else {
        if (before) {
            vim_emit_ctrl(KC_V);
        } else {
            vim_emit_tap(KC_RGHT);
            vim_emit_ctrl(KC_V);
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Normal 层                                                                  */
/* ------------------------------------------------------------------------- */

/* 大写命令（Shift + 字母/符号），按物理 BASE 键码分派（README §2.2.2）。 */
static bool vim_normal_shift(uint16_t keycode, uint8_t row, uint8_t col, uint8_t mods) {
    uint16_t base = vim_key_at(vim_base_layer(), row, col);
    (void)keycode;
    switch (base) {
        case KC_D:
            vim_set_register(false);
            vim_select_dollar(vim_count ? vim_count : 1);
            vim_emit_ctrl(KC_X);
            vim_count = 0;
            return false;
        case KC_C:
            vim_set_register(false);
            vim_select_dollar(vim_count ? vim_count : 1);
            vim_emit_ctrl(KC_X);
            vim_count = 0;
            vim_move_layer(vim_base_layer());
            vim_enter_insert(VIM_INS_C, 0);
            return false;
        case KC_Y: {
            uint8_t n = vim_count ? vim_count : 1;
            vim_set_register(true);
            vim_emit_tap(KC_HOME);
            vim_emit_tap(KC_HOME);
            for (uint8_t i = 1; i < n; i++) {
                vim_emit_chord(MOD_LSFT, KC_DOWN);
            }
            vim_emit_chord(MOD_LSFT, KC_END);
            vim_emit_chord(MOD_LSFT, KC_RGHT);
            vim_emit_ctrl(KC_C);
            vim_emit_escape();
            vim_count = 0;
            return false;
        }
        case KC_W:
        case KC_E:
            vim_emit_repeat_chord(MOD_LCTL, KC_RGHT, vim_count ? vim_count : 1);
            vim_count = 0;
            return false;
        case KC_B:
            vim_emit_repeat_chord(MOD_LCTL, KC_LEFT, vim_count ? vim_count : 1);
            vim_count = 0;
            return false;
        case KC_J:
            vim_emit_tap(KC_END);
            vim_emit_tap(KC_SPACE);
            vim_emit_tap(KC_DELETE);
            vim_emit_tap(KC_LEFT);
            vim_count = 0;
            return false;
        case KC_S: {
            uint8_t n = vim_count ? vim_count : 1;
            vim_set_register(true);
            vim_select_lines(n, true);
            vim_emit_ctrl(KC_X);
            vim_emit_chord(MOD_LSFT, KC_ENTER);
            vim_emit_tap(KC_LEFT);
            vim_count = 0;
            vim_move_layer(vim_base_layer());
            vim_enter_insert(VIM_INS_CC, 0);
            return false;
        }
        case KC_V:
            /* V：行选整行（Home,Home,Shift+End） */
            vim_emit_tap(KC_HOME);
            vim_emit_tap(KC_HOME);
            vim_emit_chord(MOD_LSFT, KC_END);
            vim_count = 0;
            g_pending = false;
            sel_valid = false;
            sel_down  = true;
            vim_move_layer(VIM_LAYER_VLINE);
            return false;
        case KC_G:
            vim_emit_chord(MOD_LCTL, KC_END);
            vim_count = 0;
            return false;
        case KC_P:
            vim_paste(true);
            vim_count = 0;
            return false;
        case KC_I:
            vim_emit_tap(KC_HOME);
            vim_count = 0;
            vim_move_layer(vim_base_layer());
            vim_enter_insert(VIM_INS_I_UPPER, 0);
            return false;
        case KC_A:
            vim_emit_tap(KC_END);
            vim_count = 0;
            vim_move_layer(vim_base_layer());
            vim_enter_insert(VIM_INS_A_UPPER, 0);
            return false;
        case KC_O:
            vim_emit_tap(KC_HOME);
            vim_emit_chord(MOD_LSFT, KC_ENTER);
            vim_emit_tap(KC_UP);
            vim_count = 0;
            vim_move_layer(vim_base_layer());
            vim_enter_insert(VIM_INS_O_UPPER, 0);
            return false;
        case KC_X:
            vim_emit_repeat(KC_BACKSPACE, vim_count ? vim_count : 1);
            vim_count = 0;
            return false;
        case KC_4:
            vim_emit_tap(KC_END);
            vim_count = 0;
            return false;
        case KC_6:
            vim_emit_tap(KC_HOME);
            vim_count = 0;
            return false;
        case KC_EQUAL:
            vim_emit_tap(KC_DOWN);
            vim_emit_tap(KC_HOME);
            vim_count = 0;
            return false;
        case KC_DOT:
            vim_emit_tap(KC_TAB); /* >>：固定 1 次，忽略 count */
            vim_count = 0;
            return false;
        case KC_COMM:
            vim_emit_chord(MOD_LSFT, KC_TAB); /* << */
            vim_count = 0;
            return false;
        default:
            break;
    }

    /* 方向键位置（h/j/k/l 或物理方向键）与 Shift 组合：清 Shift 后发方向键。 */
    if (keycode == KC_LEFT || keycode == KC_RIGHT || keycode == KC_UP || keycode == KC_DOWN) {
        vim_emit_repeat_direction(keycode, vim_count ? vim_count : 1);
        vim_count = 0;
        return false;
    }

    /* 未列入白名单的字母/符号：吞掉（防止漏出 !@# 等字符）。 */
    if (base >= KC_A && base <= KC_Z) {
        vim_count = 0;
        return false;
    }
    if ((base >= KC_1 && base <= KC_9) || base == KC_0 || base == KC_MINS ||
        base == KC_SCLN || base == KC_QUOT || base == KC_LBRC || base == KC_RBRC ||
        base == KC_BSLS || base == KC_GRV || base == KC_SLSH) {
        vim_count = 0;
        return false;
    }
    (void)mods;
    return true; /* Enter/Tab/F 区/编辑键等：原生透传 */
}

/* Normal 层的 Ctrl / Alt / GUI 组合（README §2.2.3 / §2.2.4）。 */
static bool vim_normal_modded(uint16_t keycode, uint8_t row, uint8_t col, uint8_t mods, bool ctrl) {
    uint16_t base = vim_key_at(vim_base_layer(), row, col);

    if (ctrl && base == KC_F) {
        /* Ctrl+f：先清掉按着的 Ctrl，再发 PageDown（否则会变成 Ctrl+PageDown） */
        vim_emit_tap(KC_PAGEDOWN);
        vim_count = 0;
        return false;
    }
    if (ctrl && base == KC_B) {
        vim_emit_tap(KC_PAGEUP);
        vim_count = 0;
        return false;
    }
    if (ctrl && (keycode == VIM_COUNT || keycode == VIM_0)) {
        /* Ctrl+数字：直接发宿主和弦，不记计数 */
        uint16_t digit = vim_key_at(vim_base_layer(), row, col);
        if (digit >= KC_1 && digit <= KC_0) {
            vim_emit_chord(VIM_MODS_CTRL, digit);
            vim_count = 0;
            return false;
        }
    }
    if (base != KC_NO && base != KC_TRNS && base != KC_TRANSPARENT) {
        /* 其它字母/符号按 BASE 值透传（保留物理修饰） */
        vim_emit_chord(mods, base);
    }
    vim_count = 0;
    return false;
}

/* 插入入口（i/a/I/A/o/O）。count>1 时进入计数插入。 */
static void vim_normal_insert_entry(uint8_t kind) {
    uint8_t repeat = vim_count;
    switch (kind) {
        case VIM_INS_I:
            break;
        case VIM_INS_A:
            vim_emit_tap(KC_RGHT);
            break;
        case VIM_INS_I_UPPER:
            vim_emit_tap(KC_HOME);
            break;
        case VIM_INS_A_UPPER:
            vim_emit_tap(KC_END);
            break;
        case VIM_INS_O:
            vim_emit_tap(KC_END);
            vim_emit_chord(MOD_LSFT, KC_ENTER);
            break;
        case VIM_INS_O_UPPER:
            vim_emit_tap(KC_HOME);
            vim_emit_chord(MOD_LSFT, KC_ENTER);
            vim_emit_tap(KC_UP);
            break;
        default:
            break;
    }
    vim_move_layer(vim_base_layer());
    vim_enter_insert(kind, repeat);
}

/* Normal 层按下处理。返回 true = 未消费（交给 QMK 原生处理）。 */
static bool vim_normal_press(uint16_t keycode, uint8_t row, uint8_t col) {
    uint8_t mods = vim_mods();
    bool shift   = vim_shift_held(mods);
    bool ctrl    = vim_ctrl_held(mods);
    bool alt     = vim_alt_held(mods);
    bool gui     = vim_gui_held(mods);
    uint16_t base = vim_key_at(vim_base_layer(), row, col);

    /* Fn 位：临时切原厂 Fn 层。 */
    if (keycode == VIM_FN) {
        vim_enter_fn();
        return false;
    }

    /* g 前缀：第二个 g 之前不能丢键；非 g 键清前缀后按新命令重识别。 */
    if (g_pending) {
        g_pending = false;
        if (base == KC_G && !shift && !ctrl && !alt && !gui) {
            vim_emit_chord(MOD_LCTL, KC_HOME); /* gg：文档首 */
            vim_count = 0;
            return false;
        }
    }

    /* 方向键（h/j/k/l 与物理方向键）：保留 Ctrl/Alt/GUI、只清 Shift。 */
    if (keycode == KC_LEFT || keycode == KC_RIGHT || keycode == KC_UP || keycode == KC_DOWN) {
        bool hjkl = vim_is_hjkl_pos(row, col);
        if (hjkl && (ctrl || alt || gui)) {
            /* 有方向键的键盘：Ctrl/Alt/GUI+h/j/k/l 透传 BASE 字母（README §2.2.3） */
            vim_emit_chord(mods & (VIM_MODS_CTRL | VIM_MODS_ALT | VIM_MODS_GUI), vim_key_at(vim_base_layer(), row, col));
            vim_count = 0;
            return false;
        }
        if (hjkl && shift) {
            /* Shift+h/j/k/l 未定义：吞掉（防漏出 H/J/K/L） */
            vim_count = 0;
            return false;
        }
        if (shift) {
            vim_emit_repeat_direction(keycode, vim_count ? vim_count : 1);
            vim_count = 0;
            return false;
        }
        if (vim_count > 0) {
            vim_emit_repeat_direction(keycode, vim_count);
            vim_count = 0;
            return false;
        }
        return true; /* 原生方向键（含宿主连发） */
    }

    /* Ctrl / Alt / GUI 组合优先：按 BASE 值透传或特例处理。 */
    if (ctrl || alt || gui) {
        return vim_normal_modded(keycode, row, col, mods, ctrl);
    }

    /* Shift 组合。 */
    if (shift) {
        return vim_normal_shift(keycode, row, col, mods);
    }

    /* ---- 无修饰：Vim 单键命令 ---- */
    /* 数字计数：1-9 记 count；0 是行首命令。 */
    if (keycode == VIM_COUNT) {
        uint8_t value = vim_digit_value(col);
        if (value) {
            vim_count = value;
        }
        return false;
    }
    if (keycode == VIM_0) {
        vim_emit_tap(KC_HOME);
        vim_emit_tap(KC_HOME);
        vim_count = 0;
        return false;
    }

    switch (keycode) {
        case VIM_MINS:
            vim_emit_tap(KC_UP);
            vim_emit_tap(KC_HOME);
            vim_count = 0;
            return false;
        case VIM_EQL:
            vim_count = 0;
            return false;
        case VIM_BKSP:
            vim_emit_tap(KC_LEFT);
            vim_count = 0;
            return false;
        case VIM_SPACE:
            vim_emit_tap(KC_RGHT);
            vim_count = 0;
            return false;
        case VIM_SLSH:
            vim_emit_chord(MOD_LCTL, KC_F); /* 宿主查找，不是 Vim 搜索 */
            vim_count = 0;
            return false;
        case VIM_W:
        case VIM_E:
            vim_emit_repeat_chord(MOD_LCTL, KC_RGHT, vim_count ? vim_count : 1);
            vim_count = 0;
            return false;
        case VIM_B:
            vim_emit_repeat_chord(MOD_LCTL, KC_LEFT, vim_count ? vim_count : 1);
            vim_count = 0;
            return false;
        case VIM_I:
            vim_normal_insert_entry(VIM_INS_I);
            return false;
        case VIM_A:
            vim_normal_insert_entry(VIM_INS_A);
            return false;
        case VIM_O:
            vim_normal_insert_entry(VIM_INS_O);
            return false;
        case VIM_U:
            vim_emit_repeat_chord(MOD_LCTL, KC_Z, vim_count ? vim_count : 1);
            vim_count = 0;
            return false;
        case VIM_X:
            vim_emit_repeat(KC_DELETE, vim_count ? vim_count : 1);
            vim_count = 0;
            return false;
        case VIM_S: {
            uint8_t n = vim_count ? vim_count : 1;
            vim_set_register(false);
            vim_emit_repeat_chord(MOD_LSFT, KC_RGHT, n);
            vim_emit_ctrl(KC_X);
            vim_count = 0;
            vim_move_layer(vim_base_layer());
            vim_enter_insert(VIM_INS_S, 0);
            return false;
        }
        case VIM_D:
            op_g_pending = false;
            g_pending    = false;
            vim_move_layer(VIM_LAYER_D_OP);
            return false;
        case VIM_C:
            op_g_pending = false;
            g_pending    = false;
            vim_move_layer(VIM_LAYER_C_OP);
            return false;
        case VIM_Y:
            op_g_pending = false;
            g_pending    = false;
            vim_move_layer(VIM_LAYER_Y_OP);
            return false;
        case VIM_G:
            g_pending = true;
            return false;
        case VIM_COMM:
        case VIM_DOT:
            vim_count = 0;
            return false;
        case VIM_V:
            /* v：先 Shift+→ 预选 1 字符，再切 VISUAL（README §2.3.1） */
            vim_emit_chord(MOD_LSFT, KC_RGHT);
            vim_count = 0;
            g_pending = false;
            sel_valid = true;
            sel_offset = 0;
            sel_down   = false;
            vim_move_layer(VIM_LAYER_VISUAL);
            return false;
        default:
            break;
    }

    /* 其余字母/符号（层里写的是 BASE 键码，便于 Ctrl/Alt 透传）：裸键吞掉。 */
    if (base >= KC_A && base <= KC_Z) {
        return false;
    }
    if ((base >= KC_1 && base <= KC_9) || base == KC_0 || base == KC_MINS ||
        base == KC_EQUAL || base == KC_SCLN || base == KC_QUOT || base == KC_LBRC ||
        base == KC_RBRC || base == KC_BSLS || base == KC_GRV || base == KC_SLSH || base == KC_MINS) {
        return false;
    }

    /* Enter / Tab / F 区 / 编辑键 / 鼠标键等：原生透传。 */
    return true;
}

/* ------------------------------------------------------------------------- */
/* 操作符层（d / c / y）                                                       */
/* ------------------------------------------------------------------------- */

/* 取消操作符回 NORMAL（未完成命令丢弃）。 */
static void vim_cancel_operator(void) {
    op_g_pending = false;
    vim_move_layer(VIM_LAYER_NORMAL);
}

/* 操作符目标：先选到目标，再执行动作。 */
static void vim_op_target(uint8_t op_layer, uint8_t target, uint8_t n) {
    if (n == 0) {
        n = 1;
    }
    switch (target) {
        case 'w': /* 删/改/复制到下一词首 */
            vim_set_register(false);
            vim_emit_repeat_chord(MOD_LCTL | MOD_LSFT, KC_RGHT, n);
            break;
        case 'b':
            vim_set_register(false);
            vim_emit_repeat_chord(MOD_LCTL | MOD_LSFT, KC_LEFT, n);
            break;
        case 'e':
            vim_set_register(false);
            vim_emit_repeat_chord(MOD_LCTL | MOD_LSFT, KC_RGHT, n);
            break;
        case 'j':
            vim_set_register(true);
            vim_select_down(n);
            break;
        case 'k':
            vim_set_register(true);
            vim_select_up(n);
            break;
        case 'l':
            vim_set_register(false);
            vim_emit_chord(MOD_LSFT, KC_RGHT);
            break;
        case '0':
            vim_set_register(false);
            vim_emit_chord(MOD_LSFT, KC_HOME);
            break;
        case '$':
            vim_set_register(false);
            vim_select_dollar(n);
            break;
        case 'G':
            vim_set_register(true);
            vim_emit_chord(MOD_LCTL | MOD_LSFT, KC_END);
            break;
        case 'g':
            vim_set_register(true);
            vim_emit_chord(MOD_LCTL | MOD_LSFT, KC_HOME);
            break;
        default:
            break;
    }

    vim_count = 0;
    vim_operator_action(op_layer, reg_linewise);
}

/* 操作符层按下处理：返回 true = 未消费（原生透传，仅修饰键）。 */
static bool vim_operator_press(uint8_t op_layer, uint16_t keycode, uint8_t row, uint8_t col, uint8_t depth) {
    uint8_t mods  = vim_mods();
    bool shift    = vim_shift_held(mods);
    bool special  = vim_ctrl_held(mods) || vim_alt_held(mods) || vim_gui_held(mods);
    uint8_t n     = vim_count ? vim_count : 1;

    /* 修饰键按非目标处理：取消命令并交给 QMK 原生发修饰（H-11-29）。 */
    if (vim_keycode_mod_bit(keycode) != 0 || (row == 3 && col == 0)) {
        vim_cancel_operator();
        vim_count = 0;
        return true;
    }

    /* g 前缀（dgg / cgg / ygg，或 g 后非 g 丢弃命令）。 */
    if (op_g_pending) {
        op_g_pending = false;
        if (keycode == VIM_G && !shift) {
            vim_op_target(op_layer, 'g', n);
            return false;
        }
        vim_cancel_operator();
        vim_count = 0;
        vim_reprocess_in_layer(VIM_LAYER_NORMAL, row, col, (uint8_t)(depth + 1));
        return false;
    }
    if (keycode == VIM_G && !special) {
        if (shift) {
            vim_op_target(op_layer, 'G', n);
        } else {
            op_g_pending = true;
        }
        return false;
    }

    if (!special && !shift) {
        /* 自叠：dd / cc / yy */
        if ((op_layer == VIM_LAYER_D_OP && keycode == VIM_D) ||
            (op_layer == VIM_LAYER_C_OP && keycode == VIM_C) ||
            (op_layer == VIM_LAYER_Y_OP && keycode == VIM_Y)) {
            vim_operator_self(op_layer);
            return false;
        }
        switch (keycode) {
            case VIM_W: vim_op_target(op_layer, 'w', n); return false;
            case VIM_B: vim_op_target(op_layer, 'b', n); return false;
            case VIM_E: vim_op_target(op_layer, 'e', n); return false;
            case VIM_J: vim_op_target(op_layer, 'j', n); return false;
            case VIM_K: vim_op_target(op_layer, 'k', n); return false;
            case VIM_L: vim_op_target(op_layer, 'l', n); return false;
            case VIM_0: vim_op_target(op_layer, '0', n); return false;
            case KC_LEFT:
            case KC_RGHT:
                vim_op_target(op_layer, 'l', n);
                return false;
            case KC_DOWN:
                vim_op_target(op_layer, 'j', n);
                return false;
            case KC_UP:
                vim_op_target(op_layer, 'k', n);
                return false;
            default:
                break;
        }
    }

    /* 物理 4 位 + Shift = $；无 Shift 时按数字处理（取消命令 + 新 count）。 */
    if (keycode == KC_4) {
        if (shift) {
            vim_op_target(op_layer, '$', n);
            return false;
        }
        vim_cancel_operator();
        vim_count = 4;
        return false;
    }

    /* 数字 1-9：非目标 → 取消命令，数字成为 Normal 的新 count（README §2.5.3）。 */
    if (row == 1 && col >= 1 && col <= 9) {
        vim_cancel_operator();
        vim_count = col;
        return false;
    }
    if (keycode == VIM_0 && row == 1 && col == 10) {
        /* 0 在目标表里是「删到行首」，已被上面的 target 分支处理；这里兜底取消。 */
        vim_cancel_operator();
        vim_count = 0;
        return false;
    }

    /* 非目标键：切回 NORMAL，按原模式重新识别（README §1.4.2）。 */
    vim_cancel_operator();
    vim_count = 0;
    vim_reprocess_in_layer(VIM_LAYER_NORMAL, row, col, (uint8_t)(depth + 1));
    return false;
}

/* ------------------------------------------------------------------------- */
/* Visual / VLINE                                                             */
/* ------------------------------------------------------------------------- */

/* Visual 的移动（字符选：Shift+方向 / Ctrl+Shift+方向）。 */
static void vim_visual_move(uint16_t keycode, uint8_t n) {
    switch (keycode) {
        case VIM_H:
            vim_emit_repeat_chord(MOD_LSFT, KC_LEFT, n);
            sel_offset = (int16_t)(sel_offset - n);
            if (sel_offset < 0) {
                sel_valid = false;
            }
            break;
        case VIM_L:
            vim_emit_repeat_chord(MOD_LSFT, KC_RGHT, n);
            if (sel_valid) {
                sel_offset = (int16_t)(sel_offset + n);
            }
            break;
        case VIM_J:
            vim_emit_repeat_chord(MOD_LSFT, KC_DOWN, n);
            sel_valid = false;
            break;
        case VIM_K:
            vim_emit_repeat_chord(MOD_LSFT, KC_UP, n);
            sel_valid = false;
            break;
        case VIM_W:
        case VIM_E:
            vim_emit_repeat_chord(MOD_LCTL | MOD_LSFT, KC_RGHT, n);
            sel_valid = false;
            break;
        case VIM_B:
            vim_emit_repeat_chord(MOD_LCTL | MOD_LSFT, KC_LEFT, n);
            sel_valid = false;
            break;
        default:
            break;
    }
}

/* Visual / VLINE 共用动作（d/x/y/c/s/p 与 Esc 由调用方处理）。 */
static void vim_visual_action(uint8_t layer, uint8_t action) {
    bool line_mode = (layer == VIM_LAYER_VLINE);
    if (line_mode && sel_down) {
        /* DOWN 态先补 Shift+→ 把行尾换行纳入（README §2.4.3） */
        vim_emit_chord(MOD_LSFT, KC_RGHT);
    }

    switch (action) {
        case 'd':
        case 'x':
            vim_set_register(line_mode);
            vim_emit_ctrl(KC_X);
            vim_move_layer(VIM_LAYER_NORMAL);
            sel_valid = true;
            sel_offset = 0;
            break;
        case 'y':
            vim_set_register(line_mode);
            vim_emit_ctrl(KC_C);
            vim_emit_escape();
            if (!line_mode && sel_valid && sel_offset > 0) {
                /* 字符选：活动端在右端且偏移可信时补 Left×(hi-lo) 回选区起点 */
                vim_emit_repeat(KC_LEFT, (uint8_t)sel_offset);
            }
            vim_move_layer(VIM_LAYER_NORMAL);
            sel_valid = true;
            sel_offset = 0;
            break;
        case 'c':
        case 's':
            vim_set_register(line_mode);
            vim_emit_ctrl(KC_X);
            if (line_mode) {
                /* 行选改：删整行后留一个空行，再进 Insert */
                vim_emit_chord(MOD_LSFT, KC_ENTER);
                vim_emit_tap(KC_LEFT);
                vim_move_layer(vim_base_layer());
                vim_enter_insert(VIM_INS_CC, 0);
            } else {
                vim_move_layer(vim_base_layer());
                vim_enter_insert(VIM_INS_S, 0);
            }
            sel_valid = true;
            sel_offset = 0;
            break;
        case 'p':
            vim_emit_ctrl(KC_V);
            vim_emit_escape();
            vim_move_layer(VIM_LAYER_NORMAL);
            sel_valid = true;
            sel_offset = 0;
            break;
        default:
            break;
    }
}

/* Visual（字符选）按下处理。 */
static bool vim_visual_press(uint16_t keycode, uint8_t row, uint8_t col) {
    uint8_t mods = vim_mods();
    bool shift   = vim_shift_held(mods);

    /* Fn 位：临时切原厂 Fn 层。 */
    if (keycode == VIM_FN) {
        vim_enter_fn();
        return false;
    }

    /* g 前缀（gg → 文档首扩选；g 后非 g 清前缀重识别）。 */
    if (g_pending) {
        g_pending = false;
        if (keycode == VIM_G && !shift) {
            vim_emit_chord(MOD_LCTL | MOD_LSFT, KC_HOME);
            sel_valid = false;
            vim_count = 0;
            return false;
        }
    }

    if (keycode == VIM_COUNT) {
        uint8_t value = vim_digit_value(col);
        if (value) {
            vim_count = value;
        }
        return false;
    }
    if (keycode == VIM_G) {
        if (shift) {
            vim_emit_chord(MOD_LCTL | MOD_LSFT, KC_END); /* G：文档末 */
            sel_valid = false;
            vim_count = 0;
            return false;
        }
        g_pending = true;
        return false;
    }

    uint8_t n = vim_count ? vim_count : 1;

    switch (keycode) {
        case VIM_H:
        case VIM_J:
        case VIM_K:
        case VIM_L:
        case VIM_W:
        case VIM_E:
        case VIM_B:
            vim_visual_move(keycode, n);
            vim_count = 0;
            return false;
        case VIM_0:
            vim_emit_chord(MOD_LSFT, KC_HOME);
            vim_emit_chord(MOD_LSFT, KC_HOME);
            sel_valid = false;
            vim_count = 0;
            return false;
        case KC_4: /* $：Shift+4 */
            if (shift) {
                vim_emit_chord(MOD_LSFT, KC_END);
                sel_valid = false;
            }
            vim_count = 0;
            return false;
        case KC_6: /* ^：Shift+6 */
            if (shift) {
                vim_emit_chord(MOD_LSFT, KC_HOME);
                sel_valid = false;
            }
            vim_count = 0;
            return false;
        case VIM_D:
        case VIM_X:
            vim_visual_action(VIM_LAYER_VISUAL, 'd');
            vim_count = 0;
            return false;
        case VIM_Y:
            vim_visual_action(VIM_LAYER_VISUAL, 'y');
            vim_count = 0;
            return false;
        case VIM_C:
        case VIM_S:
            vim_visual_action(VIM_LAYER_VISUAL, 'c');
            vim_count = 0;
            return false;
        case VIM_P:
            vim_visual_action(VIM_LAYER_VISUAL, 'p');
            vim_count = 0;
            return false;
        case KC_V: /* v / V */
            if (shift) {
                /* Visual → VLINE：保持 Shift 扩选整行（GAP-09） */
                vim_emit_chord(MOD_LSFT, KC_HOME);
                vim_emit_chord(MOD_LSFT, KC_HOME);
                vim_emit_chord(MOD_LSFT, KC_END);
                sel_valid = false;
                sel_down  = true;
                vim_count = 0;
                vim_move_layer(VIM_LAYER_VLINE);
            }
            /* 无 Shift：留在 Visual（不产生 pending） */
            return false;
        default:
            break;
    }

    /* 修饰键透传；其它键吞掉、留在 Visual。 */
    if (vim_keycode_mod_bit(keycode) != 0) {
        return true;
    }
    return false;
}

/* VLINE（行选）按下处理。 */
static bool vim_vline_press(uint16_t keycode, uint8_t row, uint8_t col) {
    uint8_t mods = vim_mods();
    bool shift   = vim_shift_held(mods);

    if (keycode == VIM_FN) {
        vim_enter_fn();
        return false;
    }

    if (g_pending) {
        g_pending = false;
        if (keycode == VIM_G && !shift) {
            vim_emit_chord(MOD_LCTL | MOD_LSFT, KC_HOME);
            sel_valid = false;
            vim_count = 0;
            return false;
        }
    }

    if (keycode == VIM_COUNT) {
        uint8_t value = vim_digit_value(col);
        if (value) {
            vim_count = value;
        }
        return false;
    }
    if (keycode == VIM_G) {
        if (shift) {
            vim_emit_chord(MOD_LCTL | MOD_LSFT, KC_END);
            sel_valid = false;
            vim_count = 0;
            return false;
        }
        g_pending = true;
        return false;
    }

    uint8_t n = vim_count ? vim_count : 1;

    switch (keycode) {
        case VIM_OP_PASS:
            /* VLINE 的 h/l/0/^/$：不发键，丢弃 count（GAP-08） */
            vim_count = 0;
            return false;
        case VIM_J:
            vim_emit_repeat_chord(MOD_LSFT, KC_DOWN, n);
            sel_down  = true;
            sel_valid = false;
            vim_count = 0;
            return false;
        case VIM_K:
            vim_emit_repeat_chord(MOD_LSFT, KC_UP, n);
            sel_down  = false;
            sel_valid = false;
            vim_count = 0;
            return false;
        case VIM_W:
        case VIM_E:
            vim_emit_repeat_chord(MOD_LSFT, KC_DOWN, n); /* 行选按整行扩选 */
            sel_down  = true;
            sel_valid = false;
            vim_count = 0;
            return false;
        case VIM_B:
            vim_emit_chord(MOD_LSFT, KC_UP);
            sel_down  = false;
            sel_valid = false;
            vim_count = 0;
            return false;
        case VIM_D:
        case VIM_X:
            vim_visual_action(VIM_LAYER_VLINE, 'd');
            vim_count = 0;
            return false;
        case VIM_Y:
            vim_visual_action(VIM_LAYER_VLINE, 'y');
            vim_count = 0;
            return false;
        case VIM_C:
        case VIM_S:
            vim_visual_action(VIM_LAYER_VLINE, 'c');
            vim_count = 0;
            return false;
        case VIM_P:
            vim_visual_action(VIM_LAYER_VLINE, 'p');
            vim_count = 0;
            return false;
        case KC_V: /* v / V */
            if (shift) {
                vim_count = 0;
                return false; /* VLINE 内 V 无操作 */
            }
            /* v：切字符选；宿主选区仍为整行（已知近似） */
            sel_valid  = false;
            sel_offset = 0;
            vim_count  = 0;
            vim_move_layer(VIM_LAYER_VISUAL);
            return false;
        default:
            break;
    }

    if (vim_keycode_mod_bit(keycode) != 0) {
        return true;
    }
    return false;
}

/* ------------------------------------------------------------------------- */
/* 鼠标模式（层 14）                                                           */
/* ------------------------------------------------------------------------- */

static uint16_t vim_ms_for_arrow(uint8_t row, uint8_t col) {
    if (row == 4 && col == 14) return MS_UP;
    if (row == 5 && col == 13) return MS_LEFT;
    if (row == 5 && col == 14) return MS_DOWN;
    if (row == 5 && col == 15) return MS_RGHT;
    return KC_NO;
}

static void vim_mouse_enter(void) {
    vim_mode_t mode = vim_current_mode();
    if (mode == VIM_MODE_MOUSE) {
        vim_mouse_exit(false);
        return;
    }

    uint8_t ret;
    mouse_sel_saved = false;
    if (mode == VIM_MODE_VISUAL || mode == VIM_MODE_VLINE) {
        ret = (uint8_t)(mode == VIM_MODE_VISUAL ? VIM_LAYER_VISUAL : VIM_LAYER_VLINE);
        mouse_sel_saved = true;
        saved_sel_valid = sel_valid;
        saved_sel_offset = sel_offset;
        saved_sel_down = sel_down;
    } else if (mode == VIM_MODE_NORMAL) {
        ret = VIM_LAYER_NORMAL;
    } else if (vim_is_operator_mode(mode)) {
        ret = VIM_LAYER_NORMAL;
    } else {
        ret = vim_base_layer();
    }
    mouse_return_layer = ret;
    mouse_esc_swallow  = false;

    /* 进入时丢弃未完成命令（Visual/VLINE 的选区模型另存）。 */
    vim_count    = 0;
    g_pending    = false;
    op_g_pending = false;

    switch_internal = true;
    layer_off(VIM_LAYER_FUNCTION); /* README §4.1：layer_off(15) + TO(14) */
    layer_move(VIM_LAYER_MOUSE);
    switch_internal = false;
}

static void vim_mouse_exit(bool by_esc) {
    /* 松开所有鼠标键/指针/滚轮（QMK 提供 mousekey_clear） */
    mousekey_clear();
    uint8_t ret = mouse_return_layer;
    if (!by_esc && mouse_sel_saved && (ret == VIM_LAYER_VISUAL || ret == VIM_LAYER_VLINE)) {
        /* 非 Esc 退出：恢复进入时保存的选区模型（README §4.1/§4.4） */
        sel_valid  = saved_sel_valid;
        sel_offset = saved_sel_offset;
        sel_down   = saved_sel_down;
    }
    mouse_sel_saved = false;
    vim_count       = 0;
    g_pending       = false;
    op_g_pending    = false;
    switch_internal = true;
    layer_move(ret);
    switch_internal = false;
}

static bool vim_mouse_press(uint16_t keycode, uint8_t row, uint8_t col, uint8_t depth) {
    uint8_t mods = vim_mods();
    bool shift   = vim_shift_held(mods);

    if (keycode == VIM_FN) {
        vim_enter_fn();
        return false;
    }

    /* Esc：专用退出键（GAP-04）：零帧、回返回层、不恢复选区模型。 */
    if (row == 0 && col == 0) {
        mouse_esc_swallow = true;
        vim_mouse_exit(true);
        return false;
    }

    /* 物理方向键按位置解析为鼠标方向（D-07 / H-17-04） */
    if (vim_is_arrow_pos(row, col)) {
        uint16_t ms = vim_ms_for_arrow(row, col);
        if (ms != KC_NO) {
            vim_stack_push(row, col, VIM_STK_MOUSE_DIR, (uint8_t)ms);
            register_code((uint8_t)ms);
            return false;
        }
    }

    /* Shift + J/K：滚轮（README §4.3；判定用解析后的 MS_DOWN/MS_UP，不按物理键位） */
    if (shift && (keycode == MS_DOWN || keycode == MS_UP)) {
        uint16_t wheel = (keycode == MS_DOWN) ? MS_WHLD : MS_WHLU;
        vim_stack_push(row, col, VIM_STK_WHEEL, 0);
        vim_emit_begin();
        register_code((uint8_t)wheel);
        unregister_code((uint8_t)wheel);
        vim_emit_end();
        return false;
    }

    /* 指针 / 鼠标按键：交给 QMK mousekey 原生处理（按下即按住、原生连发） */
    if (keycode == MS_LEFT || keycode == MS_DOWN || keycode == MS_UP || keycode == MS_RGHT ||
        keycode == MS_BTN1 || keycode == MS_BTN2) {
        return true;
    }

    /* Shift 不退出 */
    if (keycode == KC_LSFT || keycode == KC_RSFT) {
        return true;
    }

    /* Caps = Ctrl：与 Ctrl 相同，退出并重新识别为 LCTL（BASE 的 Caps 已映射 LCTL） */
    if (row == 3 && col == 0) {
        vim_mouse_exit(false);
        return true;
    }

    /* Ctrl / Alt / GUI：退出并重新识别该修饰键 */
    if (vim_keycode_mod_bit(keycode) != 0) {
        vim_mouse_exit(false);
        return true;
    }

    /* 其它任意键：退出、松开所有鼠标键、重新识别该键码（README §4.4） */
    vim_mouse_exit(false);

    if (mouse_return_layer == VIM_LAYER_BASE || mouse_return_layer == VIM_LAYER_WIN_BASE) {
        return true; /* 返回 Insert：QMK 缓存的就是 BASE 键码，原生发出 */
    }

    /* 返回模式层：按该层重新识别（可能再次切模式）。 */
    if (depth >= VIM_REPROCESS_CAP) {
        return false;
    }
    vim_reprocess_in_layer(mouse_return_layer, row, col, (uint8_t)(depth + 1));
    return false;
}

/* ------------------------------------------------------------------------- */
/* FUNCTION 层（层 15）                                                        */
/* ------------------------------------------------------------------------- */

static void vim_toggle_vim(void) {
    if (vim_on) {
        /* 关闭：禁用 Vim，回 BASE（Caps 仍由 BASE 映射成 Ctrl）。 */
        vim_on = false;
        vim_clear_pending();
        insert_active = false;
        grace_valid   = false;
        sel_valid     = true;
        sel_offset    = 0;
        vim_move_layer(vim_base_layer());
    } else {
        /* 开启：从 NORMAL 起（TO(8)）。 */
        vim_on = true;
        vim_clear_pending();
        insert_active = false;
        grace_valid   = false;
        sel_valid     = true;
        sel_offset    = 0;
        vim_move_layer(VIM_LAYER_NORMAL);
    }
}

static bool vim_function_press(uint16_t keycode, bool pressed) {
    if (!pressed) {
        /* 开关 / 鼠标入口的 release 必须成对吞掉，不发给宿主 */
        if (keycode == VIM_TOGGLE || keycode == VIM_MOUSE_ENTER) {
            return false;
        }
        return true; /* F 区 / 音量 / 亮度 / 电量 / 蓝牙：原生释放 */
    }

    if (keycode == VIM_TOGGLE) {
        vim_toggle_vim();
        return false;
    }
    if (keycode == VIM_MOUSE_ENTER) {
        vim_mouse_enter();
        return false;
    }
    if (keycode == KC_NO) {
        return false;
    }
    /* F1-F12 / VOLD/VOLU / BRIU/BRID / BAT_SHOW / LNK_*：放行给 QMK 与原厂 kb 钩子 */
    return true;
}

/* ------------------------------------------------------------------------- */
/* Esc 判定（README §2.1.2）                                                   */
/* ------------------------------------------------------------------------- */

static void vim_grace_start(void) {
    grace_valid = true;
    grace_start = timer_read32();
}

static void vim_grace_clear(void) {
    grace_valid = false;
}

static bool vim_grace_within(void) {
    return grace_valid && (timer_elapsed32(grace_start) < VIM_GRACE_MS);
}

/* Insert + Shift+Esc：左 Shift → ~，右 Shift → `（右 Shift 被剥离不残留）。 */
static void vim_insert_shift_esc(uint8_t mods) {
    bool left_shift  = (mods & MOD_LSFT) != 0;
    bool right_shift = (mods & MOD_RSFT) != 0;
    if (!left_shift && !right_shift) {
        return;
    }
    emit_saved_mods = get_mods();
    clear_mods();
    if (left_shift) {
        set_mods(MOD_LSFT);
    }
    register_code(KC_GRV);
    unregister_code(KC_GRV);
    /* 右 Shift 被剥离：恢复时从宿主修饰里去掉 RSFT，避免残留到下一键 */
    set_mods(emit_saved_mods & (uint8_t)~MOD_RSFT);
    send_keyboard_report();
}

/* 从 Insert 离开（回 Normal）时的收尾：计数插入重放 + 光标补偿。 */
static void vim_leave_insert_to_normal(void) {
    vim_finish_insert();
    vim_move_layer(VIM_LAYER_NORMAL);
    vim_grace_clear();
    vim_clear_pending();
}

static bool vim_esc_press(void) {
    esc_down   = true;
    esc_time   = timer_read32();
    esc_mode   = vim_active_layer();
    esc_vim_on = vim_on;
    return false;
}

static bool vim_esc_release(void) {
    if (!esc_down) {
        return true;
    }
    esc_down = false;

    /* press/release 之间 Vim 被关闭：丢弃本次判定，release 仍吞掉。 */
    if (!esc_vim_on || !vim_on) {
        return false;
    }

    uint32_t duration = timer_elapsed32(esc_time);
    uint8_t mods      = vim_mods();
    bool ctrl_alt_gui = vim_ctrl_held(mods) || vim_alt_held(mods) || vim_gui_held(mods);
    uint8_t mode      = esc_mode;

    /* Insert / Normal + Ctrl/Alt/GUI：保留修饰发 1 个 Esc，模式不变。 */
    if (ctrl_alt_gui && (mode == VIM_LAYER_BASE || mode == VIM_LAYER_WIN_BASE || mode == VIM_LAYER_FN || mode == VIM_LAYER_WIN_FN || mode == VIM_LAYER_NORMAL)) {
        vim_emit_chord(vim_direction_mods(mods), KC_ESC);
        vim_clear_pending();
        return false;
    }

    if (mode == VIM_LAYER_BASE || mode == VIM_LAYER_WIN_BASE || mode == VIM_LAYER_FN || mode == VIM_LAYER_WIN_FN) {
        /* Insert */
        if (vim_shift_held(mods)) {
            /* Shift+Esc（仅 Insert）：发 ~/`，模式不变、不进宽限判定（GAP-02） */
            vim_insert_shift_esc(mods);
            return false;
        }
        if (vim_grace_within()) {
            if (duration < VIM_ESC_SHORT_MS) {
                /* 宽限窗口内的短按：发真 Esc，留在 Insert，重置窗口 */
                vim_emit_tap(KC_ESC);
                vim_grace_start();
                return false;
            }
            /* 宽限窗口内长按：进 Normal、宿主零帧、清窗口 */
            vim_leave_insert_to_normal();
            return false;
        }
        /* 宽限窗口外：进 Normal、宿主零帧 */
        vim_leave_insert_to_normal();
        return false;
    }

    if (mode == VIM_LAYER_NORMAL) {
        if (g_pending) {
            /* g 前缀等待中 Esc：只发 1 个 Esc，不进 Insert（README §2.9） */
            g_pending = false;
            vim_emit_tap(KC_ESC);
            vim_count = 0;
            return false;
        }
        /* Normal 空闲：发真 Esc、进 Insert、开 3 秒宽限 */
        vim_emit_tap(KC_ESC);
        vim_move_layer(vim_base_layer());
        vim_grace_start();
        vim_clear_pending();
        insert_active = false;
        sel_valid = true;
        sel_offset = 0;
        return false;
    }

    if (mode == VIM_LAYER_D_OP || mode == VIM_LAYER_C_OP || mode == VIM_LAYER_Y_OP) {
        /* 操作符层：退出未完成命令回 NORMAL，只发 1 个 Esc，不进 Insert */
        vim_move_layer(VIM_LAYER_NORMAL);
        vim_emit_tap(KC_ESC);
        vim_clear_pending();
        return false;
    }

    if (mode == VIM_LAYER_VISUAL || mode == VIM_LAYER_VLINE) {
        /* 可视：退选区回 NORMAL，补发恰好 1 个 Esc */
        vim_move_layer(VIM_LAYER_NORMAL);
        vim_emit_tap(KC_ESC);
        vim_clear_pending();
        sel_valid = true;
        sel_offset = 0;
        return false;
    }

    return false;
}

/* ------------------------------------------------------------------------- */
/* 原厂 Fn（VIM_FN）                                                          */
/* ------------------------------------------------------------------------- */

static void vim_enter_fn(void) {
    vim_mode_t mode = vim_current_mode();
    if (mode == VIM_MODE_VISUAL) {
        fn_return_layer = VIM_LAYER_VISUAL;
    } else if (mode == VIM_MODE_VLINE) {
        fn_return_layer = VIM_LAYER_VLINE;
    } else if (mode == VIM_MODE_MOUSE) {
        fn_return_layer = VIM_LAYER_MOUSE;
    } else if (mode == VIM_MODE_NORMAL) {
        fn_return_layer = VIM_LAYER_NORMAL;
    } else if (vim_is_operator_mode(mode)) {
        fn_return_layer = VIM_LAYER_NORMAL;
    } else {
        fn_return_layer = vim_base_layer();
    }

    /* 置「Fn 临时切换」标志 → layer_move(BASE) → layer_on(原厂 Fn)。
     * 标志期间不清 count / g 前缀（README §3.5）。 */
    fn_active       = true;
    switch_internal = true;
    layer_move(vim_base_layer());
    layer_on(vim_fn_layer());
    switch_internal = false;
}

static void vim_leave_fn(void) {
    fn_active       = false;
    switch_internal = true;
    layer_off(vim_fn_layer());
    if (vim_on) {
        layer_move(fn_return_layer);
    } else {
        layer_move(vim_base_layer());
    }
    switch_internal = false;
}

/* ------------------------------------------------------------------------- */
/* 重识别（README §1.4.2）                                                     */
/* ------------------------------------------------------------------------- */

/* 在指定模式层重新识别一个物理位置的键：透明格发 BASE 键，KC_NO 吞掉，
 * 其余按该层命令处理。最多重解析 2 层（VIM_REPASS_CAP）。 */
static bool vim_reprocess_in_layer(uint8_t layer, uint8_t row, uint8_t col, uint8_t depth) {
    if (depth >= VIM_REPROCESS_CAP) {
        return false;
    }
    uint16_t keycode = vim_key_at(layer, row, col);
    if (keycode == KC_TRNS || keycode == KC_TRANSPARENT) {
        /* 模式层的透明格：把 BASE 键自己发出去（按下事件已被消费） */
        uint16_t base = vim_key_at(vim_base_layer(), row, col);
        if (base != KC_NO && base != KC_TRNS && base != KC_TRANSPARENT) {
            vim_emit_base_key(row, col, vim_mods());
        }
        return false;
    }
    if (keycode == KC_NO) {
        return false;
    }
    /* 该层命令处理返回 true 表示「原生透传」；当前按下事件已经消费，
     * 无法再交回 QMK，这里补发 BASE 键（保持语义）。 */
    bool native = vim_dispatch_press(layer, keycode, row, col, (uint8_t)(depth + 1));
    if (native) {
        uint16_t base = vim_key_at(vim_base_layer(), row, col);
        if (base != KC_NO && base != KC_TRNS && base != KC_TRANSPARENT) {
            vim_emit_base_key(row, col, vim_mods());
        }
    }
    return false;
}

/* ------------------------------------------------------------------------- */
/* 模式分派                                                                   */
/* ------------------------------------------------------------------------- */

static bool vim_dispatch_press(uint8_t layer, uint16_t keycode, uint8_t row, uint8_t col, uint8_t depth) {
    switch (layer) {
        case VIM_LAYER_NORMAL:
            return vim_normal_press(keycode, row, col);
        case VIM_LAYER_D_OP:
        case VIM_LAYER_C_OP:
        case VIM_LAYER_Y_OP:
            return vim_operator_press(layer, keycode, row, col, depth);
        case VIM_LAYER_VISUAL:
            return vim_visual_press(keycode, row, col);
        case VIM_LAYER_VLINE:
            return vim_vline_press(keycode, row, col);
        case VIM_LAYER_MOUSE:
            return vim_mouse_press(keycode, row, col, depth);
        default:
            return true;
    }
}

/* ------------------------------------------------------------------------- */
/* 主入口                                                                     */
/* ------------------------------------------------------------------------- */

bool vim_engine_process(uint16_t keycode, keyrecord_t *record) {
    uint8_t row = record->event.key.row;
    uint8_t col = record->event.key.col;
    bool pressed = record->event.pressed;

    /* 每次按键事件重置单条命令的动作预算。 */
    action_count = 0;

    /* 1. 物理修饰影子（按解析后的键码 + LM 合成修饰更新）。 */
    vim_shadow_update(keycode, pressed);

    /* 2. 右 Alt 全局拦截（Vim 开/关都成立，README §3.1）。
     *    按物理位置 (5,9) 拦截，不产生 RAlt/RGui 修饰。 */
    if (row == 5 && col == 9) {
        switch_internal = true;
        if (pressed) {
            layer_on(VIM_LAYER_FUNCTION);
        } else {
            /* VIM_TOGGLE / 鼠标入口可能已用 layer_move() 清掉层 15：
             * 这里 layer_off(15) 是空操作，右 Alt 松开不回任何层（§3.3.3）。 */
            layer_off(VIM_LAYER_FUNCTION);
        }
        switch_internal = false;
        return false;
    }

    /* 3. VIM_FN release 必须优先处理（Fn 临时切换可能已把层切走）。 */
    if (!pressed && keycode == VIM_FN) {
        if (fn_active) {
            vim_leave_fn();
        }
        return false;
    }

    /* 4. 鼠标 Esc：press 已退出，release 吞掉。 */
    if (!pressed && mouse_esc_swallow && row == 0 && col == 0) {
        mouse_esc_swallow = false;
        return false;
    }

    /* 5. Esc 判定：只在 Vim 开启、非 Fn 临时切换、非 FUNCTION 层、非鼠标模式，
     *    且当前层是 BASE 或模式层时接管。
     *    - 鼠标 Esc 在鼠标处理里单独处理（GAP-04）；
     *    - 层 15 的 Esc 是 KC_NO（右 Alt 按住时被吞）；
     *    - 原厂 Fn 层（1/3，含 Fn 临时切走的 BASE+FN）按原厂解析，不进入本判定
     *      （GAP-03：本键盘原厂 Fn 的 Esc 透明到 BASE，应发真 Esc）。 */
    uint8_t esc_layer = vim_active_layer();
    if (row == 0 && col == 0 && vim_on && !fn_active && !vim_function_held() &&
        (esc_layer == VIM_LAYER_BASE || esc_layer == VIM_LAYER_WIN_BASE || esc_layer >= VIM_LAYER_NORMAL)) {
        vim_mode_t mode = vim_current_mode();
        if (mode != VIM_MODE_MOUSE) {
            if (pressed) {
                return vim_esc_press();
            }
            return vim_esc_release();
        }
    }

    /* 6. release：消费栈配对（命令只在 press 执行一次，release 只出栈）。 */
    if (!pressed) {
        int8_t index = vim_stack_find(row, col);
        if (index >= 0) {
            vim_stack_entry_t entry;
            if (vim_stack_pop(index, &entry)) {
                if (entry.kind == VIM_STK_MOUSE_DIR) {
                    unregister_code(entry.aux);
                }
            }
            return false;
        }
        /* Vim 专用码的松开若没配对到（例如层 15 的 VIM_TOGGLE）：吞掉，
         * 不能让 QMK 把自定义码当普通键发给宿主。 */
        if (keycode >= QK_USER_0 && keycode <= QK_USER_31 && keycode != VIM_FN) {
            return false;
        }
        /* 未被消费的松开：交回 QMK（用按下时缓存的层/键码解析）。 */
        return true;
    }

    /* 7. FUNCTION(15) 叠加：右 Alt 按住时的独占功能层。 */
    if (vim_function_held()) {
        return vim_function_press(keycode, pressed);
    }

    /* 8. Fn 临时切换期间：按键全部按原厂 Fn / BASE 原生解析。 */
    if (fn_active) {
        return true;
    }

    /* 9. Vim 关闭：恢复普通键盘（右 Alt 拦截仍然生效）。 */
    if (!vim_on) {
        return true;
    }

    /* 10. 插入（BASE/FN）：记录计数插入的字符键，其它原生处理。 */
    uint8_t layer = vim_active_layer();
    if (layer == VIM_LAYER_BASE || layer == VIM_LAYER_WIN_BASE || layer == VIM_LAYER_FN || layer == VIM_LAYER_WIN_FN) {
        vim_insert_record(keycode);
        return true;
    }

    /* 11. 模式层：命令在 press 执行。 */
    bool native = vim_dispatch_press(layer, keycode, row, col, 0);
    if (!native) {
        /* 命令键的按下被吞：压入消费栈，release 时抵消（不发给宿主）。
         * - Esc / Fn / 鼠标方向键 / 滚轮已有专门配对，避免重复入栈；
         * - 同一物理位置已在栈里（鼠标方向键/滚轮）时不重复压入。 */
        if (keycode != VIM_FN && !(row == 0 && col == 0) && vim_stack_find(row, col) < 0) {
            vim_stack_push(row, col, VIM_STK_PLAIN, 0);
        }
        return false;
    }
    return true;
}

/* ------------------------------------------------------------------------- */
/* 灯光（README §2.1.5；落点见承接报告 §3.2）                                  */
/* ------------------------------------------------------------------------- */

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} vim_rgb_t;

static vim_rgb_t vim_state_color(void) {
    if (!vim_on) {
        return (vim_rgb_t){128, 0, 0}; /* 红：Vim 已关闭 */
    }

    uint8_t layer = vim_active_layer();
    switch (layer) {
        case VIM_LAYER_MOUSE:
            return (vim_rgb_t){0, 127, 128}; /* 青 */
        case VIM_LAYER_VLINE:
            return (vim_rgb_t){128, 0, 127}; /* 洋红 */
        case VIM_LAYER_VISUAL:
            return (vim_rgb_t){63, 0, 128}; /* 紫 */
        case VIM_LAYER_D_OP:
        case VIM_LAYER_C_OP:
        case VIM_LAYER_Y_OP:
            return (vim_rgb_t){0, 0, 128}; /* 蓝：沿用父模式 Normal */
        case VIM_LAYER_NORMAL:
            if (vim_count) {
                return (vim_rgb_t){127, 128, 0}; /* 黄：Normal + 已按数字 */
            }
            return (vim_rgb_t){0, 0, 128}; /* 蓝 */
        default:
            break;
    }

    /* Insert：Normal 空闲 Esc 回 Insert 后的 3 秒内是橙，其余为绿 */
    if (grace_valid && (timer_elapsed32(grace_start) < VIM_GRACE_MS)) {
        return (vim_rgb_t){128, 63, 0}; /* 橙 */
    }
    return (vim_rgb_t){0, 128, 0}; /* 绿 */
}

bool vim_engine_render(void) {
#ifdef RGB_MATRIX_ENABLE
    vim_rgb_t color = vim_state_color();
    rgb_matrix_set_color(VIM_LED_PRIMARY, color.r, color.g, color.b);
    rgb_matrix_set_color(VIM_LED_SECONDARY, (uint8_t)(color.r / 2), (uint8_t)(color.g / 2), (uint8_t)(color.b / 2));
#endif
    /* 必须返回 true：否则原厂电量数字绘制与 84 号灯置黑会被短路（D-18）。 */
    return true;
}

/* ------------------------------------------------------------------------- */
/* 初始化与切层钩子                                                            */
/* ------------------------------------------------------------------------- */

void vim_engine_init(void) {
    vim_on            = true;
    vim_count         = 0;
    g_pending         = false;
    op_g_pending      = false;
    fn_active         = false;
    fn_return_layer   = VIM_LAYER_BASE;
    switch_internal   = false;
    mouse_return_layer = VIM_LAYER_BASE;
    mouse_sel_saved   = false;
    mouse_esc_swallow = false;
    sel_valid         = true;
    sel_offset        = 0;
    sel_down          = true;
    saved_sel_valid   = true;
    saved_sel_offset  = 0;
    saved_sel_down    = true;
    esc_down          = false;
    grace_valid       = false;
    insert_active     = false;
    insert_repeat     = 0;
    rec_len           = 0;
    rec_overflow      = false;
    shadow_mods       = 0;
    synth_mods        = 0;
    vim_stack_clear();
    action_count      = 0;
    reg_linewise      = false;
    reg_known         = false;
    /* 运行期状态只放 RAM：绝不写 EEPROM（D-13）。 */
}

layer_state_t vim_engine_layer_state_set(layer_state_t state) {
    /* 引擎内部切层（TO() / Fn 临时切换 / FUNCTION 叠加）不在这里清状态：
     * 各命令在切层处自行处理 count / g / 操作符丢弃（README §1.4.1）。
     * 外部切层（例如拨档导致 effective layer 掉出模式层）做最小清理。 */
    if (!switch_internal && !fn_active && vim_on) {
        uint8_t layer = get_highest_layer(state | default_layer_state);
        if (layer < VIM_LAYER_NORMAL && !(state & ((layer_state_t)1 << VIM_LAYER_FUNCTION))) {
            /* 被动回到 BASE/FN：未完成命令丢弃，插入状态复位。 */
            g_pending    = false;
            op_g_pending = false;
            if (!insert_active) {
                vim_count = 0;
            }
        }
    }
    return state;
}
