/*
Copyright 2023 @ Nuphy <https://nuphy.com/>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.

qmk-vim-alt / NuPhy Air75 V2 16 层 keymap
------------------------------------------------------------------
0 Mac BASE（Caps -> 左 Ctrl）      1 Mac Fn（Caps 显式 KC_CAPS）
2 Win BASE（Caps -> 左 Ctrl）      3 Win Fn（Caps 显式 KC_CAPS）
4 侧灯层（原厂原样）
8 NORMAL      9 D_OP      10 C_OP     11 Y_OP
12 VISUAL     13 VLINE    14 MOUSE    15 FUNCTION
------------------------------------------------------------------
LAYOUT_ansi_84 顺序（84 键）：
行0 16：Esc F1..F12 Print Ins Del
行1 15：` 1..9 0 - = Bksp PgUp
行2 15：Tab Q W E R T Y U I O P [ ] \ PgDn
行3 14：Caps A S D F G H J K L ; ' Enter Home
行4 14：LShift Z X C V B N M , . / RShift ↑ End
行5 10：LCtrl Opt/Win Cmd/Alt Space Cmd/RAlt Fn RCtrl ← ↓ →
*/
#include QMK_KEYBOARD_H

#include "vim.h"

/* 便于阅读的缩写（QMK 已定义，这里再确认语义） */
#define _______ KC_TRNS /* 透明：交给下一层 */
#define XXXXXXX KC_NO   /* 空：显式吞掉 */

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

/* ============================ 层 0：Mac BASE ============================
 * 原厂 default 层 0，唯一改动：Caps(3,0) -> KC_LCTL（规格 §2.1.3）
 */
[VIM_LAYER_BASE_MAC] = LAYOUT_ansi_84(
    KC_ESC,     KC_BRID,    KC_BRIU,    MAC_TASK,   MAC_SEARCH, MAC_VOICE,  MAC_DND,    KC_MPRV,    KC_MPLY,    KC_MNXT,    KC_MUTE,    KC_VOLD,    KC_VOLU,    MAC_PRTA,   KC_INS,     KC_DEL,
    KC_GRV,     KC_1,       KC_2,       KC_3,       KC_4,       KC_5,       KC_6,       KC_7,       KC_8,       KC_9,       KC_0,       KC_MINS,    KC_EQL,                 KC_BSPC,    KC_PGUP,
    KC_TAB,     KC_Q,       KC_W,       KC_E,       KC_R,       KC_T,       KC_Y,       KC_U,       KC_I,       KC_O,       KC_P,       KC_LBRC,    KC_RBRC,                KC_BSLS,    KC_PGDN,
    KC_LCTL,    KC_A,       KC_S,       KC_D,       KC_F,       KC_G,       KC_H,       KC_J,       KC_K,       KC_L,       KC_SCLN,    KC_QUOT,                            KC_ENT,     KC_HOME,
    KC_LSFT,                KC_Z,       KC_X,       KC_C,       KC_V,       KC_B,       KC_N,       KC_M,       KC_COMM,    KC_DOT,     KC_SLSH,                KC_RSFT,    KC_UP,      KC_END,
    KC_LCTL,    KC_LALT,    KC_LGUI,                                        KC_SPC,                             KC_RGUI,    MO(VIM_LAYER_FN_MAC), KC_RCTL,          KC_LEFT,    KC_DOWN,    KC_RGHT),

/* ============================ 层 1：Mac Fn ============================
 * 原厂 default 层 1，唯一改动：Caps(3,0) 显式 KC_CAPS（承接报告 D-04）
 */
[VIM_LAYER_FN_MAC] = LAYOUT_ansi_84(
    _______,    KC_F1,      KC_F2,      KC_F3,      KC_F4,      KC_F5,      KC_F6,      KC_F7,      KC_F8,      KC_F9,      KC_F10,     KC_F11,     KC_F12,     MAC_PRT,    _______,    _______,
    _______,    LNK_BLE1,   LNK_BLE2,   LNK_BLE3,   LNK_RF,     _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                _______,    _______,
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    DEV_RESET,  SLEEP_MODE,             BAT_SHOW,   _______,
    KC_CAPS,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                            _______,    _______,
    _______,                _______,    _______,    RGB_TEST,   _______,    BAT_NUM,    _______,    MO(VIM_LAYER_SIDE), RGB_SPD, RGB_SPI,  _______,                _______,    RGB_VAI,    _______,
    _______,    _______,    _______,                                        _______,                            _______,    MO(VIM_LAYER_FN_MAC), _______,          RGB_MOD,    RGB_VAD,    RGB_HUI),

/* ============================ 层 2：Win BASE ============================
 * 原厂 default 层 2，唯一改动：Caps(3,0) -> KC_LCTL
 */
[VIM_LAYER_BASE_WIN] = LAYOUT_ansi_84(
    KC_ESC,     KC_F1,      KC_F2,      KC_F3,      KC_F4,      KC_F5,      KC_F6,      KC_F7,      KC_F8,      KC_F9,      KC_F10,     KC_F11,     KC_F12,     KC_PSCR,    KC_INS,     KC_DEL,
    KC_GRV,     KC_1,       KC_2,       KC_3,       KC_4,       KC_5,       KC_6,       KC_7,       KC_8,       KC_9,       KC_0,       KC_MINS,    KC_EQL,                 KC_BSPC,    KC_PGUP,
    KC_TAB,     KC_Q,       KC_W,       KC_E,       KC_R,       KC_T,       KC_Y,       KC_U,       KC_I,       KC_O,       KC_P,       KC_LBRC,    KC_RBRC,                KC_BSLS,    KC_PGDN,
    KC_LCTL,    KC_A,       KC_S,       KC_D,       KC_F,       KC_G,       KC_H,       KC_J,       KC_K,       KC_L,       KC_SCLN,    KC_QUOT,                            KC_ENT,     KC_HOME,
    KC_LSFT,                KC_Z,       KC_X,       KC_C,       KC_V,       KC_B,       KC_N,       KC_M,       KC_COMM,    KC_DOT,     KC_SLSH,                KC_RSFT,    KC_UP,      KC_END,
    KC_LCTL,    KC_LGUI,    KC_LALT,                                        KC_SPC,                             KC_RALT,    MO(VIM_LAYER_FN_WIN), KC_RCTL,          KC_LEFT,    KC_DOWN,    KC_RGHT),

/* ============================ 层 3：Win Fn ============================
 * 原厂 default 层 3，唯一改动：Caps(3,0) 显式 KC_CAPS
 */
[VIM_LAYER_FN_WIN] = LAYOUT_ansi_84(
    _______,    KC_BRID,    KC_BRIU,    _______,    _______,    _______,    _______,    KC_MPRV,    KC_MPLY,    KC_MNXT,    KC_MUTE,    KC_VOLD,    KC_VOLU,    _______,    _______,    _______,
    _______,    LNK_BLE1,   LNK_BLE2,   LNK_BLE3,   LNK_RF,     _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                _______,    _______,
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    DEV_RESET,  SLEEP_MODE,             BAT_SHOW,   _______,
    KC_CAPS,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                            _______,    _______,
    _______,                _______,    _______,    RGB_TEST,   _______,    BAT_NUM,    _______,    MO(VIM_LAYER_SIDE), RGB_SPD, RGB_SPI,  _______,                _______,    RGB_VAI,    _______,
    _______,    _______,    _______,                                        _______,                            _______,    MO(VIM_LAYER_FN_WIN), _______,          RGB_MOD,    RGB_VAD,    RGB_HUI),

/* ============================ 层 4：侧灯层（原厂原样） ============================ */
[VIM_LAYER_SIDE] = LAYOUT_ansi_84(
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                _______,    _______,
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                _______,    _______,
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                            _______,    _______,
    _______,                _______,    _______,    _______,    _______,    _______,    _______,    _______,    SIDE_SPD,   SIDE_SPI,   _______,                _______,    SIDE_VAI,   _______,
    _______,    _______,    _______,                                        _______,                            _______,    MO(VIM_LAYER_SIDE), _______,             SIDE_MOD,   SIDE_VAD,   SIDE_HUI),

/* ============================ 层 5-7：空闲（VIA 可编辑区） ============================
 * 规格 §1.2.1：0-7 = 原厂 + VIA（5-7 空闲）；Vim 层 8-15 为静态层。
 * 裁决 X-05：空层统一全 KC_NO（不用 KC_TRNS，避免意外透传到下层）。
 */
[5] = LAYOUT_ansi_84(
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                            XXXXXXX,    XXXXXXX,
    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,                                        XXXXXXX,                            XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX),
[6] = LAYOUT_ansi_84(
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                            XXXXXXX,    XXXXXXX,
    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,                                        XXXXXXX,                            XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX),
[7] = LAYOUT_ansi_84(
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                            XXXXXXX,    XXXXXXX,
    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,                                        XXXXXXX,                            XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX),

/* ============================ 层 8：NORMAL ============================
 * 规格 §2.2：
 *  - 1-9 计数、0 行首、- 上一行行首、Shift+= 下一行行首
 *  - i/a/o、p、u、s、x、d/c/y、g、. , /、Bksp/Space/方向
 *  - 其它字母/符号写字面值：无修饰时 glue 吞掉；Ctrl/Alt/GUI 时按 BASE 值透传
 *    （规格 §2.2.3 / §2.2.4；不能写 KC_NO，否则 Ctrl+字母 无法透传）
 *  - F 行/编辑键/Tab/Enter 透传；修饰位、右 Alt 位透传
 */
[VIM_LAYER_NORMAL] = LAYOUT_ansi_84(
    VIM_ESC,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,
    KC_GRV,     KC_1,       KC_2,       KC_3,       KC_4,       KC_5,       KC_6,       KC_7,       KC_8,       KC_9,       KC_0,       KC_MINS,    KC_EQL,                 KC_BSPC,    _______,
    _______,    KC_Q,       KC_W,       KC_E,       KC_R,       KC_T,       KC_Y,       KC_U,       KC_I,       KC_O,       KC_P,       KC_LBRC,    KC_RBRC,                KC_BSLS,    _______,
    _______,    KC_A,       KC_S,       KC_D,       KC_F,       KC_G,       KC_LEFT,    KC_DOWN,    KC_UP,      KC_RGHT,    KC_SCLN,    KC_QUOT,                            _______,    _______,
    _______,                KC_Z,       KC_X,       KC_C,       KC_V,       KC_B,       KC_N,       KC_M,       KC_COMM,    KC_DOT,     KC_SLSH,                _______,    KC_UP,      _______,
    _______,    _______,    _______,                                        KC_SPC,                             _______,    VIM_FN,     _______,                KC_LEFT,    KC_DOWN,    KC_RGHT),

/* ============================ 层 9：D_OP ============================
 * 目标：w/b/e（字母）、j/k/h/l（方向键，归一化）、0、$（4+Shift）、
 *       G（g+Shift）/gg（g 两次）、自叠 d
 * 其余：透传标记码 VIM_PASS（重识别回 NORMAL）；修饰位透传
 */
[VIM_LAYER_D_OP] = LAYOUT_ansi_84(
    VIM_ESC,    VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,
    VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_4,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_0,       VIM_PASS,   VIM_PASS,               VIM_PASS,   VIM_PASS,
    VIM_PASS,   VIM_PASS,   KC_W,       KC_E,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,               VIM_PASS,   VIM_PASS,
    _______,    VIM_PASS,   VIM_PASS,   KC_D,       VIM_PASS,   KC_G,       KC_LEFT,    KC_DOWN,    KC_UP,      KC_RGHT,    VIM_PASS,   VIM_PASS,                           VIM_PASS,   VIM_PASS,
    _______,                VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_B,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,               _______,    KC_UP,      VIM_PASS,
    _______,    _______,    _______,                                        VIM_PASS,                           _______,    VIM_PASS,   _______,                KC_LEFT,    KC_DOWN,    KC_RGHT),

/* ============================ 层 10：C_OP ============================
 * 自叠位 (4,4) = c（cc）
 */
[VIM_LAYER_C_OP] = LAYOUT_ansi_84(
    VIM_ESC,    VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,
    VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_4,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_0,       VIM_PASS,   VIM_PASS,               VIM_PASS,   VIM_PASS,
    VIM_PASS,   VIM_PASS,   KC_W,       KC_E,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,               VIM_PASS,   VIM_PASS,
    _______,    VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_G,       KC_LEFT,    KC_DOWN,    KC_UP,      KC_RGHT,    VIM_PASS,   VIM_PASS,                           VIM_PASS,   VIM_PASS,
    _______,                VIM_PASS,   VIM_PASS,   KC_C,       VIM_PASS,   KC_B,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,               _______,    KC_UP,      VIM_PASS,
    _______,    _______,    _______,                                        VIM_PASS,                           _______,    VIM_PASS,   _______,                KC_LEFT,    KC_DOWN,    KC_RGHT),

/* ============================ 层 11：Y_OP ============================
 * 自叠位 (2,6) = y（yy）
 */
[VIM_LAYER_Y_OP] = LAYOUT_ansi_84(
    VIM_ESC,    VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,
    VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_4,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_0,       VIM_PASS,   VIM_PASS,               VIM_PASS,   VIM_PASS,
    VIM_PASS,   VIM_PASS,   KC_W,       KC_E,       VIM_PASS,   VIM_PASS,   KC_Y,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,               VIM_PASS,   VIM_PASS,
    _______,    VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_G,       KC_LEFT,    KC_DOWN,    KC_UP,      KC_RGHT,    VIM_PASS,   VIM_PASS,                           VIM_PASS,   VIM_PASS,
    _______,                VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   KC_B,       VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,   VIM_PASS,               _______,    KC_UP,      VIM_PASS,
    _______,    _______,    _______,                                        VIM_PASS,                           _______,    VIM_PASS,   _______,                KC_LEFT,    KC_DOWN,    KC_RGHT),

/* ============================ 层 12：VISUAL（字符选） ============================
 * 规格 §2.3：h/j/k/l 扩选、w/e/b 词扩选、0/$/^/G/gg、1-9 计数、
 * d/x/y/c/s/p 终结、V 切 VLINE、Esc 退选区；其余吞掉
 */
[VIM_LAYER_VISUAL] = LAYOUT_ansi_84(
    VIM_ESC,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    KC_1,       KC_2,       KC_3,       KC_4,       KC_5,       KC_6,       KC_7,       KC_8,       KC_9,       KC_0,       XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    KC_W,       KC_E,       XXXXXXX,    XXXXXXX,    KC_Y,       XXXXXXX,    XXXXXXX,    XXXXXXX,    KC_P,       XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    _______,    XXXXXXX,    KC_S,       KC_D,       XXXXXXX,    KC_G,       KC_LEFT,    KC_DOWN,    KC_UP,      KC_RGHT,    XXXXXXX,    XXXXXXX,                            XXXXXXX,    XXXXXXX,
    _______,                XXXXXXX,    KC_X,       KC_C,       KC_V,       KC_B,       XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                _______,    _______,    _______,
    _______,    _______,    _______,                                        XXXXXXX,                            _______,    VIM_FN,     _______,                _______,    _______,    _______),

/* ============================ 层 13：VLINE（行选） ============================
 * 规格 §2.4：j/k 整行扩选、w/e/b 整行、gg/G；h/l/0/^/$ 无操作（吞并丢 count）
 */
[VIM_LAYER_VLINE] = LAYOUT_ansi_84(
    VIM_ESC,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    KC_1,       KC_2,       KC_3,       KC_4,       KC_5,       KC_6,       KC_7,       KC_8,       KC_9,       KC_0,       XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    KC_W,       KC_E,       XXXXXXX,    XXXXXXX,    KC_Y,       XXXXXXX,    XXXXXXX,    XXXXXXX,    KC_P,       XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    _______,    XXXXXXX,    KC_S,       KC_D,       XXXXXXX,    KC_G,       KC_H,       KC_J,       KC_K,       KC_L,       XXXXXXX,    XXXXXXX,                            XXXXXXX,    XXXXXXX,
    _______,                XXXXXXX,    KC_X,       KC_C,       KC_V,       KC_B,       XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                _______,    _______,    _______,
    _______,    _______,    _______,                                        XXXXXXX,                            _______,    VIM_FN,     _______,                _______,    _______,    _______),

/* ============================ 层 14：MOUSE ============================
 * h/j/k/l 指针；Shift+J/K 滚轮；Space 左键按住；Enter 右键；
 * 方向键 KC_TRNS（glue 按物理位置查 BASE 解析）；其余 KC_TRNS 供退出重识别
 */
[VIM_LAYER_MOUSE] = LAYOUT_ansi_84(
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                _______,    _______,
    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                _______,    _______,
    _______,    _______,    _______,    _______,    _______,    _______,    MS_LEFT,    MS_DOWN,    MS_UP,      MS_RGHT,    _______,    _______,                            MS_BTN2,    _______,
    _______,                _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,    _______,                _______,    _______,    _______,
    _______,    _______,    _______,                                        MS_BTN1,                            _______,    VIM_FN,     _______,                _______,    _______,    _______),

/* ============================ 层 15：FUNCTION（右 Alt 按住） ============================
 * 规格 §3.3：V 开关、1-0 F1-F10、-/= F11/F12、M 鼠标、方向键音量/亮度、
 * Space 电量、Q/W/R/T 蓝牙/2.4G；其余全部显式 KC_NO
 */
[VIM_LAYER_FUNCTION] = LAYOUT_ansi_84(
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,
    XXXXXXX,    KC_F1,      KC_F2,      KC_F3,      KC_F4,      KC_F5,      KC_F6,      KC_F7,      KC_F8,      KC_F9,      KC_F10,     KC_F11,     KC_F12,                 XXXXXXX,    XXXXXXX,
    XXXXXXX,    LNK_BLE1,   LNK_BLE2,   XXXXXXX,    LNK_BLE3,   LNK_RF,     XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                XXXXXXX,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,    XXXXXXX,                            XXXXXXX,    XXXXXXX,
    XXXXXXX,                XXXXXXX,    XXXXXXX,    XXXXXXX,    VIM_TOGGLE, XXXXXXX,    XXXXXXX,    VIM_MOUSE_ENTER, XXXXXXX, XXXXXXX,  XXXXXXX,                XXXXXXX,    KC_BRIU,    XXXXXXX,
    XXXXXXX,    XXXXXXX,    XXXXXXX,                                        BAT_SHOW,                           XXXXXXX,    XXXXXXX,    XXXXXXX,                KC_VOLD,    KC_BRID,    KC_VOLU),
};


/* =====================================================================
 * QMK 钩子接线
 * ---------------------------------------------------------------------
 * 原厂 ansi.c 的顺序（承接报告 H42/H43）：
 *   process_record_kb()  先调 process_record_user()，返回 false 即短路；
 *   rgb_matrix_indicators_kb() 先调 rgb_matrix_indicators_user()，
 *   user 返回 false 会跳过电量数字与 84 号灯置黑（D-18）。
 * ===================================================================== */

/* 主机测试 stub 可能未声明；显式声明对固件/测试均兼容 */
extern void rgb_matrix_enable_noeeprom(void);

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    /* 承接报告 §11.2：开机背光默认关闭；原厂 Fn 层 RGB 键按下时若背光关闭，
     * 先重新启用，保证 Fn+方向键的背光调节仍可用（原厂键位/行为不变）。 */
    if (record->event.pressed && !rgb_matrix_is_enabled()) {
        switch (keycode) {
            case RGB_TOG: case RGB_MOD: case RGB_RMOD:
            case RGB_HUI: case RGB_HUD: case RGB_SAI: case RGB_SAD:
            case RGB_VAI: case RGB_VAD: case RGB_SPI: case RGB_SPD:
                rgb_matrix_enable_noeeprom();
                break;
            default: break;
        }
    }
    return vim_process_record(keycode, record);
}

/* 原厂 rgb_matrix_indicators_kb() 在 user 返回 false 时会短路，
 * 跳过电量数字绘制与 84 号灯置黑，因此这里必须恒返回 true（承接报告 D-18）。 */
bool rgb_matrix_indicators_user(void) {
    vim_lights_render();
    return true;
}

/* 侧灯/灯条：在原厂 side_led_show 之后（user housekeeping）写入状态色；
 * 未连接时函数内部直接返回，保持原厂链路指示。 */
void housekeeping_task_user(void) {
    vim_lights_render_side();
}

/* 层切换钩子：外部 TO()/VIA 切层时兜底清未完成命令；
 * Fn 临时切换与右 Alt 的 FUNCTION(15) 叠加由 vim_core 自行排除（规格 §1.4.1 / §3.5）。 */
layer_state_t layer_state_set_user(layer_state_t state) {
    return vim_layer_state_set(state);
}

/* 主机测试 stub 未声明该 RGB API；显式声明对固件/测试均兼容 */
extern void rgb_matrix_disable_noeeprom(void);

void keyboard_post_init_user(void) {
    vim_init();
    /* 2026-12-05 用户裁决 A：开机默认关闭键灯背光（用户仍可用原厂 RGB 键手动开）；
     * Vim 状态灯只走左侧侧灯，不再占用主灯。 */
    rgb_matrix_disable_noeeprom();
}

void matrix_scan_user(void) {
    vim_matrix_task();
}
