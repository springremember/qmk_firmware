/*
 * Normal 层（README §2.2；测试规则 §2.2.4、§2.2.5、§2.2.6、§2.2.7）
 *
 * 断言全部是帧级：键码 + 修饰 + 顺序；零帧命令用 EXPECT_ZERO。
 */
#include "cases.h"

/* ------------------------------------------------------------------------- */
/* 移动                                                                       */
/* ------------------------------------------------------------------------- */
TEST("H-2.2.1-01", "h/j/k/l 发方向键", normal_hjkl) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_H); h_tap(POS_J); h_tap(POS_K); h_tap(POS_L);
    EXPECT_KEYS("LEFT DOWN UP RIGHT");
    (void)m;
}

TEST("H-2.2.1-02", "count 3 + j = 下移 3 次", normal_count_j) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("DOWN DOWN DOWN");
    (void)m;
}

TEST("H-2.2.1-03", "按住 h 只产生一次按下报告（固件不自连发）", normal_hold_h) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_press(POS_H);
    /* 不推进时钟、不产生新事件时，帧数不应增长 */
    int cnt = h_frame_count();
    for (int i = 0; i < 3; i++) matrix_scan();
    H_CHECK(h_frame_count() == cnt);
    EXPECT_KEYS("LEFT");
    h_release(POS_H);
    (void)m;
}

TEST("H-2.2.1-04", "w/b/e = Ctrl+→ / Ctrl+← / Ctrl+→", normal_web) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_W); h_tap(POS_B); h_tap(POS_E);
    EXPECT_KEYS("LCTL+RIGHT LCTL+LEFT LCTL+RIGHT");
    (void)m;
}

TEST("H-2.2.1-05", "0 = Home 两次", normal_zero) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_0);
    EXPECT_KEYS("HOME HOME");
    (void)m;
}

TEST("H-2.2.1-06", "count 3 后 0 仍只发 Home 两次，且 count 被清", normal_zero_count) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    int m = h_mark();
    h_tap(POS_0);
    EXPECT_KEYS("HOME HOME");
    EXPECT_ZERO(); /* 0 不产生额外动作 */
    (void)m;
    m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("DOWN"); /* count 已清 */
    (void)m;
}

TEST("H-2.2.1-07", "Backspace = 左移；Space = 右移", normal_bksp_space) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_BSPC); h_tap(POS_SPC);
    EXPECT_KEYS("LEFT RIGHT");
    (void)m;
}

TEST("H-2.2.1-08", "- = ↑,Home；Shift+= = ↓,Home", normal_mins_eql) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_MINS);
    EXPECT_KEYS("UP HOME");
    h_press(POS_LSFT);
    m = h_mark();
    h_tap(POS_EQL);
    EXPECT_KEYS("DOWN HOME");
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-09", "/ = 清修饰后 Ctrl+F（宿主查找）", normal_slash) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_SLSH);
    EXPECT_KEYS("LCTL+F");
    (void)m;
    /* Shift+/ 是白名单外符号：应按 Shift 规则吞掉（不是宿主查找） */
    h_press(POS_LSFT);
    m = h_mark();
    h_tap(POS_SLSH);
    EXPECT_ZERO();
    h_release(POS_LSFT);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 插入入口                                                                   */
/* ------------------------------------------------------------------------- */
TEST("H-2.2.1-10", "i = 原地进 Insert（零帧）", normal_i) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_I);
    EXPECT_TOTAL_ZERO();
    EXPECT_INSERT();
    (void)m;
    h_tap(POS_A);
    EXPECT_KEYS("A");
}

TEST("H-2.2.1-11", "a = 右移一列后进 Insert", normal_a) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_A);
    EXPECT_KEYS("RIGHT");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.2.1-12", "o = End,Shift+Enter 后进 Insert", normal_o) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_O);
    EXPECT_KEYS("END LSFT+ENTER");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.2.1-13", "I/A/O 入口序列正确", normal_IAO) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_I);
    EXPECT_KEYS("HOME");
    EXPECT_INSERT();
    (void)m;

    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    m = h_mark();
    h_tap(POS_A);
    EXPECT_KEYS("END");
    EXPECT_INSERT();
    (void)m;

    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    m = h_mark();
    h_tap(POS_O);
    EXPECT_KEYS("HOME LSFT+ENTER UP");
    EXPECT_INSERT();
    h_release(POS_LSFT);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 编辑                                                                       */
/* ------------------------------------------------------------------------- */
TEST("H-2.2.1-14", "u = Ctrl+Z；3u = Ctrl+Z ×3", normal_u) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_U);
    EXPECT_KEYS("LCTL+Z");
    (void)m;
    h_tap(POS_3);
    m = h_mark();
    h_tap(POS_U);
    EXPECT_KEYS("LCTL+Z LCTL+Z LCTL+Z");
    (void)m;
}

TEST("H-2.2.1-15", "x = Delete；3x = Delete ×3；X(Shift+x) = Backspace", normal_x) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_X);
    EXPECT_KEYS("DELETE");
    (void)m;
    h_tap(POS_3);
    m = h_mark();
    h_tap(POS_X);
    EXPECT_KEYS("DELETE DELETE DELETE");
    (void)m;
    h_press(POS_LSFT);
    m = h_mark();
    h_tap(POS_X);
    EXPECT_KEYS("BSPC");
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-16", "s = Shift+→,Ctrl+X 后进 Insert；3s 是范围删 3 字符", normal_s) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_S);
    EXPECT_KEYS("LSFT+RIGHT LCTL+X");
    EXPECT_INSERT();
    (void)m;

    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    m = h_mark();
    h_tap(POS_S);
    EXPECT_KEYS("LSFT+RIGHT LSFT+RIGHT LSFT+RIGHT LCTL+X");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.2.1-17", "D = d$（Shift+End,Ctrl+X），不是整行", normal_D) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("LSFT+END LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-18", "C = c$ 后进 Insert", normal_C) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("LSFT+END LCTL+X");
    EXPECT_INSERT();
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-19", "Y = yy（行级复制，含 Up 回位）", normal_Y) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_Y);
    EXPECT_KEYS("HOME HOME LSFT+END LSFT+RIGHT LCTL+C ESC UP");
    EXPECT_LAYER(1u << L_NORMAL);
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-20", "J = End,Space,Delete,←", normal_J) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("END SPC DELETE LEFT");
    EXPECT_LAYER(1u << L_NORMAL);
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-21", "S = cc（改整行、留空行、进 Insert）", normal_S) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_S);
    EXPECT_KEYS("HOME HOME LSFT+END LSFT+RIGHT LCTL+X LSFT+ENTER LEFT");
    EXPECT_INSERT();
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-22", "G = Ctrl+End；3G 丢 count", normal_G) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_G);
    EXPECT_KEYS("LCTL+END");
    h_release(POS_LSFT);
    (void)m;
    h_tap(POS_3);
    m = h_mark();
    h_press(POS_LSFT);
    h_tap(POS_G);
    h_release(POS_LSFT);
    EXPECT_KEYS("LCTL+END");
    (void)m;
}

TEST("H-2.2.1-23", "p 默认按字符级：→,Ctrl+V", normal_p) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_P);
    EXPECT_KEYS("RIGHT LCTL+V");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 符号与透传                                                                 */
/* ------------------------------------------------------------------------- */
TEST("H-2.2.1-24", "Shift+4 = End；Shift+6 = Home（单次）", normal_shift_4_6) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_4);
    EXPECT_KEYS("END");
    h_tap(POS_6);
    EXPECT_KEYS("HOME");
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-25", "Shift+. = >>（Tab 1 次，忽略 count）；Shift+, = <<", normal_indent) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_DOT);
    EXPECT_KEYS("TAB");
    h_tap(POS_COMM);
    EXPECT_KEYS("LSFT+TAB");
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.1-26", ". 与 , 无 Shift：零帧（不是点重复）", normal_dot_comma_zero) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_DOT);
    h_tap(POS_COMM);
    EXPECT_ZERO();
    (void)m;
}

TEST("H-2.2.1-27", "Enter/Tab 透传", normal_enter_tab) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_ENT);
    h_tap(POS_TAB);
    EXPECT_KEYS("ENTER TAB");
    (void)m;
}

TEST("H-2.2.1-28", "其它字母/符号吞掉（q z m f t）", normal_swallow) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_Q); h_tap(POS_Z); h_tap(POS_M); h_tap(POS_F); h_tap(POS_T);
    EXPECT_ZERO();
    (void)m;
}

TEST("H-2.2.1-29", "F 行落当前 BASE：Mac=亮度/媒体，Win=F1-F12", normal_frow) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_F1);  /* Mac BASE (0,1) = KC_BRID */
    h_tap(POS_F11); /* Mac BASE (0,11) = KC_VOLD */
    EXPECT_KEYS("BRID VOLD");
    (void)m;

    SETUP_WIN();
    ENTER_NORMAL();
    m = h_mark();
    h_tap(POS_F1);
    EXPECT_KEYS("F1");
    (void)m;
}

TEST("H-2.2.1-30", "修饰键位透传（Shift/Ctrl/Alt/GUI 不占层）", normal_mod_passthrough) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_press(POS_LSFT);
    h_release(POS_LSFT);
    h_press(POS_LCTL);
    h_release(POS_LCTL);
    h_press(POS_LALT_MAC);
    h_release(POS_LALT_MAC);
    h_press(POS_LGUI_MAC);
    h_release(POS_LGUI_MAC);
    EXPECT_KEYS("LSFT LCTL LALT LGUI");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.2.1-31", "物理方向键在 Normal 下可用（透传 BASE）", normal_phys_arrows) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_RGHT);
    EXPECT_KEYS("RIGHT");
    h_tap(POS_3);
    m = h_mark();
    h_tap(POS_RGHT); /* count 对方向键先生效：3 次 */
    EXPECT_KEYS("RIGHT RIGHT RIGHT");
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* Ctrl / Alt / GUI                                                           */
/* ------------------------------------------------------------------------- */
TEST("H-2.2.3-01", "Ctrl+f = 裸 PageDown；Ctrl+b = 裸 PageUp", normal_ctrl_fb) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LCTL);
    int m = h_mark();
    h_tap(POS_F);
    EXPECT_KEYS("PGDN");
    h_tap(POS_B);
    EXPECT_KEYS("PGUP");
    h_release(POS_LCTL);
    (void)m;
}

TEST("H-2.2.3-02", "Ctrl+1 = 宿主 Ctrl+1 和弦，不记 count", normal_ctrl_digit) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LCTL);
    int m = h_mark();
    h_tap(POS_1);
    EXPECT_KEYS("LCTL+1");
    h_release(POS_LCTL);
    /* 不记 count：随后 j 只移动 1 次 */
    m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("DOWN");
    (void)m;
}

TEST("H-2.2.3-03", "Ctrl+h/j/k/l（有方向键机型）透传 BASE 字母", normal_ctrl_hjkl) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LCTL);
    int m = h_mark();
    h_tap(POS_H);
    h_tap(POS_J);
    EXPECT_KEYS("LCTL+H LCTL+J");
    h_release(POS_LCTL);
    (void)m;
}

TEST("H-2.2.3-04", "Ctrl+/ 透传 Ctrl+SLSH", normal_ctrl_slash) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LCTL);
    int m = h_mark();
    h_tap(POS_SLSH);
    EXPECT_KEYS("LCTL+SLSH");
    h_release(POS_LCTL);
    (void)m;
}

TEST("H-2.2.4-01", "Alt+字母按 BASE 透传（单报告）", normal_alt) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LALT_MAC);
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("LALT+C");
    h_tap(POS_1);
    EXPECT_KEYS("LALT+1");
    h_release(POS_LALT_MAC);
    (void)m;
}

TEST("H-2.2.4-02", "GUI+物理方向键保留修饰", normal_gui_arrow) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LGUI_MAC);
    int m = h_mark();
    h_tap(POS_LEFT);
    EXPECT_KEYS("LGUI+LEFT");
    h_release(POS_LGUI_MAC);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* Shift 白名单外                                                             */
/* ------------------------------------------------------------------------- */
TEST("H-2.2.2-01", "Shift 白名单外字母/数字/空格全部零帧", normal_shift_swallow) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_M); /* m */
    h_tap(POS_K); /* k */
    h_tap(POS_1); /* 1 */
    h_tap(POS_SPC); /* Space */
    EXPECT_ZERO();
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.2.2-02", "Shift+J = End,Space,Delete,←；Shift+K 零帧", normal_shift_jk) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("END SPC DELETE LEFT");
    h_tap(POS_K);
    EXPECT_ZERO();
    h_release(POS_LSFT);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* g 前缀                                                                     */
/* ------------------------------------------------------------------------- */
TEST("H-2.9-01", "gg = Ctrl+Home（文档首）", normal_gg) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_tap(POS_G);
    EXPECT_ZERO(); /* 只置前缀，不切层、不发键 */
    h_tap(POS_G);
    EXPECT_KEYS("LCTL+HOME");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.9-02", "g 后按非 g 键：回原模式并把该键当新命令", normal_g_then_w) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_G);
    int m = h_mark();
    h_tap(POS_W);
    EXPECT_KEYS("LCTL+RIGHT");
    /* 不应出现 Ctrl+Home */
    H_CHECK(h_count_key_press_since(0, KC_HOME) == 0);
    (void)m;
}

TEST("H-2.9-03", "g 前缀中 Esc：只发 1 个 Esc，不进 Insert", normal_g_esc) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_G);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.9-04", "g 后按数字：前缀丢弃，数字变新 count", normal_g_count) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_G);
    h_tap(POS_3);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("DOWN DOWN DOWN");
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* count 规则                                                                 */
/* ------------------------------------------------------------------------- */
TEST("H-2.6-01", "count 后按覆盖（3 后 5 → 5 次）", normal_count_override) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_tap(POS_5);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("DOWN DOWN DOWN DOWN DOWN");
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 同 scan（raw matrix 补判）                                                  */
/* ------------------------------------------------------------------------- */
TEST("H-2.10.2-01", "同 scan：Shift 已松开 + d → 仍按 dd 的 d（不变成 D）", same_scan_shift_d) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);          /* 物理按住，影子有 Shift */
    h_raw_set(POS_LSFT, false); /* 同一次 scan：raw 已显示松开（去抖前的实际状态） */
    h_press(POS_D);             /* d 事件先于 Shift release 处理 */
    EXPECT_LAYER(1u << L_D_OP);
    EXPECT_ZERO(); /* 不能当场按 D 发 Shift+End */
    h_matrix_set(POS_LSFT, false);
    h_release(POS_LSFT);
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("HOME HOME LSFT+END LSFT+RIGHT LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.10.2-02", "同 scan：Ctrl 与 f 同 scan → 裸 PageDown（不出现 Ctrl+PageDown）", same_scan_ctrl_f) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_raw_set(POS_LCTL, true); /* raw 已有 Ctrl，但影子还没更新 */
    h_press(POS_F);
    /* 允许多余的纯修饰帧（Ctrl 事件随后到达），但不得有 LCTL+PGDN */
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *fr = h_frame(i);
        if (fr->type == FRAME_KBD && fr->keys[0] == KC_PGDN && (fr->mods & MOD_MASK_CTRL))
            h_fail("Ctrl+f 发成了 Ctrl+PageDown（修饰未清）");
    }
    h_press(POS_LCTL);
    h_release(POS_F);
    h_release(POS_LCTL);
}

TEST("H-2.10.2-03", "同 scan：Shift 与 v 同 scan → 进 VLINE（不是字符选）", same_scan_shift_v) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_raw_set(POS_LSFT, true); /* raw 已有 Shift，影子还没有 */
    h_press(POS_V);
    h_press(POS_LSFT);
    h_release(POS_V);
    h_release(POS_LSFT);
    /* 若补判正确：V = Shift+v = 行选 */
    EXPECT_LAYER(1u << L_VLINE);
    H_CHECK(h_has_chord_since(0, MOD_BIT_LSHIFT, KC_END));
}
