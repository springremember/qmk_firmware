/*
 * qmk-vim-alt / NuPhy Air75 V2 / ANSI 84 / A 版实现（vim-a）
 *
 * 16 层 keymap：
 *   0 Mac BASE / 1 Mac Fn / 2 Win BASE / 3 Win Fn / 4 侧灯层  —— 原厂原样，
 *   仅按规格把 BASE 0/2 的 Caps 位改为 KC_LCTL、Fn 层 1/3 的 Caps 位补 KC_CAPS。
 *   5-7  空层（原厂未用，保留给 VIA）
 *   8 NORMAL / 9 D_OP / 10 C_OP / 11 Y_OP / 12 VISUAL / 13 VLINE
 *   14 MOUSE / 15 FUNCTION
 *
 * 所有运行期逻辑（状态机 / 发键 / 修饰影子 / 消费栈 / 灯光）在 vim_engine.c。
 * 本文件只负责：层表、Vim 键码、QMK 钩子转发、编译期断言。
 */

#include QMK_KEYBOARD_H

#include "vim_keycodes.h"
#include "vim_engine.h"

/* ------------------------------------------------------------------------- */
/* 16 层 keymap                                                               */
/* ------------------------------------------------------------------------- */

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    /* ---------------------------------------------------------------- 0 Mac BASE
     * 原厂 Mac 层；唯一改动：Caps (3,0) -> KC_LCTL（README §2.1.3 / D-04）。 */
    [VIM_LAYER_BASE] = LAYOUT_ansi_84(
        KC_ESC,   KC_BRID, KC_BRIU, MAC_TASK, MAC_SEARCH, MAC_VOICE, MAC_DND,  KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU, MAC_PRTA, KC_INS,  KC_DEL,
        KC_GRV,   KC_1,    KC_2,    KC_3,     KC_4,        KC_5,       KC_6,     KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS, KC_EQL,            KC_BSPC, KC_PGUP,
        KC_TAB,   KC_Q,    KC_W,    KC_E,     KC_R,        KC_T,       KC_Y,     KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC, KC_RBRC,           KC_BSLS, KC_PGDN,
        KC_LCTL,  KC_A,    KC_S,    KC_D,     KC_F,        KC_G,       KC_H,     KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,                    KC_ENT,  KC_HOME,
        KC_LSFT,           KC_Z,    KC_X,     KC_C,        KC_V,       KC_B,     KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH,                    KC_RSFT, KC_UP,   KC_END,
        KC_LCTL,  KC_LALT, KC_LGUI,                                 KC_SPC,                             KC_RGUI, MO(1),   KC_RCTL,                    KC_LEFT, KC_DOWN, KC_RGHT),

    /* ---------------------------------------------------------------- 1 Mac Fn
     * 原厂 Mac Fn 层；唯一改动：(3,0) 显式 KC_CAPS（Fn+Caps 仍是 Caps Lock）。 */
    [VIM_LAYER_FN] = LAYOUT_ansi_84(
        _______, KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  MAC_PRT, _______, _______,
        _______, LNK_BLE1, LNK_BLE2, LNK_BLE3, LNK_RF, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, DEV_RESET, SLEEP_MODE,        BAT_SHOW, _______,
        KC_CAPS, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______,
        _______,          _______, _______, RGB_TEST, _______, BAT_NUM, _______, MO(4),  RGB_SPD, RGB_SPI, _______,                   _______, RGB_VAI, _______,
        _______, _______, _______,                            _______,                            _______, MO(1),   _______,                   RGB_MOD, RGB_VAD, RGB_HUI),

    /* ---------------------------------------------------------------- 2 Win BASE
     * 原厂 Win 层；唯一改动：Caps (3,0) -> KC_LCTL。 */
    [VIM_LAYER_WIN_BASE] = LAYOUT_ansi_84(
        KC_ESC,   KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  KC_PSCR, KC_INS,  KC_DEL,
        KC_GRV,   KC_1,    KC_2,    KC_3,    KC_4,    KC_5,    KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS, KC_EQL,           KC_BSPC, KC_PGUP,
        KC_TAB,   KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,    KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC, KC_RBRC,          KC_BSLS, KC_PGDN,
        KC_LCTL,  KC_A,    KC_S,    KC_D,    KC_F,    KC_G,    KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,                   KC_ENT,  KC_HOME,
        KC_LSFT,           KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH,                   KC_RSFT, KC_UP,   KC_END,
        KC_LCTL,  KC_LGUI, KC_LALT,                            KC_SPC,                            KC_RALT, MO(3),   KC_RCTL,                   KC_LEFT, KC_DOWN, KC_RGHT),

    /* ---------------------------------------------------------------- 3 Win Fn
     * 原厂 Win Fn 层；唯一改动：(3,0) 显式 KC_CAPS。 */
    [VIM_LAYER_WIN_FN] = LAYOUT_ansi_84(
        _______, KC_BRID, KC_BRIU, _______, _______, _______, _______, KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU, _______, _______, _______,
        _______, LNK_BLE1, LNK_BLE2, LNK_BLE3, LNK_RF, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, DEV_RESET, SLEEP_MODE,        BAT_SHOW, _______,
        KC_CAPS, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______,
        _______,          _______, _______, RGB_TEST, _______, BAT_NUM, _______, MO(4),  RGB_SPD, RGB_SPI, _______,                   _______, RGB_VAI, _______,
        _______, _______, _______,                            _______,                            _______, MO(3),   _______,                   RGB_MOD, RGB_VAD, RGB_HUI),

    /* ---------------------------------------------------------------- 4 侧灯层
     * 原厂侧灯层：完全保持原样（Fn+M 进入）。 */
    [VIM_LAYER_SIDE] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______,
        _______,          _______, _______, _______, _______, _______, _______, _______, SIDE_SPD, SIDE_SPI, _______,                   _______, SIDE_VAI, _______,
        _______, _______, _______,                            _______,                            _______, MO(4),   _______,                   SIDE_MOD, SIDE_VAD, SIDE_HUI),

    /* ---------------------------------------------------------------- 5-7 空层（原厂未用；VIA 可编辑） */
    [5] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______,
        _______,          _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______, _______,
        _______, _______, _______,                            _______,                            _______, _______, _______,                   _______, _______, _______),

    [6] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______,
        _______,          _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______, _______,
        _______, _______, _______,                            _______,                            _______, _______, _______,                   _______, _______, _______),

    [7] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______,
        _______,          _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______, _______,
        _______, _______, _______,                            _______,                            _______, _______, _______,                   _______, _______, _______),

    /* ---------------------------------------------------------------- 8 NORMAL
     * README §2.2。h/j/k/l 映射为原生方向键（§2.10.3 归一化回 VIM_H/J/K/L）。
     * 「其它字母/符号」也写入 BASE 键码（而不是 KC_NO）：Ctrl/Alt/GUI+字母
     * 必须能按 BASE 值透传（§2.2.3/§2.2.4），裸键由 glue 吞掉。 */
    [VIM_LAYER_NORMAL] = LAYOUT_ansi_84(
        VIM_ESC,  _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        KC_GRV,   VIM_COUNT_1, VIM_COUNT_2, VIM_COUNT_3, VIM_COUNT_4, VIM_COUNT_5, VIM_COUNT_6, VIM_COUNT_7, VIM_COUNT_8, VIM_COUNT_9, VIM_0, VIM_MINS, VIM_EQL, KC_BSPC, KC_PGUP,
        KC_TAB,   KC_Q,    VIM_W,   VIM_E,   KC_R,    KC_T,    VIM_Y,   VIM_U,   VIM_I,   VIM_O,   VIM_P,   KC_LBRC, KC_RBRC,          KC_BSLS, KC_PGDN,
        _______,  VIM_A,   VIM_S,   VIM_D,   KC_F,    VIM_G,   KC_LEFT, KC_DOWN, KC_UP,   KC_RGHT, KC_SCLN, KC_QUOT,                   _______, _______,
        _______,           KC_Z,    VIM_X,   VIM_C,   VIM_V,   VIM_B,   KC_N,    KC_M,    VIM_COMM, VIM_DOT, VIM_SLSH,                  _______, _______, _______,
        _______,  _______, _______,                            VIM_SPACE,                          _______, VIM_FN,  _______,                   _______, _______, _______),

    /* ---------------------------------------------------------------- 9 D_OP
     * 目标键写专用目标码（别名），其余格统一 VIM_OP_PASS（透传标记码）。
     * 方向键格写 KC_TRNS：glue 收到方向键后归一化，可当目标（dl 与 d→ 等价）。 */
    [VIM_LAYER_D_OP] = LAYOUT_ansi_84(
        VIM_ESC,  VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_4, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_0, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        VIM_OP_PASS, VIM_OP_PASS, VIM_OP_W, VIM_OP_E, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        _______,  VIM_OP_PASS, VIM_OP_PASS, VIM_DD,  VIM_OP_PASS, VIM_OP_G, VIM_OP_PASS, VIM_OP_J, VIM_OP_K, VIM_OP_L, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        _______,           VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_B, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, _______, _______, VIM_OP_PASS,
        _______,  _______, _______,                            VIM_OP_PASS,                        _______, VIM_OP_PASS, _______,                   _______, _______, _______),

    /* ---------------------------------------------------------------- 10 C_OP */
    [VIM_LAYER_C_OP] = LAYOUT_ansi_84(
        VIM_ESC,  VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_4, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_0, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        VIM_OP_PASS, VIM_OP_PASS, VIM_OP_W, VIM_OP_E, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        _______,  VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_CC,   VIM_OP_G, VIM_OP_PASS, VIM_OP_J, VIM_OP_K, VIM_OP_L, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        _______,           VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_B, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, _______, _______, VIM_OP_PASS,
        _______,  _______, _______,                            VIM_OP_PASS,                        _______, VIM_OP_PASS, _______,                   _______, _______, _______),

    /* ---------------------------------------------------------------- 11 Y_OP */
    [VIM_LAYER_Y_OP] = LAYOUT_ansi_84(
        VIM_ESC,  VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_4, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_0, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        VIM_OP_PASS, VIM_OP_PASS, VIM_OP_W, VIM_OP_E, VIM_OP_PASS, VIM_OP_PASS, VIM_YY,  VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        _______,  VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_G, VIM_OP_PASS, VIM_OP_J, VIM_OP_K, VIM_OP_L, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS,
        _______,           VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_B, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, VIM_OP_PASS, _______, _______, VIM_OP_PASS,
        _______,  _______, _______,                            VIM_OP_PASS,                        _______, VIM_OP_PASS, _______,                   _______, _______, _______),

    /* ---------------------------------------------------------------- 12 VISUAL（字符选）
     * h/j/k/l 用 VIM_H/J/K/L 专用码（与物理方向键区分）；物理方向键 KC_NO 吞掉。 */
    [VIM_LAYER_VISUAL] = LAYOUT_ansi_84(
        VIM_ESC,  _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______,  VIM_COUNT_1, VIM_COUNT_2, VIM_COUNT_3, VIM_DOLLAR, VIM_COUNT_5, VIM_CARET, VIM_COUNT_7, VIM_COUNT_8, VIM_COUNT_9, VIM_0, _______, _______, _______, _______,
        _______,  _______, VIM_W, VIM_E, _______, _______, VIM_VIS_Y, _______, _______, _______, VIM_VIS_P, _______, _______,          _______, _______,
        _______,  _______, VIM_VIS_S, VIM_VIS_D, _______, VIM_G, VIM_H, VIM_J, VIM_K, VIM_L, _______, _______,                   _______, _______,
        _______,           _______, VIM_VIS_X, VIM_VIS_C, VIM_VIS_V, VIM_B, _______, _______, _______, _______, _______,                   _______, _______, _______,
        _______,  _______, _______,                            _______,                            _______, VIM_FN,  _______,                   _______, _______, _______),

    /* ---------------------------------------------------------------- 13 VLINE（行选）
     * h/l/0/^/$ 为「无操作 + 丢弃 count」的专用码；物理方向键 KC_NO 吞掉。 */
    [VIM_LAYER_VLINE] = LAYOUT_ansi_84(
        VIM_ESC,  _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______,  VIM_COUNT_1, VIM_COUNT_2, VIM_COUNT_3, VIM_VLINE_NOOP, VIM_COUNT_5, VIM_VLINE_NOOP, VIM_COUNT_7, VIM_COUNT_8, VIM_COUNT_9, VIM_VLINE_NOOP, _______, _______, _______, _______,
        _______,  _______, VIM_VLINE_W, VIM_VLINE_E, _______, _______, VIM_VIS_Y, _______, _______, _______, VIM_VIS_P, _______, _______,          _______, _______,
        _______,  _______, VIM_VIS_S, VIM_VIS_D, _______, VIM_G, VIM_VLINE_NOOP, VIM_VLINE_J, VIM_VLINE_K, VIM_VLINE_NOOP, _______, _______,                   _______, _______,
        _______,           _______, VIM_VIS_X, VIM_VIS_C, VIM_VIS_V, VIM_VLINE_B, _______, _______, _______, _______, _______,                   _______, _______, _______,
        _______,  _______, _______,                            _______,                            _______, VIM_FN,  _______,                   _______, _______, _______),

    /* ---------------------------------------------------------------- 14 MOUSE
     * h/j/k/l 直接映射 MS_*；其余键 KC_TRNS 以便「其它键退出并重识别」拿得到
     * 键码；物理方向键由 glue 按位置解析为鼠标方向（D-07）。 */
    [VIM_LAYER_MOUSE] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, MS_LEFT, MS_DOWN, MS_UP,  MS_RGHT, _______, _______,                   MS_BTN2, _______,
        _______,          _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______, _______,
        _______, _______, _______,                            MS_BTN1,                            _______, VIM_FN,  _______,                   _______, _______, _______),

    /* ---------------------------------------------------------------- 15 FUNCTION（右 Alt 按住）
     * 除功能键外全部显式 KC_NO（不能写 KC_TRNS，否则右 Alt 按住会落回模式层）。 */
    [VIM_LAYER_FUNCTION] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,           _______, _______,
        _______, LNK_BLE1, LNK_BLE2, _______, LNK_BLE3, LNK_RF, _______, _______, _______, _______, _______, _______, _______,          _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______,
        _______,          _______, _______, _______, VIM_TOGGLE, _______, _______, VIM_MOUSE_ENTER, _______, _______, _______,          _______, KC_BRIU, _______,
        _______, _______, _______,                            BAT_SHOW,                           _______, _______, _______,                   KC_VOLD, KC_BRID, KC_VOLU),
};

/* ------------------------------------------------------------------------- */
/* 编译期断言（README §1.2.3 / §2.1.3 / 承接报告 D-14 / D-18）                 */
/* ------------------------------------------------------------------------- */

_Static_assert(sizeof(layer_state_t) == 4, "层状态必须是 32 位（LAYER_STATE_32BIT）");
_Static_assert(MAX_LAYER == 16, "MAX_LAYER 必须是 16，否则层 8-15 不可寻址");
_Static_assert(DYNAMIC_KEYMAP_LAYER_COUNT == 8, "动态键图只能管 0-7 层（DKL=8）");
_Static_assert(MATRIX_ROWS == VIM_MATRIX_ROWS && MATRIX_COLS == VIM_MATRIX_COLS, "矩阵几何必须是 6x17");
_Static_assert(RGB_MATRIX_LED_COUNT == 85, "键灯 layout 必须是 85 条（0-83 可用，84 恒灭）");
_Static_assert(sizeof(keymaps) / sizeof(keymaps[0]) == 16, "keymap 必须恰好 16 层");

/* Vim 码段检查：只占 QK_USER_0..31，且不碰原厂 QK_KB_0..23。 */
_Static_assert(VIM_ESC == QK_USER_0, "Vim 码必须从 QK_USER_0 开始");
_Static_assert(VIM_MOUSE_ENTER == QK_USER_31, "Vim 码必须恰好用满 QK_USER_0..31");
_Static_assert(VIM_ESC > QK_KB_23, "Vim 码不得占用原厂 QK_KB_0..23");

/* 层号两两不同（README §5.8.8）。 */
_Static_assert(VIM_LAYER_BASE != VIM_LAYER_FN && VIM_LAYER_BASE != VIM_LAYER_WIN_BASE && VIM_LAYER_BASE != VIM_LAYER_WIN_FN && VIM_LAYER_BASE != VIM_LAYER_SIDE && VIM_LAYER_BASE != VIM_LAYER_NORMAL && VIM_LAYER_BASE != VIM_LAYER_D_OP && VIM_LAYER_BASE != VIM_LAYER_C_OP && VIM_LAYER_BASE != VIM_LAYER_Y_OP && VIM_LAYER_BASE != VIM_LAYER_VISUAL && VIM_LAYER_BASE != VIM_LAYER_VLINE && VIM_LAYER_BASE != VIM_LAYER_MOUSE && VIM_LAYER_BASE != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_FN != VIM_LAYER_WIN_BASE && VIM_LAYER_FN != VIM_LAYER_WIN_FN && VIM_LAYER_FN != VIM_LAYER_SIDE && VIM_LAYER_FN != VIM_LAYER_NORMAL && VIM_LAYER_FN != VIM_LAYER_D_OP && VIM_LAYER_FN != VIM_LAYER_C_OP && VIM_LAYER_FN != VIM_LAYER_Y_OP && VIM_LAYER_FN != VIM_LAYER_VISUAL && VIM_LAYER_FN != VIM_LAYER_VLINE && VIM_LAYER_FN != VIM_LAYER_MOUSE && VIM_LAYER_FN != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_WIN_BASE != VIM_LAYER_WIN_FN && VIM_LAYER_WIN_BASE != VIM_LAYER_SIDE && VIM_LAYER_WIN_BASE != VIM_LAYER_NORMAL && VIM_LAYER_WIN_BASE != VIM_LAYER_D_OP && VIM_LAYER_WIN_BASE != VIM_LAYER_C_OP && VIM_LAYER_WIN_BASE != VIM_LAYER_Y_OP && VIM_LAYER_WIN_BASE != VIM_LAYER_VISUAL && VIM_LAYER_WIN_BASE != VIM_LAYER_VLINE && VIM_LAYER_WIN_BASE != VIM_LAYER_MOUSE && VIM_LAYER_WIN_BASE != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_WIN_FN != VIM_LAYER_SIDE && VIM_LAYER_WIN_FN != VIM_LAYER_NORMAL && VIM_LAYER_WIN_FN != VIM_LAYER_D_OP && VIM_LAYER_WIN_FN != VIM_LAYER_C_OP && VIM_LAYER_WIN_FN != VIM_LAYER_Y_OP && VIM_LAYER_WIN_FN != VIM_LAYER_VISUAL && VIM_LAYER_WIN_FN != VIM_LAYER_VLINE && VIM_LAYER_WIN_FN != VIM_LAYER_MOUSE && VIM_LAYER_WIN_FN != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_SIDE != VIM_LAYER_NORMAL && VIM_LAYER_SIDE != VIM_LAYER_D_OP && VIM_LAYER_SIDE != VIM_LAYER_C_OP && VIM_LAYER_SIDE != VIM_LAYER_Y_OP && VIM_LAYER_SIDE != VIM_LAYER_VISUAL && VIM_LAYER_SIDE != VIM_LAYER_VLINE && VIM_LAYER_SIDE != VIM_LAYER_MOUSE && VIM_LAYER_SIDE != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_NORMAL != VIM_LAYER_D_OP && VIM_LAYER_NORMAL != VIM_LAYER_C_OP && VIM_LAYER_NORMAL != VIM_LAYER_Y_OP && VIM_LAYER_NORMAL != VIM_LAYER_VISUAL && VIM_LAYER_NORMAL != VIM_LAYER_VLINE && VIM_LAYER_NORMAL != VIM_LAYER_MOUSE && VIM_LAYER_NORMAL != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_D_OP != VIM_LAYER_C_OP && VIM_LAYER_D_OP != VIM_LAYER_Y_OP && VIM_LAYER_D_OP != VIM_LAYER_VISUAL && VIM_LAYER_D_OP != VIM_LAYER_VLINE && VIM_LAYER_D_OP != VIM_LAYER_MOUSE && VIM_LAYER_D_OP != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_C_OP != VIM_LAYER_Y_OP && VIM_LAYER_C_OP != VIM_LAYER_VISUAL && VIM_LAYER_C_OP != VIM_LAYER_VLINE && VIM_LAYER_C_OP != VIM_LAYER_MOUSE && VIM_LAYER_C_OP != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_Y_OP != VIM_LAYER_VISUAL && VIM_LAYER_Y_OP != VIM_LAYER_VLINE && VIM_LAYER_Y_OP != VIM_LAYER_MOUSE && VIM_LAYER_Y_OP != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_VISUAL != VIM_LAYER_VLINE && VIM_LAYER_VISUAL != VIM_LAYER_MOUSE && VIM_LAYER_VISUAL != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_VLINE != VIM_LAYER_MOUSE && VIM_LAYER_VLINE != VIM_LAYER_FUNCTION, "层号必须两两不同");
_Static_assert(VIM_LAYER_MOUSE != VIM_LAYER_FUNCTION, "层号必须两两不同");

/* ------------------------------------------------------------------------- */
/* QMK 钩子（全部转发给 vim_engine.c）                                         */
/* ------------------------------------------------------------------------- */

/* 注意：原厂 ansi.c 的 process_record_kb() 先调用本函数（ansi.c:445-448），
 * 返回 false 会短路原厂 RF/侧灯/电量/自定义键处理。引擎内会放行全部
 * QK_KB_0..QK_KB_23 原厂自定义码（D-11）。 */
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    return vim_engine_process(keycode, record);
}

/* 原厂 rgb_matrix_indicators_kb() 在 user 返回 false 时短路（ansi.c:703-713），
 * 会跳过电量数字绘制与 84 号灯置黑，因此必须始终返回 true（D-18）。 */
bool rgb_matrix_indicators_user(void) {
    return vim_engine_render();
}

void keyboard_post_init_user(void) {
    vim_engine_init();
}

layer_state_t layer_state_set_user(layer_state_t state) {
    return vim_engine_layer_state_set(state);
}
