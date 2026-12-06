/*
qmk-vim-alt / NuPhy Air75 V2 —— 鼠标模式（层 14）

规格第四章：
  - h/j/k/l 指针；方向键按物理位置解析为指针（不退出）
  - Shift+J/K 滚轮（Shift 判定用物理影子 + raw matrix 同 scan 补判）
  - Space 左键按住、Enter 右键
  - Caps/Ctrl/Alt/GUI/其它键：退出并重新识别；Shift 不退出
  - 退出 = 松开全部鼠标键/指针/滚轮，回进入前模式层；Esc 退出不恢复选区模型
*/
#include "vim.h"

#include "action_util.h"
#include "modifiers.h"

static uint8_t mouse_return_layer = VIM_LAYER_NORMAL;

/* 进入前若在 Visual/VLINE，保存选区模型；退出回同一可视模式时恢复。
 * Esc 退出是唯一例外：不恢复（规格 §4.4）。 */
static uint8_t saved_span;
static bool    saved_right;
static bool    saved_linear;
static uint8_t saved_vdir;
static uint8_t saved_host_w;   /* 宿主选区宽度原值（F-3） */
static int16_t saved_vline_off;/* VLINE 行偏移原值（F-3） */
static bool    restore_visual;

static bool is_arrow_pos(uint8_t row, uint8_t col) {
    return (row == 4 && col == 14) || (row == 5 && (col == 13 || col == 14 || col == 15));
}

static uint16_t arrow_to_ms(uint16_t kc) {
    switch (kc) {
        case KC_LEFT: return MS_LEFT;
        case KC_RGHT: return MS_RGHT;
        case KC_UP:   return MS_UP;
        case KC_DOWN: return MS_DOWN;
        default:      return 0;
    }
}

static uint8_t mouse_native_held; /* 原生处理（按钮/指针）的按住计数 */
static uint16_t wheel_held;        /* 当前按住的滚轮码（0=无；press on / release off） */
static uint16_t wheel_keycode;     /* 触发滚轮的按键码（MS_DOWN/MS_UP），用于 release 配对 */
static uint8_t mouse_dir_mask;    /* 物理方向键映射的指针按住位（按 MS 码区分） */

static uint8_t dir_bit(uint16_t ms) {
    switch (ms) {
        case MS_LEFT: return 1 << 0;
        case MS_DOWN: return 1 << 1;
        case MS_UP:   return 1 << 2;
        case MS_RGHT: return 1 << 3;
        default:      return 0;
    }
}

/* 物理方向键 release（由消费栈配对后回调）：按码清对应位（评审-2 I-11） */
void vim_mouse_dir_released(uint16_t ms) {
    mouse_dir_mask &= (uint8_t)~dir_bit(ms);
}

void vim_mouse_release_all(void) {
    /* 先判断是否需要向宿主补发归零报告；没按过任何鼠标键时不要发空帧
     * （Esc 退出等要求零帧）。 */
    bool active = mouse_dir_mask || mouse_native_held > 0;
    mousekey_clear(); /* 松开所有鼠标键/指针/滚轮 */
    if (active) mousekey_send();
    mouse_dir_mask    = 0;
    mouse_native_held = 0;
}

void vim_mouse_enter(void) {
    uint8_t before = vim_mode_layer_for_mouse();

    /* 鼠标模式内再按右 Alt+M：退出（测试规则 G-10），回进入前的模式层 */
    if (before == VIM_LAYER_MOUSE) {
        layer_off(VIM_LAYER_FUNCTION);
        vim_mouse_exit(0, 0, false, NULL);
        return;
    }

    if (before == VIM_LAYER_FUNCTION) before = VIM_LAYER_NORMAL;
    /* 原厂 Fn 层/侧灯层等临时层不算模式：退出回 BASE（Insert） */
    if (before != VIM_LAYER_BASE_MAC && before != VIM_LAYER_BASE_WIN && !vim_layer_is_mode(before)) {
        before = vim_base_layer();
    }
    mouse_return_layer = before;

    if (before == VIM_LAYER_VISUAL || before == VIM_LAYER_VLINE) {
        vim_visual_get(&saved_span, &saved_right, &saved_linear, &saved_vdir, &saved_host_w, &saved_vline_off);
        restore_visual = true;
    } else {
        restore_visual = false;
    }

    vim_discard_pending(); /* 丢弃未完成命令 */
    layer_off(VIM_LAYER_FUNCTION);
    layer_move(VIM_LAYER_MOUSE);
}

void vim_mouse_exit(uint8_t row, uint8_t col, bool reparse, keyrecord_t *record) {
    vim_mouse_release_all();

    /* 返回 Visual/VLINE 时恢复进入前保存的选区模型（Esc 退出由调用方清标志） */
    if (restore_visual && (mouse_return_layer == VIM_LAYER_VISUAL || mouse_return_layer == VIM_LAYER_VLINE)) {
        vim_visual_set(saved_span, saved_right, saved_linear, saved_vdir, saved_host_w, saved_vline_off);
    }
    restore_visual = false;

    layer_move(mouse_return_layer);
    if (mouse_return_layer == VIM_LAYER_BASE_MAC || mouse_return_layer == VIM_LAYER_BASE_WIN) {
        vim_resume_insert_session(); /* 退回 Insert：重新开始插入会话（复审-2 I-2） */
    }

    if (reparse) {
        vim_reparse(mouse_return_layer, row, col, record);
    }
}

bool vim_mouse_process(uint16_t keycode, keyrecord_t *record) {
    uint8_t row     = record->event.key.row;
    uint8_t col     = record->event.key.col;
    bool    pressed = record->event.pressed;
    bool    shift   = vim_shift_effective();

    /* 方向键必须按物理位置解析（排在「是否鼠标键」判断之前）：
     * press 按 BASE 层查方向键 → 映射 MS_*；release 由消费栈配对释放。 */
    if (is_arrow_pos(row, col)) {
        if (pressed) {
            uint16_t base = vim_key_at(vim_base_layer(), row, col);
            uint16_t ms   = arrow_to_ms(base);
            if (ms) {
                vim_consume_push(row, col, VIM_REL_MOUSE_DIR, ms, VIM_LAYER_MOUSE);
                mouse_dir_mask |= dir_bit(ms);
                mousekey_on((uint8_t)ms);
                mousekey_send();
            } else {
                vim_consume_push(row, col, VIM_REL_NONE, 0, VIM_LAYER_MOUSE);
            }
        }
        return false;
    }

    if (!pressed) {
        if (wheel_held && keycode == wheel_keycode) {
            /* 滚轮：只按配对键 release 才停（避免任意键 release 误停/吞键） */
            mousekey_off((uint8_t)wheel_held);
            wheel_held = 0;
            wheel_keycode = 0;
            /* 物理 Shift 仍按着则恢复宿主 Shift（press 时被临时摘掉） */
            uint8_t sh = vim_mods_effective() & (MOD_BIT_LSHIFT | MOD_BIT_RSHIFT);
            if (sh) {
                add_mods(sh);
                send_keyboard_report();
            }
            return false;
        }
        /* 原生 MS_* 的松开：更新按住计数，再交给 QMK 原生处理 */
        if (keycode == MS_BTN1 || keycode == MS_BTN2 || keycode == MS_BTN3 || keycode == MS_LEFT || keycode == MS_RGHT || keycode == MS_UP || keycode == MS_DOWN) {
            if (mouse_native_held > 0) mouse_native_held--;
        }
        vim_sync_native_mods(); /* 同 scan 修饰同步，避免释放报告残留旧修饰（D-2） */
        return true;
    }

    /* Esc：退出，不发键、不恢复选区模型 */
    if (keycode == KC_ESC) {
        restore_visual = false; /* Esc 退出是唯一不恢复选区模型的路径（§4.4） */
        vim_consume_push(row, col, VIM_REL_NONE, 0, VIM_LAYER_MOUSE);
        vim_mouse_exit(row, col, false, record);
        return false;
    }

    /* Shift：不退出（滚轮修饰） */
    if (keycode == KC_LSFT || keycode == KC_RSFT) {
        return true;
    }

    /* 右 Alt 位已由 vim_process_record 全局拦截，不会到达这里 */

    /* Space 左键 / Enter 右键：交给 QMK mousekey（按下即按住、松开即释放） */
    if (keycode == MS_BTN1 || keycode == MS_BTN2 || keycode == MS_BTN3) {
        mouse_native_held++;
        return true;
    }

    /* h/j/k/l 指针；Shift+J/K 改滚轮（不得按物理位置匹配 J/K） */
    if (keycode == MS_LEFT || keycode == MS_DOWN || keycode == MS_UP || keycode == MS_RGHT) {
        if (shift && (keycode == MS_DOWN || keycode == MS_UP)) {
            uint16_t wheel = (keycode == MS_DOWN) ? MS_WHLD : MS_WHLU;
            wheel_held = wheel;
            wheel_keycode = keycode;
            /* 宿主把 Shift+纵向滚轮当横向滚动：滚轮期间临时摘掉宿主 Shift */
            uint8_t sh = get_mods() & (MOD_BIT_LSHIFT | MOD_BIT_RSHIFT);
            if (sh) {
                del_mods(sh);
                send_keyboard_report();
            }
            mousekey_on((uint8_t)wheel);  /* 只 on，不 send：发送由 QMK 完成 */
            /* 不压消费栈：release 未命中 → 继续到本函数 !pressed 分支做 off */
            return false;
        }
        mouse_native_held++;
        return true;
    }

    /* 其它任意键：退出并重新识别该键码。
     * 修饰键（Caps 在 BASE 已映射为左 Ctrl）必须按原生修饰注册，
     * 不能走模式层的 Vim 命令解析，否则会变成 Ctrl+Ctrl 之类的错误和弦。 */
    if (IS_MODIFIER_KEYCODE(keycode)) {
        vim_mouse_release_all();
        layer_move(mouse_return_layer);
        if (mouse_return_layer == VIM_LAYER_BASE_MAC || mouse_return_layer == VIM_LAYER_BASE_WIN) {
            vim_resume_insert_session(); /* 修饰键退出也恢复 Insert 会话（F-4/I-2） */
        }
        vim_consume_push(row, col, VIM_REL_PASSTHRU, keycode, mouse_return_layer);
        /* 修饰键只发修饰位，不能走 register/add_key（否则产生 0xE0 键动作） */
        add_mods(MOD_BIT(keycode));
        send_keyboard_report();
        return false;
    }

    vim_mouse_exit(row, col, true, record);
    return false;
}
