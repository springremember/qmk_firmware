/*
 * 操作符 d/c/y 与插入（README §2.5、§2.7；测试规则 §2.5、§2.6）
 */
#include "cases.h"

/* ------------------------------------------------------------------------- */
/* 操作符层进出                                                               */
/* ------------------------------------------------------------------------- */
TEST("H-2.5.1-01", "d/c/y 分别进层 9/10/11，零帧", op_enter) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_ZERO();
    EXPECT_LAYER(1u << L_D_OP);
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");

    SETUP_MAC();
    ENTER_NORMAL();
    m = h_mark();
    h_tap(POS_C);
    EXPECT_ZERO();
    EXPECT_LAYER(1u << L_C_OP);
    h_tap(POS_ESC);

    SETUP_MAC();
    ENTER_NORMAL();
    m = h_mark();
    h_tap(POS_Y);
    EXPECT_ZERO();
    EXPECT_LAYER(1u << L_Y_OP);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* dd / cc / yy                                                               */
/* ------------------------------------------------------------------------- */
TEST("H-2.5.2-01", "dd：Home×2,Shift+End,Shift+→,Ctrl+X，一次删除", op_dd) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("HOME HOME LSFT+END LSFT+RIGHT LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    H_CHECK(h_count_key_press_since(m, KC_X) == 1); /* 只有一次删除动作 */
    (void)m;
}

TEST("H-2.5.2-02", "3dd：Shift+Down ×2，固定段各一次", op_3dd) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_tap(POS_D);
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("HOME HOME LSFT+DOWN LSFT+DOWN LSFT+END LSFT+RIGHT LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-03", "dj：含本行共 2 行（Home×2,Shift+Down,Shift+End,Shift+→,Ctrl+X）", op_dj) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("HOME HOME LSFT+DOWN LSFT+END LSFT+RIGHT LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-04", "dk：先 Up 到上一行行首，再向下选 2 行（不能先 Shift+↑）", op_dk) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_K);
    EXPECT_KEYS("HOME HOME UP HOME LSFT+DOWN LSFT+DOWN LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    H_CHECK(!h_has_chord_since(m, MOD_BIT_LSHIFT, KC_UP));
    (void)m;
}

TEST("H-2.5.2-05", "dw / db / de 的词选择序列", op_web) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_W);
    EXPECT_KEYS("LCTL+LSFT+RIGHT LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;

    SETUP_MAC();
    ENTER_OP(POS_D);
    m = h_mark();
    h_tap(POS_B);
    EXPECT_KEYS("LCTL+LSFT+LEFT LCTL+X");
    (void)m;

    SETUP_MAC();
    ENTER_OP(POS_D);
    m = h_mark();
    h_tap(POS_E);
    EXPECT_KEYS("LCTL+LSFT+RIGHT LCTL+X");
    (void)m;
}

TEST("H-2.5.2-06", "dl：Delete 或 Shift+→+Ctrl+X（X-02 两种均 PASS），只删当前字符", op_dl) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_L);
    bool del = h_has_chord_since(m, 0, KC_DELETE);
    bool sel = h_has_chord_since(m, MOD_BIT_LSHIFT, KC_RGHT) &&
               h_has_chord_since(m, MOD_BIT_LCTRL, KC_X);
    H_CHECK(del || sel);
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-07", "d0：Shift+Home 两次再 Ctrl+X（X-13）", op_d0) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_0);
    EXPECT_KEYS("LSFT+HOME LSFT+HOME LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-08", "d$：Shift+End, Ctrl+X", op_dollar) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_4);
    h_release(POS_LSFT);
    EXPECT_KEYS("LSFT+END LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-09", "dG：Ctrl+Shift+End, Ctrl+X", op_dG) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_G);
    h_release(POS_LSFT);
    EXPECT_KEYS("LCTL+LSFT+END LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-10", "dgg：Ctrl+Shift+Home, Ctrl+X", op_dgg) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_G);
    h_tap(POS_G);
    EXPECT_KEYS("LCTL+LSFT+HOME LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.3-01", "d 后按数字：命令取消，数字成为新 count（d3w = 3w）", op_digit_cancel) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_3);
    EXPECT_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
    h_tap(POS_W);
    EXPECT_KEYS("LCTL+RIGHT LCTL+RIGHT LCTL+RIGHT");
    H_CHECK(!h_has_chord_since(m, MOD_BIT_LCTRL, KC_X));
    (void)m;
}

TEST("H-2.5.2-11", "d 后按物理 4（无 Shift）：取消命令，无删除", op_d4_cancel) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_4);
    EXPECT_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
    H_CHECK(!h_has_chord_since(m, MOD_BIT_LCTRL, KC_X));
    (void)m;
}

TEST("H-2.5.3-02", "操作符层 Esc：只发 1 个 Esc，回 NORMAL，不进 Insert", op_esc) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.3-03", "操作符层非目标键：取消命令并重新识别（d 后 p = 粘贴）", op_non_target) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_P);
    EXPECT_KEYS("RIGHT LCTL+V"); /* 重新识别为 Normal 的 p */
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.3-04", "操作符层非目标吞键（d 后 z）：回 NORMAL、零帧", op_non_target_swallow) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_Z);
    EXPECT_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.3-05", "操作符层收到物理方向键也能当目标（d→ 等价 dl）", op_arrow_target) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    int m = h_mark();
    h_tap(POS_RGHT);
    bool del = h_has_chord_since(m, 0, KC_DELETE);
    bool sel = h_has_chord_since(m, MOD_BIT_LSHIFT, KC_RGHT) &&
               h_has_chord_since(m, MOD_BIT_LCTRL, KC_X);
    H_CHECK(del || sel);
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* c 系列                                                                     */
/* ------------------------------------------------------------------------- */
TEST("H-2.5.2-12", "cc：改 1 行，Ctrl+X 后补空行 Shift+Enter,←，进 Insert", op_cc) {
    SETUP_MAC();
    ENTER_OP(POS_C);
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("HOME HOME LSFT+END LSFT+RIGHT LCTL+X LSFT+ENTER LEFT");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.5.2-13", "2cc：Shift+Down 一次，其余固定段各一次", op_2cc) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_2);
    h_tap(POS_C);
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("HOME HOME LSFT+DOWN LSFT+END LSFT+RIGHT LCTL+X LSFT+ENTER LEFT");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.5.2-14", "cw：字符级修改，不补空行，进 Insert", op_cw) {
    SETUP_MAC();
    ENTER_OP(POS_C);
    int m = h_mark();
    h_tap(POS_W);
    EXPECT_KEYS("LCTL+LSFT+RIGHT LCTL+X");
    EXPECT_INSERT();
    H_CHECK(!h_has_chord_since(m, MOD_BIT_LSHIFT, KC_ENTER));
    (void)m;
}

TEST("H-2.5.2-15", "C（Shift+c）= c$，进 Insert；2C 带 count 延伸到第 2 行行尾", op_C) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_C);
    h_release(POS_LSFT);
    EXPECT_KEYS("LSFT+END LCTL+X");
    EXPECT_INSERT();
    (void)m;

    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_2);
    h_press(POS_LSFT);
    m = h_mark();
    h_tap(POS_C);
    h_release(POS_LSFT);
    EXPECT_KEYS("LSFT+END LSFT+DOWN LSFT+END LCTL+X");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.5.2-16", "S（Shift+s）= cc", op_S) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_S);
    h_release(POS_LSFT);
    EXPECT_KEYS("HOME HOME LSFT+END LSFT+RIGHT LCTL+X LSFT+ENTER LEFT");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.5.2-17", "yy：Ctrl+C + Esc + Up（行级寄存器）", op_yy) {
    SETUP_MAC();
    ENTER_OP(POS_Y);
    int m = h_mark();
    h_tap(POS_Y);
    EXPECT_KEYS("HOME HOME LSFT+END LSFT+RIGHT LCTL+C ESC UP");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-18", "2yy：Shift+Down 一次，Up×2 回位（X-06：动作数 2N+5）", op_2yy) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_2);
    h_tap(POS_Y);
    int m = h_mark();
    h_tap(POS_Y);
    EXPECT_KEYS("HOME HOME LSFT+DOWN LSFT+END LSFT+RIGHT LCTL+C ESC UP UP");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-19", "Y（Shift+y）行级复制 = yy", op_Y) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_Y);
    h_release(POS_LSFT);
    EXPECT_KEYS("HOME HOME LSFT+END LSFT+RIGHT LCTL+C ESC UP");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.5.2-20", "yj / y0：复制后补 Esc 并回 NORMAL", op_yj_y0) {
    SETUP_MAC();
    ENTER_OP(POS_Y);
    int m = h_mark();
    h_tap(POS_J);
    H_CHECK(h_has_chord_since(m, MOD_BIT_LCTRL, KC_C));
    H_CHECK(h_count_key_press_since(m, KC_ESC) == 1);
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;

    SETUP_MAC();
    ENTER_OP(POS_Y);
    m = h_mark();
    h_tap(POS_0);
    H_CHECK(h_has_chord_since(m, MOD_BIT_LCTRL, KC_C));
    H_CHECK(h_count_key_press_since(m, KC_ESC) == 1);
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 插入                                                                       */
/* ------------------------------------------------------------------------- */
TEST("H-2.7.1-01", "i<Esc> 空插入不补 Left", insert_i_empty) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_I);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
}

TEST("H-2.7.1-02", "a<Esc> 空插入补 1 个 Left", insert_a_empty) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_A); /* →,Insert */
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_KEYS("LEFT");
    EXPECT_LAYER(1u << L_NORMAL);
}

TEST("H-2.7.1-03", "A<Esc> 空插入补 1 个 Left", insert_A_empty) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    h_tap(POS_A); /* End,Insert */
    h_release(POS_LSFT);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_KEYS("LEFT");
    EXPECT_LAYER(1u << L_NORMAL);
}

TEST("H-2.7.1-04", "o<Esc> / O<Esc> 空插入不补 Left", insert_oO_empty) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_O);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);

    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    h_tap(POS_O);
    h_release(POS_LSFT);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
}

TEST("H-2.7.1-05", "非空插入 Esc 补恰好 1 个 Left", insert_nonempty) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_I);
    h_tap(POS_A);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_KEYS("LEFT");
    H_CHECK(h_count_key_press_since(0, KC_LEFT) == 1);
    EXPECT_LAYER(1u << L_NORMAL);
}

TEST("H-2.7.3-01", "3i：用户 1 遍 + 重放 N−1=2 遍，最后补 1 个 Left", insert_3i) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_tap(POS_I);
    int start = h_mark();
    h_tap(POS_X); /* 用户实时打 1 遍 */
    h_sync_cursor();
    h_tap(POS_ESC); /* 重放 N−1=2 遍 + Left */
    EXPECT_KEYS("X X LEFT");
    H_CHECK(h_count_key_press_since(start, KC_X) == 3); /* 总计 1+2 遍 */
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
}

TEST("H-2.7.3-02", "3a：入口只发一次 Right，文本 3 遍 + Left", insert_3a) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_tap(POS_A);
    h_tap(POS_X);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_KEYS("X X LEFT"); /* 用户 1 遍已发，重放 N−1=2 遍 */
    /* 入口 Right 只在开始时出现一次 */
    H_CHECK(h_count_key_press_since(0, KC_RGHT) == 1);
}

TEST("H-2.7.3-03", "3o：每遍重发入口（End,Shift+Enter），共 3 遍 + Left", insert_3o) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_tap(POS_O);
    h_tap(POS_X); /* 用户 1 遍（含入口） */
    h_sync_cursor();
    h_tap(POS_ESC);
    /* 重放 N−1=2 遍，每遍重发入口（End,Shift+Enter） */
    EXPECT_KEYS("END LSFT+ENTER X END LSFT+ENTER X LEFT");
    EXPECT_LAYER(1u << L_NORMAL);
}

TEST("H-2.7.3-04", "3O：每遍重发入口（Home,Shift+Enter,Up）", insert_3O) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_press(POS_LSFT);
    h_tap(POS_O);
    h_release(POS_LSFT);
    h_tap(POS_X);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_KEYS("HOME LSFT+ENTER UP X HOME LSFT+ENTER UP X LEFT"); /* 用户 1 遍 + 重放 2 遍 */
    EXPECT_LAYER(1u << L_NORMAL);
}

TEST("H-2.7.3-05", "录制满 64：3i + 65 字符只插一遍，仍补 Left", insert_overflow) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_tap(POS_I);
    int m = h_mark();
    for (int i = 0; i < 65; i++) h_tap(POS_X);
    H_CHECK(h_count_key_press_since(m, KC_X) == 65);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_KEYS("LEFT"); /* 不再重复两遍 */
}

TEST("H-2.7.2-01", "cc 的空行补偿保留自己的 Shift+Enter,←，Esc 不再额外补 Left", insert_cc_comp) {
    SETUP_MAC();
    ENTER_OP(POS_C);
    h_tap(POS_C);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
}

/* ------------------------------------------------------------------------- */
/* 粘贴与寄存器类型                                                           */
/* ------------------------------------------------------------------------- */
TEST("H-2.7.4-01", "字符级 p = →,Ctrl+V；行级 p = End,Delete,Shift+Enter,Ctrl+V（Delete 原换行避免多空行）", paste_p) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_P); /* 默认字符级 */
    EXPECT_KEYS("RIGHT LCTL+V");
    (void)m;

    SETUP_MAC();
    ENTER_OP(POS_D);
    h_tap(POS_D); /* dd → 行级寄存器 */
    h_sync_cursor();
    m = h_mark();
    h_tap(POS_P);
    EXPECT_KEYS("END DELETE LSFT+ENTER LCTL+V");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.7.4-02", "行级 P = Home,Ctrl+V；字符级 P = Ctrl+V", paste_P) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    h_tap(POS_D);
    h_sync_cursor();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_P);
    h_release(POS_LSFT);
    EXPECT_KEYS("HOME LCTL+V");
    (void)m;

    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    m = h_mark();
    h_tap(POS_P);
    h_release(POS_LSFT);
    EXPECT_KEYS("LCTL+V");
    (void)m;
}

TEST("H-2.7.4-03", "x 不写剪贴板：x 后 p 仍是字符级 →,Ctrl+V", paste_after_x) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_X);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_P);
    EXPECT_KEYS("RIGHT LCTL+V");
    (void)m;
}
