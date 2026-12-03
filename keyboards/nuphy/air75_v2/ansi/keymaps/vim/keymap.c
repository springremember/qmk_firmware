/*
Copyright 2023 @ NuPhy <https://nuphy.com/>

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
*/

/* Air75 V2 · qmk-vim-fn 32 层静态键图（README §2.0.0 / 承接报告 A.1）
 *
 *   0   BASE (Mac)          1   FN (Mac)
 *   2/3 Win BASE/FN         4   原厂侧灯层      5-15 预留空层
 *   16  NORMAL              17  NORMAL_SHIFT_L  18  NORMAL_SHIFT_R
 *   19  NORMAL_CTRL         20  G_NORMAL        21  D_OP
 *   22  C_OP                23  Y_OP            24  INDENT
 *   25  VISUAL              26  VISUAL_SHIFT    27  G_VISUAL
 *   28  VLINE               29  VLINE_SHIFT     30  G_VLINE
 *   31  MOUSE
 *
 * 生成器：tools/gen_keymap.py（本文件由它产出，位置常量与 84 键顺序一一对应）。
 */
#include QMK_KEYBOARD_H
#include "qmk-vim-fn/qmk/vim_keymap_common.h"

/* README §2.0.0：32 层必须真的可寻址。 */
_Static_assert(sizeof(layer_state_t) == 4,
               "LAYER_STATE_32BIT must make layer_state_t 32-bit");
_Static_assert(MAX_LAYER == 32, "32-layer keymap requires MAX_LAYER == 32");

const uint16_t PROGMEM keymaps[32][MATRIX_ROWS][MATRIX_COLS] = {

[0] = LAYOUT_ansi_84(
	KC_ESC, KC_BRID, KC_BRIU, MAC_TASK, MAC_SEARCH, MAC_VOICE, MAC_DND, KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU, MAC_PRTA, KC_INS, KC_DEL,
	KC_GRV, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_PGUP,
	KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_PGDN,
	KC_LCTL, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_ENT, KC_HOME,
	KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_END,
	KC_LCTL, KC_LALT, KC_LGUI, KC_SPC, VIM_MOUSE, MO(1), KC_RCTL, KC_LEFT, KC_DOWN, KC_RGHT
),

[1] = LAYOUT_ansi_84(
	_______, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, MAC_PRT, _______, _______,
	_______, LNK_BLE1, LNK_BLE2, LNK_BLE3, LNK_RF, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
	_______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, DEV_RESET, SLEEP_MODE, BAT_SHOW, _______,
	VIM_TOGGLE, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
	_______, _______, _______, RGB_TEST, _______, BAT_NUM, _______, MO(4), RGB_SPD, RGB_SPI, _______, _______, KC_BRIU, _______,
	_______, _______, _______, _______, _______, MO(1), _______, KC_VOLD, KC_BRID, KC_VOLU
),

[2] = LAYOUT_ansi_84(
	KC_ESC, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, KC_PSCR, KC_INS, KC_DEL,
	KC_GRV, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_PGUP,
	KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_PGDN,
	KC_LCTL, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_ENT, KC_HOME,
	KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_END,
	KC_LCTL, KC_LGUI, KC_LALT, KC_SPC, VIM_MOUSE, MO(3), KC_RCTL, KC_LEFT, KC_DOWN, KC_RGHT
),

[3] = LAYOUT_ansi_84(
	_______, KC_BRID, KC_BRIU, _______, _______, _______, _______, KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU, _______, _______, _______,
	_______, LNK_BLE1, LNK_BLE2, LNK_BLE3, LNK_RF, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
	_______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, DEV_RESET, SLEEP_MODE, BAT_SHOW, _______,
	VIM_TOGGLE, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
	_______, _______, _______, RGB_TEST, _______, BAT_NUM, _______, MO(4), RGB_SPD, RGB_SPI, _______, _______, RGB_VAI, _______,
	_______, _______, _______, _______, _______, MO(3), _______, RGB_MOD, RGB_VAD, RGB_HUI
),

[4] = LAYOUT_ansi_84(
	_______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
	_______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
	_______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
	_______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
	_______, _______, _______, _______, _______, _______, _______, _______, SIDE_SPD, SIDE_SPI, _______, _______, SIDE_VAI, _______,
	_______, _______, _______, _______, _______, MO(4), _______, SIDE_MOD, SIDE_VAD, SIDE_HUI
),

[5] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[6] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[7] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[8] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[9] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[10] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[11] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[12] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[13] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[14] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[15] = LAYOUT_ansi_84(
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
),

[16] = LAYOUT_ansi_84(
	VIM_ESC, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_NO, VIM_1, VIM_2, VIM_3, VIM_4, VIM_5, VIM_6, VIM_7, VIM_8, VIM_9, VIM_0, VIMK_UP_HOME, KC_NO, KC_LEFT, KC_TRNS,
	KC_TRNS, KC_NO, VIM_W, VIM_E, KC_NO, KC_NO, TO(23), VIM_U, VIM_I, VIM_O, VIM_P, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, VIM_A, VIM_S, TO(21), KC_NO, TO(20), KC_LEFT, KC_DOWN, KC_UP, KC_RGHT, KC_NO, KC_NO, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_NO, VIM_X, TO(22), VIM_V, VIM_B, KC_NO, KC_NO, KC_NO, KC_NO, VIMK_FIND, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_RGHT, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS
),

[17] = LAYOUT_ansi_84(
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_NO, KC_NO, KC_NO, KC_NO, VIM_DOLLAR, KC_NO, VIM_CARET, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, VIM_DOWN_HOME, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_NO, VIM_W_UPPER, VIM_E_UPPER, KC_NO, KC_NO, VIM_Y_UPPER, KC_NO, VIM_I_UPPER, VIM_O_UPPER, VIM_P_UPPER, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, VIM_A_UPPER, VIM_S_UPPER, VIM_D_UPPER, KC_NO, VIM_G_UPPER, KC_NO, VIM_J_UPPER, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_NO, VIM_X_UPPER, VIM_C_UPPER, VIM_VLINE, VIM_B_UPPER, KC_NO, KC_NO, VIM_INDENT_LT, VIM_INDENT_GT, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS
),

[18] = LAYOUT_ansi_84(
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_NO, KC_NO, KC_NO, KC_NO, VIM_DOLLAR, KC_NO, VIM_CARET, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, VIM_DOWN_HOME, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_NO, VIM_W_UPPER, VIM_E_UPPER, KC_NO, KC_NO, VIM_Y_UPPER, KC_NO, VIM_I_UPPER, VIM_O_UPPER, VIM_P_UPPER, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, VIM_A_UPPER, VIM_S_UPPER, VIM_D_UPPER, KC_NO, VIM_G_UPPER, KC_NO, VIM_J_UPPER, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_NO, VIM_X_UPPER, VIM_C_UPPER, VIM_VLINE, VIM_B_UPPER, KC_NO, KC_NO, VIM_INDENT_LT, VIM_INDENT_GT, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS
),

[19] = LAYOUT_ansi_84(
	KC_TRNS, KC_BRID, KC_BRIU, MAC_TASK, MAC_SEARCH, MAC_VOICE, MAC_DND, KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU, MAC_PRTA, KC_INS, KC_DEL,
	KC_GRV, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_PGUP,
	KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_PGDN,
	KC_LCTL, KC_A, KC_S, KC_D, VIM_CTRL_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_ENT, KC_HOME,
	KC_LSFT, KC_Z, KC_X, KC_C, KC_V, VIM_CTRL_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_END,
	KC_LCTL, KC_LALT, KC_LGUI, KC_SPC, KC_TRNS, KC_TRNS, KC_RCTL, KC_LEFT, KC_DOWN, KC_RGHT
),

[20] = LAYOUT_ansi_84(
	VIM_ESC, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_GG, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU
),

[21] = LAYOUT_ansi_84(
	VIM_ESC, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, KC_NO, KC_NO, KC_NO, VIM_OP_DDOL, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, VIM_OP_D0, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_DW, VIM_OP_DE, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_DD, VIM_PASSTHRU, VIM_OP_DG_OR_GG, VIM_PASSTHRU, VIM_OP_DJ, VIM_OP_DK, VIM_OP_DL, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_DB, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU
),

[22] = LAYOUT_ansi_84(
	VIM_ESC, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, KC_NO, KC_NO, KC_NO, VIM_OP_CDOL, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, VIM_OP_C0, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_CW, VIM_OP_CE, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_CG_OR_GG, VIM_PASSTHRU, VIM_OP_CJ, VIM_OP_CK, VIM_OP_CL, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_CC, VIM_PASSTHRU, VIM_OP_CB, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU
),

[23] = LAYOUT_ansi_84(
	VIM_ESC, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, KC_NO, KC_NO, KC_NO, VIM_OP_YDOL, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, VIM_OP_Y0, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_YW, VIM_OP_YE, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_YY, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_YG_OR_GG, VIM_PASSTHRU, VIM_OP_YJ, VIM_OP_YK, VIM_OP_YL, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_YB, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU
),

[24] = LAYOUT_ansi_84(
	VIM_ESC, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_IND_W, VIM_OP_IND_E, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_IND_J, VIM_OP_IND_K, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_IND_B, VIM_PASSTHRU, VIM_PASSTHRU, VIM_OP_LT, VIM_OP_GT, VIM_PASSTHRU, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU
),

[25] = LAYOUT_ansi_84(
	VIM_ESC, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_NO, VIM_1, VIM_2, VIM_3, VIM_4, VIM_5, VIM_6, VIM_7, VIM_8, VIM_9, VIM_VIS_0, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_NO, KC_NO, VIM_VIS_W, VIM_VIS_E, KC_NO, KC_NO, VIM_VIS_Y, KC_NO, KC_NO, KC_NO, VIM_VIS_P, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, KC_NO, VIM_VIS_S, VIM_VIS_D, KC_NO, TO(27), VIM_VIS_H, VIM_VIS_J, VIM_VIS_K, VIM_VIS_L, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, KC_NO, VIM_VIS_X, VIM_VIS_C, KC_NO, VIM_VIS_B, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS, VIM_VIS_K, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS, VIM_VIS_H, VIM_VIS_J, VIM_VIS_L
),

[26] = LAYOUT_ansi_84(
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_NO, KC_NO, KC_NO, KC_NO, VIM_VIS_DOL, KC_NO, VIM_VIS_CARET, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, VIM_VIS_Y, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, KC_NO, KC_NO, VIM_D_UPPER, KC_NO, VIM_VIS_G, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, KC_NO, KC_NO, VIM_C_UPPER, TO(28), KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS
),

[27] = LAYOUT_ansi_84(
	VIM_ESC, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_VIS_GG, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU
),

[28] = LAYOUT_ansi_84(
	VIM_ESC, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_NO, VIM_1, VIM_2, VIM_3, VIM_4, VIM_5, VIM_6, VIM_7, VIM_8, VIM_9, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_NO, KC_NO, VIM_VIS_J, VIM_VIS_J, KC_NO, KC_NO, VIM_VIS_Y, KC_NO, KC_NO, KC_NO, VIM_VIS_P, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, KC_NO, VIM_VIS_S, VIM_VIS_D, KC_NO, TO(30), KC_NO, VIM_VIS_J, VIM_VIS_K, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, KC_NO, VIM_VIS_X, VIM_VIS_C, TO(25), VIM_VIS_K, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS, VIM_VIS_K, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS, KC_NO, VIM_VIS_J, KC_NO
),

[29] = LAYOUT_ansi_84(
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_NO, KC_NO, KC_NO, KC_NO, VIM_VIS_DOL, KC_NO, VIM_VIS_CARET, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, VIM_VIS_Y, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, KC_NO, KC_NO, VIM_D_UPPER, KC_NO, VIM_VIS_G, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS,
	KC_TRNS, KC_NO, KC_NO, VIM_C_UPPER, TO(25), KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_TRNS, KC_NO, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_NO, KC_TRNS, KC_TRNS, KC_TRNS, KC_NO, KC_NO, KC_NO
),

[30] = LAYOUT_ansi_84(
	VIM_ESC, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_VIS_GG, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU,
	KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, KC_TRNS, KC_TRNS, KC_TRNS, VIM_PASSTHRU, VIM_PASSTHRU, VIM_PASSTHRU
),

[31] = LAYOUT_ansi_84(
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, MS_LEFT, MS_DOWN, MS_UP, MS_RGHT, KC_TRNS, KC_TRNS, MS_BTN2, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, MS_WHLU, KC_TRNS,
	KC_TRNS, KC_TRNS, KC_TRNS, MS_BTN1, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, MS_WHLD, KC_TRNS
),

};

/* ===== qmk-vim-fn integration ===== */
#ifdef __arm__
extern DEV_INFO_STRUCT dev_info;
#endif

static bool vim_is_mac(void) {
    /* 层已经归一化为 Mac 0/1（承接报告 A.3），但鼠标入口长按的修饰键要按
     * **实际拨档**选择：Win -> RAlt，Mac -> RCmd（N-06 / README §三.1）。
     * ansi.c 的 dial_sw_scan 会在拨档变化时更新 dev_info.sys_sw_state。
     * 主机测试夹具没有 ansi.c 的拨档状态，固定按 Mac 档（与 32 层归一化一致）。 */
#ifdef __arm__
    return dev_info.sys_sw_state == SYS_SW_MAC;
#else
    return true;
#endif
}

/* U-24：物理拨到 Win 时原厂自定义键也必须走 Mac 行为。MAC_PRTA 是唯一按
 * sys_sw_state 分支的键，这里用强符号覆盖共享层的 weak 钩子，始终发
 * GUI+Shift+4（Mac 截图），避免 ansi.c 走 GUI+Shift+S。 */
bool vim_factory_mac_key(uint16_t keycode, keyrecord_t *record) {
    if (keycode != MAC_PRTA) return false;
    if (record->event.pressed) {
        register_code(KC_LGUI);
        register_code(KC_LSFT);
        register_code(KC_4);
        wait_ms(50);
        unregister_code(KC_4);
        unregister_code(KC_LSFT);
        unregister_code(KC_LGUI);
    }
    return true;
}

static bool vim_link_ok(void) {
    /* 无线链路栅栏：Air75 的 6KRO 报告在 RF 上可用；无额外限制。 */
    return true;
}

static const vim_cfg_t g_vim_cfg = {
    .base_layer                = 0,
    .fn_layer                  = 1,
    .win_base_layer            = 2,
    .win_fn_layer              = 3,
    .side_light_layer          = 4,
    .normal_layer              = 16,
    .normal_shift_l_layer      = 17,
    .normal_shift_r_layer      = 18,
    .normal_ctrl_layer         = 19,
    .g_normal                  = 20,
    .delete_op_layer           = 21,
    .change_op_layer           = 22,
    .yank_op_layer             = 23,
    .indent_layer              = 24,
    .visual_layer              = 25,
    .visual_shift_layer        = 26,
    .g_visual                  = 27,
    .visual_line_layer         = 28,
    .visual_line_shift_layer   = 29,
    .g_vline                   = 30,
    .mouse_layer               = 31,
    .shift_layer               = 17, /* compatibility alias */
    .ctrl_layer                = 19, /* compatibility alias */
    .trigger_kc                = VIM_MOUSE,
    .mod_win                   = KC_RALT,
    .mod_mac                   = KC_RGUI,
    .is_mac                    = vim_is_mac,
    .link_ok                   = vim_link_ok,
    .hold_ms                   = 200,
    .shift_esc_enable          = true,
    .led_index                 = 0,
    .insert_flash_color        = 0xFF8000,
    .hook_pre                  = NULL,
    .hook_post_myfn            = NULL,
    .myfn_declared             = NULL,
    .myfn                      = NULL,
    .vim_set_enabled           = NULL,
    .shortcuts                 = vim_default_shortcuts,
};

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    return vim_pipeline_process(keycode, record, &g_vim_cfg);
}

void matrix_scan_user(void) {
    vim_keymap_common_task(timer_read32());
}

void keyboard_post_init_user(void) {
    vim_keymap_common_init();
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    /* 不要用 rgb_matrix_sethsv_noeeprom(0,0,0) 关全局 value（承接报告 §2.5.1）；
     * rgb_matrix_indicators_user() 的 set_color_all(0,0,0) 已清屏。 */
    /* NuPhy 无线 NKRO 位图包把 mods 字节恒置 0，Ctrl 组合会丢修饰；
     * 强制 6KRO，走完整 8 字节报告（README §5.2 / 承接报告 A.3）。 */
    keymap_config.nkro = 0;
}

/* Win 档归一化：ansi.c 的 default_layer_set(1<<2)/(1<<3) 映射回 Mac 0/1。 */
layer_state_t default_layer_state_set_user(layer_state_t state) {
    if (state & ((layer_state_t)1u << 2)) {
        state &= ~((layer_state_t)1u << 2);
        state |= (layer_state_t)1u << 0;
    }
    if (state & ((layer_state_t)1u << 3)) {
        state &= ~((layer_state_t)1u << 3);
        state |= (layer_state_t)1u << 1;
    }
    return state;
}

/* 左上角（Esc，RGB index 0）为 vim 状态灯；其余 LED 熄灭。 */
bool rgb_matrix_indicators_user(void) {
    rgb_matrix_set_color_all(0, 0, 0);
    uint8_t r, g, b;
    vim_rgb_state_color(kv_vim_enabled(), kv_get_mode(), vim_rgb_pending(),
                        kv_get_mode() == KV_MODE_MOUSE, &r, &g, &b);
    (void)vim_insert_flash_color(&r, &g, &b);
    rgb_matrix_set_color(0, r, g, b);
    /* index 84 (BAT_NUM) 强制黑色；返回 true 让键盘层随后画电量数字。 */
    rgb_matrix_set_color(84, 0, 0, 0);
    return true;
}

/* 侧灯（独立 WS2812 链）：关闭彩色效果，左侧 6 颗作为 vim 状态灯。 */
extern uint8_t side_mode;
extern void side_rgb_set_color(int index, uint8_t red, uint8_t green, uint8_t blue);
extern void side_rgb_refresh(void);

static bool s_side_light_user_owned;

void housekeeping_task_user(void) {
    /* 层 4 是原厂侧灯控制层（Fn+M）。用户一旦进过该层，SIDE_* 改出的
     * side_mode / side_light / colour 必须保留，否则每 tick 的 SIDE_OFF
     * 会覆盖掉层 4 的全部可见效果（F-11）。未使用过该层时保持 SIDE_OFF，
     * 右侧 6 颗不显示原厂动画；左侧 6 颗始终由本函数末尾的 vim 状态色覆盖。 */
    if (layer_state_cmp(layer_state, 4)) s_side_light_user_owned = true;
    if (!s_side_light_user_owned) side_mode = 4; /* SIDE_OFF：关掉原厂侧灯彩色效果 */

    /* Win 档的 ansi.c 会先把 nkro 置 1；这里强制压回 6KRO。 */
    if (keymap_config.nkro) keymap_config.nkro = 0;

    uint8_t r, g, b;
    vim_rgb_state_color(kv_vim_enabled(), kv_get_mode(), vim_rgb_pending(),
                        kv_get_mode() == KV_MODE_MOUSE, &r, &g, &b);
    (void)vim_insert_flash_color(&r, &g, &b);
    uint8_t r9 = (uint16_t)r * 9 / 100;
    uint8_t g9 = (uint16_t)g * 9 / 100;
    uint8_t b9 = (uint16_t)b * 9 / 100;
    for (int i = 0; i <= 5; i++) side_rgb_set_color(i, r9, g9, b9);
    side_rgb_refresh();
}
