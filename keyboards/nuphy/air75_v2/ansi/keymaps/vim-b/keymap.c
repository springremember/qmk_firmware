/* Air75 V2 Vim 键图（B 版）——16 层键图（由 测试/gen_keymap_b.py 生成，勿手改参数顺序）
 *
 * 0-4：原厂层；Caps 改动：BASE 0/2 的 (3,0)=KC_LCTL、原厂 Fn 1/3 的 (3,0)=KC_CAPS（D-04）。
 * 5-7：VIA 空层。8-15：Vim 层（逐格按规格与测试规则 B 静态表）。
 * LAYOUT_ansi_84 顺序：r0 16 + r1 15 + r2 15 + r3 14 + r4 14 + 底排 10 = 84。
 * 原厂驱动源码不改动。
 */
#include QMK_KEYBOARD_H

#include "vim_config.h"

#define OP_PASS VIM_PASS

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    /* ===== 层 0：Mac BASE（原厂；Caps 位=KC_LCTL） ===== */
    [VIM_LAYER_MAC_BASE] = LAYOUT_ansi_84(
        KC_ESC, KC_BRID, KC_BRIU, MAC_TASK, MAC_SEARCH, MAC_VOICE, MAC_DND, KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU, MAC_PRTA, KC_INS, KC_DEL,
        KC_GRV, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_PGUP,
        KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_PGDN,
        KC_LCTL, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_ENT, KC_HOME,
        KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_END,
        KC_LCTL, KC_LALT, KC_LGUI, KC_SPC, KC_RGUI, MO(VIM_LAYER_MAC_FN), KC_RCTL, KC_LEFT, KC_DOWN, KC_RGHT),

    /* ===== 层 1：Mac Fn（原厂；Caps 位显式 KC_CAPS） ===== */
    [VIM_LAYER_MAC_FN] = LAYOUT_ansi_84(
        _______, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, MAC_PRT, _______, _______,
        _______, LNK_BLE1, LNK_BLE2, LNK_BLE3, LNK_RF, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, DEV_RESET, SLEEP_MODE, BAT_SHOW, _______,
        KC_CAPS, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, RGB_TEST, _______, BAT_NUM, _______, MO(VIM_LAYER_SIDE), RGB_SPD, RGB_SPI, _______, _______, RGB_VAI, _______,
        _______, _______, _______, _______, _______, MO(VIM_LAYER_MAC_FN), _______, RGB_MOD, RGB_VAD, RGB_HUI),

    /* ===== 层 2：Win BASE（原厂；Caps 位=KC_LCTL） ===== */
    [VIM_LAYER_WIN_BASE] = LAYOUT_ansi_84(
        KC_ESC, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, KC_PSCR, KC_INS, KC_DEL,
        KC_GRV, KC_1, KC_2, KC_3, KC_4, KC_5, KC_6, KC_7, KC_8, KC_9, KC_0, KC_MINS, KC_EQL, KC_BSPC, KC_PGUP,
        KC_TAB, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_LBRC, KC_RBRC, KC_BSLS, KC_PGDN,
        KC_LCTL, KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L, KC_SCLN, KC_QUOT, KC_ENT, KC_HOME,
        KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT, KC_UP, KC_END,
        KC_LCTL, KC_LGUI, KC_LALT, KC_SPC, KC_RALT, MO(VIM_LAYER_WIN_FN), KC_RCTL, KC_LEFT, KC_DOWN, KC_RGHT),

    /* ===== 层 3：Win Fn（原厂；Caps 位显式 KC_CAPS） ===== */
    [VIM_LAYER_WIN_FN] = LAYOUT_ansi_84(
        _______, KC_BRID, KC_BRIU, _______, _______, _______, _______, KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU, _______, _______, _______,
        _______, LNK_BLE1, LNK_BLE2, LNK_BLE3, LNK_RF, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, DEV_RESET, SLEEP_MODE, BAT_SHOW, _______,
        KC_CAPS, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, RGB_TEST, _______, BAT_NUM, _______, MO(VIM_LAYER_SIDE), RGB_SPD, RGB_SPI, _______, _______, RGB_VAI, _______,
        _______, _______, _______, _______, _______, MO(VIM_LAYER_WIN_FN), _______, RGB_MOD, RGB_VAD, RGB_HUI),

    /* ===== 层 4：侧灯层（原厂） ===== */
    [VIM_LAYER_SIDE] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, SIDE_SPD, SIDE_SPI, _______, _______, SIDE_VAI, _______,
        _______, _______, _______, _______, _______, MO(VIM_LAYER_SIDE), _______, SIDE_MOD, SIDE_VAD, SIDE_HUI),

    /* ===== 层 5：VIA 空层 ===== */
    [5] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______),

    /* ===== 层 6：VIA 空层 ===== */
    [6] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______),

    /* ===== 层 7：VIA 空层 ===== */
    [7] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______),

    /* ===== 层 8：NORMAL ===== */
    [VIM_LAYER_NORMAL] = LAYOUT_ansi_84(
        VIM_ESC, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        KC_NO, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_0, KC_MINS, KC_EQL, KC_BSPC, _______,
        _______, KC_NO, VIM_W, VIM_E, KC_NO, KC_NO, VIM_Y, VIM_U, VIM_I, VIM_O, VIM_P, KC_NO, KC_NO, KC_NO, _______,
        _______, VIM_A, VIM_S, VIM_D, KC_NO, VIM_G, KC_LEFT, KC_DOWN, KC_UP, KC_RGHT, KC_NO, KC_NO, _______, _______,
        _______, KC_NO, VIM_X, VIM_C, VIM_V, VIM_B, KC_NO, KC_NO, VIM_COMM, VIM_DOT, VIM_SLSH, _______, _______, _______,
        _______, _______, _______, VIM_SPACE, _______, VIM_FN, _______, _______, _______, _______),

    /* ===== 层 9：D_OP（d 操作符目标层） ===== */
    [VIM_LAYER_D_OP] = LAYOUT_ansi_84(
        VIM_ESC, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_DOLLAR, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_0, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_W, VIM_E, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_D, VIM_PASS, VIM_G, VIM_PASS, VIM_J, VIM_K, VIM_L, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_B, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, _______, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, _______, _______, _______),

    /* ===== 层 10：C_OP（c 操作符目标层；自叠位 C(4,4)） ===== */
    [VIM_LAYER_C_OP] = LAYOUT_ansi_84(
        VIM_ESC, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_DOLLAR, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_0, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_W, VIM_E, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_G, VIM_PASS, VIM_J, VIM_K, VIM_L, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_C, VIM_PASS, VIM_B, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, _______, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, _______, _______, _______),

    /* ===== 层 11：Y_OP（y 操作符目标层；自叠位 Y(2,6)） ===== */
    [VIM_LAYER_Y_OP] = LAYOUT_ansi_84(
        VIM_ESC, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_DOLLAR, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_0, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_W, VIM_E, VIM_PASS, VIM_PASS, VIM_Y, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_G, VIM_PASS, VIM_J, VIM_K, VIM_L, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_B, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, _______, VIM_PASS,
        VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, VIM_PASS, _______, _______, _______),

    /* ===== 层 12：VISUAL（字符选） ===== */
    [VIM_LAYER_VISUAL] = LAYOUT_ansi_84(
        VIM_ESC, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_DOLLAR, VIM_COUNT, VIM_CARET, VIM_COUNT, VIM_COUNT, VIM_COUNT, VIM_0, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_NO, VIM_W, VIM_E, KC_NO, KC_NO, VIM_Y, KC_NO, KC_NO, KC_NO, VIM_P, KC_NO, KC_NO, KC_NO, KC_NO,
        _______, KC_NO, VIM_S, VIM_D, KC_NO, VIM_G, VIM_H, VIM_J, VIM_K, VIM_L, KC_NO, KC_NO, KC_NO, KC_NO,
        _______, KC_NO, VIM_X, VIM_C, VIM_V, VIM_B, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, _______, KC_NO, KC_NO,
        _______, _______, _______, KC_NO, _______, VIM_FN, _______, KC_NO, KC_NO, KC_NO),

    /* ===== 层 13：VLINE（行选） ===== */
    [VIM_LAYER_VLINE] = LAYOUT_ansi_84(
        VIM_ESC, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, VIM_COUNT, VIM_COUNT, VIM_COUNT, KC_NO, VIM_COUNT, KC_NO, VIM_COUNT, VIM_COUNT, VIM_COUNT, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_NO, VIM_W, VIM_E, KC_NO, KC_NO, VIM_Y, KC_NO, KC_NO, KC_NO, VIM_P, KC_NO, KC_NO, KC_NO, KC_NO,
        _______, KC_NO, VIM_S, VIM_D, KC_NO, VIM_G, KC_NO, VIM_J, VIM_K, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        _______, KC_NO, VIM_X, VIM_C, VIM_V, VIM_B, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, _______, KC_NO, KC_NO,
        _______, _______, _______, KC_NO, _______, VIM_FN, _______, KC_NO, KC_NO, KC_NO),

    /* ===== 层 14：MOUSE（鼠标模式） ===== */
    [VIM_LAYER_MOUSE] = LAYOUT_ansi_84(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, _______, _______, _______, MS_LEFT, MS_DOWN, MS_UP, MS_RGHT, _______, _______, MS_BTN2, _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______, _______, _______, MS_BTN1, _______, VIM_FN, _______, _______, _______, _______),

    /* ===== 层 15：FUNCTION（右 Alt 按住；除功能键外全部显式 KC_NO） ===== */
    [VIM_LAYER_FUNCTION] = LAYOUT_ansi_84(
        KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12, KC_NO, KC_NO,
        KC_NO, LNK_BLE1, LNK_BLE2, KC_NO, LNK_BLE3, LNK_RF, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_NO, KC_NO, KC_NO, VIM_TOGGLE, KC_NO, KC_NO, VIM_MOUSE_ENTER, KC_NO, KC_NO, KC_NO, KC_NO, KC_BRIU, KC_NO,
        KC_NO, KC_NO, KC_NO, BAT_SHOW, KC_NO, KC_NO, KC_NO, KC_VOLD, KC_BRID, KC_VOLU),
};

bool rgb_matrix_indicators_user(void) {
    vim_indicators();
    return true; /* 必须 true：否则原厂 BAT_NUM 与 84 号灯置黑被短路（D-18） */
}

void keyboard_post_init_user(void) {
    vim_init();
}
