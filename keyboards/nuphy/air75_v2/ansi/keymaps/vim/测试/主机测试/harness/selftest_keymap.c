/*
 * 夹具自检用的最小键图（16 层，仅提供自检需要的格子）。
 *
 * 只在 `make selftest` 里链接，不参与完整主机测试；完整测试使用真实实现里的
 * keymap.c 提供的 16 层键表。
 */
#include "quantum.h"

const uint16_t PROGMEM keymaps[16][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = {[3][0] = KC_LCTL, [3][1] = KC_A, [3][2] = KC_S, [4][4] = KC_C, [5][0] = KC_LCTL},
    [2] = {[3][0] = KC_LCTL, [3][1] = KC_A, [3][2] = KC_S, [4][4] = KC_C, [5][0] = KC_LCTL},
};
