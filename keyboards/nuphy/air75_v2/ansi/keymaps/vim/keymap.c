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
*/

#include QMK_KEYBOARD_H
#include "qmk-vim-fn/qmk/vim_keymap_common.h"

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

// layer Mac
[0] = LAYOUT_ansi_84(
	KC_ESC, 	KC_BRID,  	KC_BRIU,  	MAC_TASK, 	MAC_SEARCH, MAC_VOICE,  MAC_DND,    KC_MPRV,  	KC_MPLY,  	KC_MNXT, 	KC_MUTE, 	KC_VOLD, 	KC_VOLU, 	MAC_PRTA,	KC_INS,		KC_DEL,
	KC_GRV, 	KC_1,   	KC_2,   	KC_3,  		KC_4,   	KC_5,   	KC_6,   	KC_7,   	KC_8,   	KC_9,  		KC_0,   	KC_MINS,	KC_EQL, 				KC_BSPC,	KC_PGUP,
	KC_TAB, 	KC_Q,   	KC_W,   	KC_E,  		KC_R,   	KC_T,   	KC_Y,   	KC_U,   	KC_I,   	KC_O,  		KC_P,   	KC_LBRC,	KC_RBRC, 				KC_BSLS,	KC_PGDN,
	LT(11, KC_LCTL),	KC_A,   	KC_S,   	KC_D,  		KC_F,   	KC_G,   	KC_H,   	KC_J,   	KC_K,   	KC_L,  		KC_SCLN,	KC_QUOT, 	 						KC_ENT,		KC_HOME,
	KC_LSFT,				KC_Z,   	KC_X,   	KC_C,  		KC_V,   	KC_B,   	KC_N,   	KC_M,   	KC_COMM,	KC_DOT,		KC_SLSH,				KC_RSFT,	KC_UP,		KC_END,
	KC_LCTL,	KC_LALT,	KC_LGUI,										KC_SPC, 							TO(7),	MO(1),   	KC_RCTL,				KC_LEFT,	KC_DOWN,    KC_RGHT),

// layer Mac Fn
[1] = LAYOUT_ansi_84(
	_______, 	KC_F1,  	KC_F2,  	KC_F3, 		KC_F4,  	KC_F5,  	KC_F6,  	KC_F7,  	KC_F8,  	KC_F9, 		KC_F10, 	KC_F11, 	KC_F12, 	MAC_PRT,	_______,	_______,
	_______, 	LNK_BLE1,  	LNK_BLE2,  	LNK_BLE3,  	LNK_RF,   	_______,   	_______,   	_______,   	_______,   	_______,  	_______,   	_______,	_______, 				_______,	_______,
	_______, 	_______,   	_______,   	_______,  	_______,   	_______,   	_______,   	_______,   	_______,   	_______,  	_______,   	DEV_RESET,	SLEEP_MODE, 			BAT_SHOW,	_______,
	VIM_TOGGLE,	_______,   	_______,   	_______,  	_______,   	_______,   	_______,	_______,   	_______,   	_______,  	_______,	_______, 	 						_______,	_______,
	_______,				_______,   	_______,   	_______,  	_______,   	_______,   	_______,	MO(4), 		RGB_SPD,	RGB_SPI,	_______,				_______,	RGB_VAI,	_______,
	_______,	_______,	_______,										_______, 							_______,	MO(1),   	_______,				RGB_MOD,	RGB_VAD,    RGB_HUI),

// layer win
[2] = LAYOUT_ansi_84(
	KC_ESC, 	KC_F1,  	KC_F2,  	KC_F3, 		KC_F4,  	KC_F5,  	KC_F6,  	KC_F7,  	KC_F8,  	KC_F9, 		KC_F10, 	KC_F11, 	KC_F12, 	KC_PSCR,	KC_INS,		KC_DEL,
	KC_GRV, 	KC_1,   	KC_2,   	KC_3,  		KC_4,   	KC_5,   	KC_6,   	KC_7,   	KC_8,   	KC_9,  		KC_0,   	KC_MINS,	KC_EQL, 				KC_BSPC,	KC_PGUP,
	KC_TAB, 	KC_Q,   	KC_W,   	KC_E,  		KC_R,   	KC_T,   	KC_Y,   	KC_U,   	KC_I,   	KC_O,  		KC_P,   	KC_LBRC,	KC_RBRC, 				KC_BSLS,	KC_PGDN,
	LT(11, KC_LCTL),	KC_A,   	KC_S,   	KC_D,  		KC_F,   	KC_G,   	KC_H,   	KC_J,   	KC_K,   	KC_L,  		KC_SCLN,	KC_QUOT, 	 						KC_ENT,		KC_HOME,
	KC_LSFT,				KC_Z,   	KC_X,   	KC_C,  		KC_V,   	KC_B,   	KC_N,   	KC_M,   	KC_COMM,	KC_DOT,		KC_SLSH,				KC_RSFT,	KC_UP,		KC_END,
	KC_LCTL,	KC_LGUI,	KC_LALT,										KC_SPC, 							TO(7),	MO(3),   	KC_RCTL,				KC_LEFT,	KC_DOWN,    KC_RGHT),

// layer win Fn
[3] = LAYOUT_ansi_84(
	_______, 	KC_BRID,   	KC_BRIU,    _______,  	_______,   	_______,   	_______,   	KC_MPRV,   	KC_MPLY,   	KC_MNXT,  	KC_MUTE, 	KC_VOLD, 	KC_VOLU,	_______,	_______,	_______,
	_______, 	LNK_BLE1,  	LNK_BLE2,  	LNK_BLE3,  	LNK_RF,   	_______,   	_______,   	_______,   	_______,   	_______,  	_______,   	_______,	_______, 				_______,	_______,
	_______, 	_______,   	_______,   	_______,  	_______,   	_______,   	_______,   	_______,   	_______,   	_______,  	_______,   	DEV_RESET,	SLEEP_MODE, 			BAT_SHOW,	_______,
	VIM_TOGGLE,	_______,   	_______,   	_______,  	_______,   	_______,   	_______,	_______,   	_______,   	_______,  	_______,	_______, 	 						_______,	_______,
	_______,				_______,   	_______,   	_______,  	_______,   	_______,   	_______,	MO(4), 		RGB_SPD,	RGB_SPI,	_______,				_______,	RGB_VAI,	_______,
	_______,	_______,	_______,										_______, 							_______,	MO(3),   	_______,				RGB_MOD,	RGB_VAD,    RGB_HUI),

// layer 4
[4] = LAYOUT_ansi_84(
	_______, 	_______,  	_______,  	_______, 	_______,  	_______,  	_______,  	_______,  	_______,  	_______, 	_______, 	_______, 	_______, 	_______,	_______,	_______,
	_______, 	_______,   	_______,   	_______,  	_______,   	_______,   	_______,   	_______,   	_______,   	_______,  	_______,   	_______,	_______, 				_______,	_______,
	_______, 	_______,   	_______,   	_______,  	_______,   	_______,   	_______,   	_______,   	_______,   	_______,  	_______,   	_______,	_______, 				_______,	_______,
	_______,	_______,   	_______,   	_______,  	_______,   	_______,   	_______,   	_______,   	_______,   	_______,  	_______,	_______, 	 						_______,	_______,
	_______,				_______,   	_______,   	_______,  	_______,   	_______,   	_______,   	_______,   	SIDE_SPD,	SIDE_SPI,	_______,				_______,	SIDE_VAI,	_______,
	_______,	_______,	_______,										_______, 							_______,	MO(4),   	_______,				SIDE_MOD,	SIDE_VAD,   SIDE_HUI),

// layer 5: vim NORMAL (design §4.19) -- h/j/k/l map to arrows, QMK owns repeat
[5] = LAYOUT_ansi_84(
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	VIM_Y,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	VIM_D,	_______,	_______,	KC_LEFT,	KC_DOWN,	KC_UP,  	KC_RGHT,	_______,	_______,	 						_______,	_______,
	LM(8, MOD_LSFT),				_______,	_______,	VIM_C,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,	_______,
	LM(10, MOD_LCTL),	_______,	_______,										_______, 							_______,	_______,	_______,				_______,	_______,    _______),
// layer 6: VISUAL (design §4.19.2) -- arrows
[6] = LAYOUT_ansi_84(
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	VIM_Y,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	VIM_D,	_______,	_______,	KC_LEFT,	KC_DOWN,	KC_UP,  	KC_RGHT,	_______,	_______,						_______,	_______,
	_______,				_______,	_______,	VIM_C,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,	_______,
	_______,	_______,	_______,							_______, 							_______,	_______,	_______,				_______,	_______,    _______),
// layer 7: MOUSE (design §4.19.2)
[7] = LAYOUT_ansi_84(
	TO(0),	TO(5),	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	KC_MS_LEFT,	KC_MS_DOWN,	KC_MS_UP,	KC_MS_RIGHT,	_______,	_______,	KC_MS_BTN2,				_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,						_______,	_______,
	_______,				_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,	_______,
	_______,	_______,	_______,							KC_MS_BTN1,							_______,	_______,	_______,				_______,	_______,    _______),
// layer 8: NORMAL_SHIFT (design §4.19.2)
[8] = LAYOUT_ansi_84(
	_______,	_______,	_______,	_______,	_______,	_______,	VIM_Y_UPPER,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,
	_______,	_______,	_______,	VIM_D_UPPER,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	VIM_Y_UPPER,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	VIM_D_UPPER,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,						_______,	_______,
	_______,				_______,	_______,	VIM_C_UPPER,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,	_______,
	_______,	_______,	_______,							_______, 							_______,	_______,	_______,				_______,	_______,    _______),
// layer 9: VISUAL_SHIFT (design §4.19.2)
[9] = LAYOUT_ansi_84(
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,						_______,	_______,
	_______,				_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,	_______,
	_______,	_______,	_______,							_______, 							_______,	_______,	_______,				_______,	_______,    _______),
// layer 10: NORMAL_CTRL (design §4.19.4)
[10] = LAYOUT_ansi_84(
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,
	_______,	_______,	_______,	_______,	VIM_CTRL_F,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	_______,	_______,	VIM_CTRL_B,	_______,	_______,	_______,	_______,	_______,	_______,	_______,				_______,	_______,
	_______,	_______,	_______,	_______,	VIM_CTRL_F,	_______,	_______,	_______,	_______,	_______,	_______,	_______,						_______,	_______,
	_______,				_______,	_______,	_______,	_______,	VIM_CTRL_B,	_______,	_______,	_______,	_______,	_______,				_______,	_______,	_______,
	_______,	_______,	_______,							_______, 							_______,	_______,	_______,				_______,	_______,    _______),
// layer 11: CAPS_HOLD (Caps 长按 -> F1-F12; Caps = LT(11, KC_LCTL) on layer 0)
[11] = LAYOUT_ansi_84(
	KC_ESC, 	KC_F1,  	KC_F2,  	KC_F3, 	KC_F4,  	KC_F5,  	KC_F6,  	KC_F7,  	KC_F8,  	KC_F9, 	KC_F10, 	KC_F11, 	KC_F12, 	_______,	_______,	_______,
	_______,	KC_F1,  	KC_F2,  	KC_F3, 	KC_F4,  	KC_F5,  	KC_F6,  	KC_F7,  	KC_F8,  	KC_F9, 	KC_F10, 	KC_F11, 	KC_F12, 			_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______, 			_______,	_______,
	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______, 					_______,	_______,
	_______,			_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,	_______,			_______,	_______,	_______,
	_______,	_______,	_______,					_______, 					_______,	_______,	_______,				_______,	_______,    _______),
};


/* ===== qmk-vim-fn integration ===== */
static const vim_cfg_t g_vim_cfg = {
    .fn_layer           = 1,
    .normal_layer       = 5,   /* design §4.19.2: vim mode layers */
    .visual_layer       = 6,
    .mouse_layer        = 7,
    .shift_layer        = 8,   /* NORMAL_SHIFT overlay (MO) */
    .ctrl_layer         = 10,  /* NORMAL_CTRL overlay (MO) */
    .trigger_kc         = QK_KB_0,
    .mod_win            = KC_RALT,
    .mod_mac            = KC_RGUI,
    .is_mac             = NULL,
    .link_ok            = NULL,
    .hold_ms            = 200,
    .shift_esc_enable   = true,
    .led_index          = 0,
    .insert_flash_color = 0xFF8000, /* Normal --Esc--> Insert 后 3s 橙（与 nut65 一致） */
    .hook_pre           = NULL,
    .hook_post_myfn     = NULL,
    .myfn_declared      = NULL,
    .myfn               = NULL,
    .vim_set_enabled    = NULL,
    .shortcuts          = vim_default_shortcuts,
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
    rgb_matrix_sethsv_noeeprom(0, 0, 0); /* 黑色 = 关背光 */
    /* D30/R1：NuPhy 的无线 NKRO 位图包把 mods 字节恒置 0
     * (rf.c: uart_bit_report_buf[0] 永不更新)，导致引擎发 Ctrl+V 时
     * 宿主收到裸 V。强制 6KRO 走完整的 8 字节报告（mods+keys 同包），
     * 代价是失去 NKRO。 */
    keymap_config.nkro = 0;
}


/* 左上角（Esc，RGB index 0）作为 vim 状态指示灯；其余 LED 全部熄灭 */
bool rgb_matrix_indicators_user(void) {
    rgb_matrix_set_color_all(0, 0, 0);
    uint8_t r, g, b;
    vim_rgb_state_color(kv_vim_enabled(), kv_get_mode(), kv_pending(),
                        kv_get_mode() == KV_MODE_MOUSE, &r, &g, &b);
    /* Normal --Esc--> Insert（3s 内）：共享层裁决并给出 cfg 提示色；0 = 不覆盖 */
    (void)vim_insert_flash_color(&r, &g, &b);
    rgb_matrix_set_color(0, r, g, b);
    return true; /* 让 kb 继续处理电池指示 */
}


/* 侧灯（独立 WS2812 链）：关闭彩色效果，左侧 6 颗（side index 0-5）作为 vim 状态灯 */
extern uint8_t side_mode;
extern void side_rgb_set_color(int index, uint8_t red, uint8_t green, uint8_t blue);
extern void side_rgb_refresh(void);

void housekeeping_task_user(void) {
    side_mode = 4; /* SIDE_OFF：关掉原厂侧灯彩色效果 */
    uint8_t r, g, b;
    vim_rgb_state_color(kv_vim_enabled(), kv_get_mode(), kv_pending(),
                        kv_get_mode() == KV_MODE_MOUSE, &r, &g, &b);
    /* Normal --Esc--> Insert（3s 内）：Esc 灯与侧灯同时转橙 */
    (void)vim_insert_flash_color(&r, &g, &b);
    /* 40% 亮度 */
    uint8_t r9 = (uint16_t)r * 9 / 100;
    uint8_t g9 = (uint16_t)g * 9 / 100;
    uint8_t b9 = (uint16_t)b * 9 / 100;
    /* 只设左侧 6 颗（side index 0-5）；右侧 6 颗交给 bat_led_show 做电量指示 */
    for (int i = 0; i <= 5; i++) side_rgb_set_color(i, r9, g9, b9);
    side_rgb_refresh();
}
