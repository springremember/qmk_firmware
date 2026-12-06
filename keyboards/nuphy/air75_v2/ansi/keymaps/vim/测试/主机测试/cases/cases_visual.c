/*
 * Visual / Visual-Line（README §2.3、§2.4；测试规则 §2.4）
 */
#include "cases.h"

/* ------------------------------------------------------------------------- */
/* 进入                                                                       */
/* ------------------------------------------------------------------------- */
TEST("H-2.3.1-01", "v 进入：先 Shift+→ 预选 1 字符，再切层 12", visual_enter) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_V);
    EXPECT_KEYS("LSFT+RIGHT");
    EXPECT_LAYER(1u << L_VISUAL);
    (void)m;
}

TEST("H-2.4.1-01", "V 进入：到行首 + Shift+End 选中整行，再切层 13", vline_enter) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_V);
    h_release(POS_LSFT);
    EXPECT_LAYER(1u << L_VLINE);
    H_CHECK(h_has_chord_since(m, MOD_BIT_LSHIFT, KC_END));
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 移动与扩选                                                                 */
/* ------------------------------------------------------------------------- */
TEST("H-2.3.2-01", "Visual h/j/k/l = Shift+方向；count 3 → ×3", visual_hjkl) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_H); h_tap(POS_J); h_tap(POS_K); h_tap(POS_L);
    EXPECT_KEYS("LSFT+LEFT LSFT+DOWN LSFT+UP LSFT+RIGHT");
    (void)m;
    h_tap(POS_3);
    m = h_mark();
    h_tap(POS_L);
    EXPECT_KEYS("LSFT+RIGHT LSFT+RIGHT LSFT+RIGHT");
    (void)m;
}

TEST("H-2.3.2-02", "Visual w/e = Ctrl+Shift+→；b = Ctrl+Shift+←", visual_web) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_W); h_tap(POS_E); h_tap(POS_B);
    EXPECT_KEYS("LCTL+LSFT+RIGHT LCTL+LSFT+RIGHT LCTL+LSFT+LEFT");
    (void)m;
}

TEST("H-2.3.2-03", "Visual 0 = Shift+Home 两次；$ = Shift+End；^ = Shift+Home 单次", visual_line_edges) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_0);
    EXPECT_KEYS("LSFT+HOME LSFT+HOME");
    h_press(POS_LSFT);
    h_tap(POS_4); /* $ */
    h_release(POS_LSFT);
    EXPECT_KEYS("LSFT+END");
    h_press(POS_LSFT);
    h_tap(POS_6); /* ^ */
    h_release(POS_LSFT);
    EXPECT_KEYS("LSFT+HOME");
    (void)m;
}

TEST("H-2.3.2-04", "Visual G = Ctrl+Shift+End；gg = Ctrl+Shift+Home", visual_G_gg) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_G);
    h_release(POS_LSFT);
    EXPECT_KEYS("LCTL+LSFT+END");
    m = h_mark();
    h_tap(POS_G);
    h_tap(POS_G);
    EXPECT_KEYS("LCTL+LSFT+HOME");
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 可视动作                                                                   */
/* ------------------------------------------------------------------------- */
TEST("H-2.3.2-05", "Visual d/x = Ctrl+X 删除选区，回 NORMAL", visual_delete) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;

    SETUP_MAC();
    ENTER_VISUAL();
    m = h_mark();
    h_tap(POS_X);
    EXPECT_KEYS("LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.3.2-06", "Visual y = Ctrl+C + Esc，回 NORMAL（选区 1 字符补 Left）", visual_yank) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_Y);
    EXPECT_KEYS("LCTL+C ESC LEFT");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.3.2-07", "Visual c/s = Ctrl+X 后进 Insert", visual_change) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("LCTL+X");
    EXPECT_INSERT();
    (void)m;

    SETUP_MAC();
    ENTER_VISUAL();
    m = h_mark();
    h_tap(POS_S);
    EXPECT_KEYS("LCTL+X");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.3.2-08", "Visual p = Ctrl+V + Esc，回 NORMAL", visual_paste) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_P);
    EXPECT_KEYS("LCTL+V ESC");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.3.2-09", "Visual Shift+D / Shift+C 只作用当前选区（不退化成行尾）", visual_shift_dc) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    h_release(POS_LSFT);
    /* 不得出现 Shift+End */
    H_CHECK(!h_has_chord_since(m, MOD_BIT_LSHIFT, KC_END));
    (void)m;

    SETUP_MAC();
    ENTER_VISUAL();
    h_press(POS_LSFT);
    m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("LCTL+X");
    EXPECT_INSERT();
    H_CHECK(!h_has_chord_since(m, MOD_BIT_LSHIFT, KC_END));
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.3.2-10", "Visual 非法键吞掉、留在 Visual；数字只记 count", visual_invalid) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_F); /* f 不是可视命令 */
    h_tap(POS_3); /* count */
    EXPECT_ZERO();
    EXPECT_LAYER(1u << L_VISUAL);
    (void)m;
    h_tap(POS_L);
    EXPECT_KEYS("LSFT+RIGHT LSFT+RIGHT LSFT+RIGHT");
}

/* ------------------------------------------------------------------------- */
/* Visual-Line                                                                */
/* ------------------------------------------------------------------------- */
TEST("H-2.4.2-01", "VLINE h/l/0/^/$ 不发键（行范围不变）", vline_noop_keys) {
    SETUP_MAC();
    ENTER_VLINE();
    int m = h_mark();
    h_tap(POS_H);
    h_tap(POS_L);
    h_tap(POS_0);
    h_press(POS_LSFT);
    h_tap(POS_4);
    h_tap(POS_6);
    h_release(POS_LSFT);
    EXPECT_ZERO();
    EXPECT_LAYER(1u << L_VLINE);
    (void)m;
}

TEST("H-2.4.2-02", "VLINE w/e = Shift+↓；b = Shift+↑；j/k = Shift+↓/↑", vline_jk_web) {
    SETUP_MAC();
    ENTER_VLINE();
    int m = h_mark();
    h_tap(POS_W); h_tap(POS_E); h_tap(POS_B);
    EXPECT_KEYS("LSFT+DOWN LSFT+END LSFT+DOWN LSFT+END LSFT+UP LSFT+END");
    h_tap(POS_J);
    h_tap(POS_K);
    EXPECT_KEYS("LSFT+DOWN LSFT+END LSFT+UP LSFT+END");
    /* 2026-12-06：行选移动后必须补 Shift+End（活动端到行尾，覆盖长行） */
    H_CHECK(h_has_chord_since(m, MOD_BIT_LSHIFT, KC_END));
    (void)m;
    h_tap(POS_3);
    m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("LSFT+DOWN LSFT+DOWN LSFT+DOWN LSFT+END");
    (void)m;
}

TEST("H-2.4.3-01", "VLINE d：DOWN 态先 Shift+→ 纳入换行，再 Ctrl+X", vline_delete) {
    SETUP_MAC();
    ENTER_VLINE();
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("LSFT+RIGHT LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.4.3-02", "VLINE y：DOWN 态补 Shift+→，Ctrl+C、Esc、Up 回位", vline_yank) {
    SETUP_MAC();
    ENTER_VLINE();
    int m = h_mark();
    h_tap(POS_Y);
    EXPECT_KEYS("LSFT+RIGHT LCTL+C ESC UP");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.4.3-03", "VLINE c/s：删行、留空行（Shift+Enter,←）、进 Insert", vline_change) {
    SETUP_MAC();
    ENTER_VLINE();
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("LSFT+RIGHT LCTL+X LSFT+ENTER LEFT");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.4.3-04", "VLINE UP 态（先 k）不补 Shift+→", vline_up_no_append) {
    SETUP_MAC();
    ENTER_VLINE();
    h_tap(POS_K);      /* 方向改为 UP；本步的 LSFT+UP 属于前置，先同步游标 */
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.4.2-09", "Visual 按 V 切行选（层 13，并扩选整行）", visual_to_vline) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_V);
    h_release(POS_LSFT);
    EXPECT_LAYER(1u << L_VLINE);
    H_CHECK(h_has_chord_since(m, MOD_BIT_LSHIFT, KC_END));
    (void)m;
}

TEST("H-2.4.2-10", "VLINE 按 v 切回字符选（层 12）", vline_to_visual) {
    SETUP_MAC();
    ENTER_VLINE();
    h_tap(POS_V);
    EXPECT_LAYER(1u << L_VISUAL);
}

TEST("H-2.3.2-15", "Visual Esc 丢弃未消费 count", visual_esc_clears_count) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_3);
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC LEFT"); /* §2.1.2 2026-12-06：Visual 退出补 Left 清宿主选中 */
    EXPECT_LAYER(1u << L_NORMAL);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("DOWN"); /* 只有 1 次 */
    (void)m;
}

TEST("H-2.3.2-14", "Visual y 后补 Esc 取消宿主残留选区", visual_yank_esc) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_3);
    h_tap(POS_L);
    int m = h_mark();
    h_tap(POS_Y);
    /* 先 Ctrl+C，再恰好 1 个 Esc */
    H_CHECK(h_has_chord_since(m, MOD_BIT_LCTRL, KC_C));
    H_CHECK(h_count_key_press_since(m, KC_ESC) == 1);
    (void)m;
}

TEST("H-2.3.2-16", "Visual 下物理方向键等价 h/j/k/l（扩选）", visual_phys_arrows) {
    SETUP_MAC();
    ENTER_VISUAL();
    int m = h_mark();
    h_tap(POS_LEFT);
    EXPECT_KEYS("LSFT+LEFT");
    h_tap(POS_DOWN);
    EXPECT_KEYS("LSFT+DOWN");
    (void)m;
}
