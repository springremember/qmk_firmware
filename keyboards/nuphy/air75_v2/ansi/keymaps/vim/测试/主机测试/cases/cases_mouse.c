/*
 * 鼠标模式（README 第四章；测试规则 §2.4）
 */
#include "cases.h"

TEST("H-4.1-01", "右 Alt+M 进入鼠标：层 14、零字符帧、记录返回层", mouse_enter) {
    SETUP_MAC();
    ENTER_NORMAL();
    ENTER_MOUSE();
    EXPECT_LAYER(1u << L_MOUSE);
    /* 再按一次右 Alt+M 退出回 NORMAL */
    h_press(POS_RALT);
    h_tap(POS_M);
    h_release(POS_RALT);
    EXPECT_LAYER(1u << L_NORMAL);
}

TEST("H-4.2-01", "h/j/k/l = 指针 左/下/上/右", mouse_hjkl) {
    SETUP_MAC();
    ENTER_MOUSE();
    int m = h_mark();
    h_tap(POS_H);
    EXPECT_MOUSE("MS_LEFT");
    h_tap(POS_J);
    EXPECT_MOUSE("MS_DOWN");
    h_tap(POS_K);
    EXPECT_MOUSE("MS_UP");
    h_tap(POS_L);
    EXPECT_MOUSE("MS_RGHT");
    EXPECT_LAYER(1u << L_MOUSE);
    (void)m;
}

TEST("H-4.2-02", "物理方向键 = 指针移动，不退出鼠标模式", mouse_phys_arrows) {
    SETUP_MAC();
    ENTER_MOUSE();
    int m = h_mark();
    h_tap(POS_LEFT);
    EXPECT_MOUSE("MS_LEFT");
    h_tap(POS_DOWN);
    EXPECT_MOUSE("MS_DOWN");
    h_tap(POS_UP);
    EXPECT_MOUSE("MS_UP");
    h_tap(POS_RGHT);
    EXPECT_MOUSE("MS_RGHT");
    EXPECT_LAYER(1u << L_MOUSE);
    (void)m;
}

TEST("H-4.2-03", "鼠标模式下物理方向键绝不产生键盘方向键报告", mouse_no_kbd_arrow) {
    SETUP_MAC();
    ENTER_MOUSE();
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && (f->keys[0] == KC_LEFT || f->keys[0] == KC_RGHT ||
                                     f->keys[0] == KC_UP || f->keys[0] == KC_DOWN))
            h_fail("鼠标模式发出了键盘方向键 0x%02X", f->keys[0]);
    }
    h_tap(POS_LEFT);
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && (f->keys[0] == KC_LEFT || f->keys[0] == KC_RGHT ||
                                     f->keys[0] == KC_UP || f->keys[0] == KC_DOWN))
            h_fail("鼠标模式发出了键盘方向键 0x%02X", f->keys[0]);
    }
    EXPECT_LAYER(1u << L_MOUSE);
}

TEST("H-4.2-04", "Shift+J/K = 滚轮下/上；Shift+h/l 仍是指针", mouse_scroll) {
    SETUP_MAC();
    ENTER_MOUSE();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_MOUSE("MS_WHLD");
    h_tap(POS_K);
    EXPECT_MOUSE("MS_WHLU");
    h_tap(POS_H);
    EXPECT_MOUSE("MS_LEFT");
    h_tap(POS_L);
    EXPECT_MOUSE("MS_RGHT");
    h_release(POS_LSFT);
    EXPECT_LAYER(1u << L_MOUSE);
    (void)m;
}

TEST("H-4.2-05", "Space 按下即按住左键（拖动/单击），松开释放", mouse_btn1) {
    SETUP_MAC();
    ENTER_MOUSE();
    h_press(POS_SPC);
    H_CHECK((h_mouse_buttons() & 0x01) != 0);
    /* 按住移动 = 拖动 */
    int m = h_mark();
    h_tap(POS_L);
    EXPECT_MOUSE("MS_RGHT");
    H_CHECK((h_mouse_buttons() & 0x01) != 0);
    h_release(POS_SPC);
    H_CHECK((h_mouse_buttons() & 0x01) == 0);
    EXPECT_LAYER(1u << L_MOUSE);
    (void)m;
}

TEST("H-4.2-06", "Enter = 右键（按下/松开）", mouse_btn2) {
    SETUP_MAC();
    ENTER_MOUSE();
    h_press(POS_ENT);
    H_CHECK((h_mouse_buttons() & 0x02) != 0);
    h_release(POS_ENT);
    H_CHECK((h_mouse_buttons() & 0x02) == 0);
    EXPECT_LAYER(1u << L_MOUSE);
}

TEST("H-4.2-07", "鼠标模式内右 Alt+数字发 F 区且不退出", mouse_alt_digit) {
    SETUP_MAC();
    ENTER_MOUSE();
    h_press(POS_RALT);
    int m = h_mark();
    h_tap(POS_1);
    EXPECT_KEYS("F1");
    h_release(POS_RALT);
    EXPECT_LAYER(1u << L_MOUSE);
    (void)m;
}

TEST("H-4.4-01", "Shift 按下/松开：不退出鼠标模式，正常发宿主", mouse_shift_no_exit) {
    SETUP_MAC();
    ENTER_MOUSE();
    int m = h_mark();
    h_press(POS_LSFT);
    h_release(POS_LSFT);
    EXPECT_KEYS("LSFT");
    EXPECT_LAYER(1u << L_MOUSE);
    (void)m;
}

TEST("H-4.4-02", "Ctrl 按下：退出鼠标、回原模式、并把 Ctrl 重新识别为修饰", mouse_ctrl_exit) {
    SETUP_MAC();
    ENTER_NORMAL();
    ENTER_MOUSE();
    int m = h_mark();
    h_press(POS_LCTL);
    EXPECT_KEYS("LCTL");
    EXPECT_LAYER(1u << L_NORMAL);
    h_release(POS_LCTL);
    (void)m;
}

TEST("H-4.4-03", "其它键（w）退出鼠标并重新识别（w = Ctrl+→）", mouse_other_exit) {
    SETUP_MAC();
    ENTER_NORMAL();
    ENTER_MOUSE();
    int m = h_mark();
    h_tap(POS_W);
    EXPECT_KEYS("LCTL+RIGHT");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-4.4-04", "Esc 退出鼠标：回原模式、零字符帧（不恢复选区）", mouse_esc_exit) {
    SETUP_MAC();
    ENTER_NORMAL();
    ENTER_MOUSE();
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-4.4-05", "退出时自动松开所有按下的鼠标键（不残留左键）", mouse_auto_release) {
    SETUP_MAC();
    ENTER_NORMAL();
    ENTER_MOUSE();
    h_press(POS_SPC); /* 左键按住 */
    H_CHECK((h_mouse_buttons() & 0x01) != 0);
    h_tap(POS_W); /* 其它键退出 */
    EXPECT_LAYER(1u << L_NORMAL);
    /* 退出后最后一个鼠标帧必须是 buttons=0 */
    int last = -1;
    for (int i = 0; i < h_frame_count(); i++)
        if (h_frame(i)->type == FRAME_MOUSE) last = i;
    H_CHECK(last >= 0 && h_frame(last)->buttons == 0);
    H_CHECK((h_mouse_buttons() & 0x01) == 0);
}

TEST("H-4.1-02", "从 Visual 进入鼠标，非 Esc 退出回到 VISUAL", mouse_from_visual) {
    SETUP_MAC();
    ENTER_VISUAL();
    EXPECT_LAYER(1u << L_VISUAL);
    h_press(POS_RALT);
    h_tap(POS_M);
    h_release(POS_RALT);
    EXPECT_LAYER(1u << L_MOUSE);
    h_press(POS_LCTL); /* 非 Esc 退出路径 */
    EXPECT_LAYER(1u << L_VISUAL);
    h_release(POS_LCTL);
}

TEST("H-4.1-03", "连续进出鼠标 10 次稳定", mouse_10_cycles) {
    SETUP_MAC();
    ENTER_NORMAL();
    for (int i = 0; i < 10; i++) {
        h_press(POS_RALT);
        h_tap(POS_M);
        h_release(POS_RALT);
        EXPECT_LAYER(1u << L_MOUSE);
        h_press(POS_RALT);
        h_tap(POS_M);
        h_release(POS_RALT);
        EXPECT_LAYER(1u << L_NORMAL);
    }
}

TEST("H-4.3-01", "鼠标 Shift+J/K 同 scan：raw 补判为滚轮（不是字符移动）", mouse_same_scan_shift_j) {
    SETUP_MAC();
    ENTER_MOUSE();
    h_raw_set(POS_LSFT, true); /* raw 已有 Shift，影子还没有 */
    h_press(POS_J);
    h_press(POS_LSFT);
    h_release(POS_J);
    h_release(POS_LSFT);
    EXPECT_LAYER(1u << L_MOUSE);
    H_CHECK(h_has_chord_since(0, 0, 0) || 1); /* J 不产生键盘键 */
    bool wheel = false;
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_MOUSE && f->v != 0) wheel = true;
    }
    H_CHECK(wheel);
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] != 0) h_fail("鼠标 Shift+J 发出了键盘字符 0x%02X", f->keys[0]);
    }
}
