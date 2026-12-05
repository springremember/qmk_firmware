/*
 * 复审-1 追加用例（T-5）：N-1 可视反向跨锚点动作、N-2 V4j/V6k、N-4 Shift+Esc、
 * N-5 g 后原厂码/Ctrl+G、I-6 Ctrl+方向 + count。
 */
#include "cases.h"

/* N-1：vh 反向跨锚点后，动作前补齐选区，y/d/c 仍正确 */
TEST("H-REV-N1-Y", "反向跨锚点后 y：Ctrl+C 一次 + Esc，回 NORMAL", rev_n1_y) {
    SETUP_MAC();
    ENTER_VISUAL();
    for (int i = 0; i < 3; i++) h_tap(POS_H);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_Y);
    H_CHECK(h_count_key_press_since(m, KC_C) == 1);
    H_CHECK(h_count_key_press_since(m, KC_ESC) == 1);
    EXPECT_HIGHEST(L_NORMAL);
}

TEST("H-REV-N1-D", "反向跨锚点后 d：Ctrl+X 恰好一次，回 NORMAL", rev_n1_d) {
    SETUP_MAC();
    ENTER_VISUAL();
    for (int i = 0; i < 3; i++) h_tap(POS_H);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_D);
    H_CHECK(h_count_key_press_since(m, KC_X) == 1);
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
}

TEST("H-REV-N1-C", "反向跨锚点后 c：Ctrl+X 一次、进 Insert、不补空行", rev_n1_c) {
    SETUP_MAC();
    ENTER_VISUAL();
    for (int i = 0; i < 3; i++) h_tap(POS_H);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_C);
    H_CHECK(h_count_key_press_since(m, KC_X) == 1);
    EXPECT_INSERT();
    H_CHECK(h_find_chord_index(m, MOD_BIT_LSHIFT, KC_ENTER) < 0); /* 字符级不补空行 */
}

/* N-2：VLINE 下 4j / 6k = 按 count 扩展整行 */
TEST("H-REV-N2-V4j", "V4j：行选向下扩 4 行", rev_n2_v4j) {
    SETUP_MAC();
    ENTER_VLINE();
    h_tap(POS_4);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_J);
    int n = 0;
    for (int i = m; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_DOWN && f->mods == MOD_BIT_LSHIFT) n++;
    }
    H_CHECK(n == 4);
    EXPECT_LAYER_HAS(L_VLINE);
}

TEST("H-REV-N2-V6k", "V6k：行选向上扩 6 行", rev_n2_v6k) {
    SETUP_MAC();
    ENTER_VLINE();
    h_tap(POS_6);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_K);
    int n = 0;
    for (int i = m; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_UP && f->mods == MOD_BIT_LSHIFT) n++;
    }
    H_CHECK(n == 6);
    EXPECT_LAYER_HAS(L_VLINE);
}

/* N-4：Insert 下 Shift+Esc 发 ~ 并留在 Insert，不补 Left */
TEST("H-REV-N4", "Shift+Esc 留 Insert 且不补 Left", rev_n4_shift_esc) {
    SETUP_MAC();
    EXPECT_INSERT();
    h_press(POS_LSFT);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("LSFT+GRAVE");
    EXPECT_INSERT();
    H_CHECK(h_count_key_press_since(m, KC_LEFT) == 0);
    h_release(POS_LSFT);
}

/* N-5：g 后接 Mac 原厂码（F1 = BRID）/ Ctrl+G，仍按新键重识别 */
TEST("H-REV-N5-MAC", "g 后按 Mac 原厂码（F1=BRID）：原样透传，不发 Ctrl+Home", rev_n5_mac) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_G);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_F1); /* Mac BASE (0,1) = KC_BRID（消费键） */
    EXPECT_KEYS("BRID");
    EXPECT_LAYER_HAS(L_NORMAL);
    H_CHECK(h_count_key_press_since(m, KC_HOME) == 0);
}

TEST("H-REV-N5-CTRLG", "g 后 Ctrl+G：按 Ctrl+G 透传，不发 gg", rev_n5_ctrlg) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_G);
    h_press(POS_LCTL);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_G);
    h_release(POS_LCTL);
    EXPECT_KEYS("LCTL+G");
    EXPECT_LAYER_HAS(L_NORMAL);
    H_CHECK(h_count_key_press_since(m, KC_HOME) == 0);
}

/* I-6：count + Ctrl+物理方向键 → ×N，且保留 Ctrl */
TEST("H-REV-I6", "3 + Ctrl+↓：Ctrl+Down ×3（保留修饰、按 count 重复）", rev_i6_ctrl_arrow) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_press(POS_LCTL);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_DOWN);
    h_release(POS_LCTL);
    int n = 0;
    for (int i = m; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_DOWN && f->mods == MOD_BIT_LCTRL) n++;
    }
    H_CHECK(n == 3);
    EXPECT_LAYER_HAS(L_NORMAL);
}
