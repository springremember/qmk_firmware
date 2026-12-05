/*
 * B 版测试代码 —— 用例公共辅助
 */
#pragma once
#include "host_api.h"
#include "keys.h"
#include "kb_meta.h"
#include "default_layers.h"

#define TEST(id, grp, name) static void id(void)
#define REG(id, grp, name) {#id, grp, name, id}

/* 取某层某位置的键码（实现里的 keymaps 表） */
static inline uint16_t kc_at(uint8_t layer, keypos_t p) { return hk_keycode_at(layer, p); }

/* Vim 专用码：QK_USER_0..31 或 QK_KB_0..31 */
static inline bool is_custom(uint16_t kc) {
    return (kc >= QK_USER_0 && kc <= QK_USER_31) || (kc >= QK_KB_0 && kc <= QK_KB_31);
}

/* 层切换类量子码 */
static inline bool is_layer_code(uint16_t kc) { return kc >= QK_LAYER_MOD && kc < 0x5400; }

/* 把位置上的键码转成可读文本（诊断用） */
static inline const char *kc_text(uint16_t kc) {
    if (kc == KC_NO) return "KC_NO";
    if (kc == KC_TRNS) return "KC_TRNS";
    if (is_custom(kc)) return "自定义码";
    return "其它";
}

/* 断言某个格子的键码等于期望值 */
static inline void expect_cell(uint8_t layer, keypos_t p, uint16_t want, const char *what) {
    uint16_t got = kc_at(layer, p);
    if (got != want)
        hk_fail("%s：层%u (%u,%u) 期望 0x%04X，实际 0x%04X", what, layer, p.row, p.col, want, got);
}

/* 断言某个格子是“自定义码”（非 NO/TRNS） */
static inline void expect_custom_cell(uint8_t layer, keypos_t p, const char *what) {
    uint16_t got = kc_at(layer, p);
    if (!is_custom(got))
        hk_fail("%s：层%u (%u,%u) 期望自定义键码，实际 0x%04X（%s）", what, layer, p.row, p.col, got,
                kc_text(got));
}

/* 断言某层所有格为同一写法（KC_NO 或 KC_TRNS） */
static inline void expect_empty_layer(uint8_t layer) {
    uint16_t first   = kc_at(layer, KP(0, 0));
    bool     uniform = (first == KC_NO || first == KC_TRNS);
    for (int r = 0; r < MATRIX_ROWS; r++)
        for (int c = 0; c < MATRIX_COLS; c++) {
            uint16_t v = kc_at(layer, KP(r, c));
            if (v != first) {
                hk_fail("空洞层%u 写法不统一：(0,0)=0x%04X，(%d,%d)=0x%04X", layer, first, r, c, v);
                return;
            }
        }
    if (!uniform) hk_fail("空洞层%u 含功能键码（(0,0)=0x%04X）", layer, first);
}

/* 期望层状态（含默认层） */
static inline layer_state_t L(uint8_t layer) { return (layer_state_t)1UL << layer; }
