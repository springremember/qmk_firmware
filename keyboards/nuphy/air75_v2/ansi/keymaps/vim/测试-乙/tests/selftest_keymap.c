/*
 * 夹具自检用最小 keymap（不是被测实现）
 * ---------------------------------------------------------------
 * 层 0：A B LShift MOUSE_BTN1 TRNS(D)
 * 层 1：C D（用于验证 TRNS 下钻、layer_move 互斥）
 */
#include "qmk_stub.h"

#define SELFTEST_LAYERS 2
const uint8_t test_keymap_layer_count = SELFTEST_LAYERS;

const uint16_t PROGMEM keymaps[SELFTEST_LAYERS][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = {[0] = {KC_A, KC_B, KC_LSFT, MS_BTN1, KC_TRNS}},
    [1] = {[0] = {KC_C, KC_D}},
};
