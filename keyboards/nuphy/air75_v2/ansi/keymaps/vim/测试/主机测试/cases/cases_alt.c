/*
 * 右 Alt 功能层（FUNCTION 15）与原厂 Fn（README §3；测试规则 §2.3）
 */
#include "cases.h"

/* ------------------------------------------------------------------------- */
/* 入口与独占                                                                 */
/* ------------------------------------------------------------------------- */
TEST("H-3.1-01", "按住右 Alt 位：layer_on(15)，不产生 RALT/RGUI", alt_intercept) {
    SETUP_MAC();
    int m = h_mark();
    h_press(POS_RALT);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER_HAS(L_FUNCTION);
    EXPECT_HIGHEST(L_FUNCTION);
    h_release(POS_RALT);
    EXPECT_INSERT();
    EXPECT_TOTAL_ZERO();
    (void)m;
    /* 全程不得出现 RGUI（Mac BASE 的键码）或 RALT */
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && (f->mods & (MOD_BIT_RGUI | MOD_BIT_RALT)))
            h_fail("右 Alt 位产生了 RGUI/RALT 修饰（应被拦截）");
    }
}

TEST("H-3.3.1-02", "右 Alt+1..0 → F1..F10；-/= → F11/F12", alt_fkeys) {
    SETUP_MAC();
    h_press(POS_RALT);
    int m = h_mark();
    h_tap(POS_1);
    EXPECT_KEYS("F1");
    h_tap(POS_0);
    EXPECT_KEYS("F10");
    h_tap(POS_MINS);
    EXPECT_KEYS("F11");
    h_tap(POS_EQL);
    EXPECT_KEYS("F12");
    h_release(POS_RALT);
    (void)m;
}

TEST("H-3.3.1-03", "右 Alt+方向键：←/→ 音量，↑/↓ 亮度", alt_media) {
    SETUP_MAC();
    h_press(POS_RALT);
    int m = h_mark();
    h_tap(POS_LEFT);
    EXPECT_KEYS("VOLD");
    h_tap(POS_RGHT);
    EXPECT_KEYS("VOLU");
    h_tap(POS_UP);
    EXPECT_KEYS("BRIU");
    h_tap(POS_DOWN);
    EXPECT_KEYS("BRID");
    h_release(POS_RALT);
    (void)m;
}

TEST("H-3.3.1-04", "右 Alt+Space/Q/W/R/T：自定义功能码（宿主零字符帧）", alt_custom) {
    SETUP_MAC();
    h_press(POS_RALT);
    int m = h_mark();
    h_tap(POS_SPC); /* BAT_SHOW */
    h_tap(POS_Q);   /* LNK_BLE1 */
    h_tap(POS_W);   /* LNK_BLE2 */
    h_tap(POS_E);   /* LNK_BLE3（2026-12-06 裁决：Q/W/E/R） */
    h_tap(POS_R);   /* LNK_RF */
    h_tap(POS_T);   /* 空：零帧 */
    EXPECT_ZERO();
    /* 真实路径断言：Q/W/R/T 的 LNK_* 必须到达原厂处理链（否则真机切换无效） */
    H_CHECK(h_kb_last_keycode() == LNK_RF);
    H_CHECK(h_kb_handled_count() >= 4);
    EXPECT_LAYER_HAS(L_FUNCTION);
    EXPECT_HIGHEST(L_FUNCTION);
    h_release(POS_RALT);
    (void)m;
}

TEST("H-3.3.2-01", "右 Alt 按住 h/d/c/y/Esc/F 行/Enter：全部吞掉、零帧", alt_exclusive) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_RALT);
    int m = h_mark();
    h_tap(POS_H);
    h_tap(POS_D);
    h_tap(POS_C);
    h_tap(POS_Y);
    h_tap(POS_ESC);
    h_tap(POS_F1);
    h_tap(POS_ENT);
    EXPECT_ZERO();
    EXPECT_LAYER_HAS(L_NORMAL);
    EXPECT_LAYER_HAS(L_FUNCTION);
    EXPECT_HIGHEST(L_FUNCTION);
    h_release(POS_RALT);
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
    (void)m;
}

TEST("H-3.3.3-01", "右 Alt+V 开关：关后仍按着右 Alt，后续按键走 BASE", alt_toggle_boundary) {
    SETUP_MAC();
    h_press(POS_RALT);
    h_tap(POS_V); /* 关闭 Vim → layer_move(BASE) 清掉 15 */
    EXPECT_INSERT();
    /* 右 Alt 还按着，但层 15 已被清：此时 h 应正常键入 */
    int m = h_mark();
    h_tap(POS_H);
    EXPECT_KEYS("H");
    h_release(POS_RALT); /* layer_off(15) 空操作 */
    EXPECT_INSERT();
    (void)m;
}

TEST("H-3.3.3-02", "左 Alt + V 保持宿主原生（不触发开关）", alt_left_native) {
    SETUP_MAC();
    h_press(POS_LALT_MAC);
    int m = h_mark();
    h_tap(POS_V);
    EXPECT_KEYS("LALT+V");
    EXPECT_INSERT();
    h_release(POS_LALT_MAC);
    (void)m;
}

TEST("H-3.3.1-06", "右 Alt+M 进入鼠标模式（记录返回层，不输出 M）", alt_mouse_enter) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_RALT);
    int m = h_mark();
    h_tap(POS_M);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_MOUSE);
    h_release(POS_RALT);
    EXPECT_LAYER(1u << L_MOUSE);
    (void)m;
    /* 再按右 Alt+M 退出回 NORMAL */
    h_press(POS_RALT);
    h_tap(POS_M);
    h_release(POS_RALT);
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
}

/* ------------------------------------------------------------------------- */
/* 原厂 Fn（VIM_FN）                                                          */
/* ------------------------------------------------------------------------- */
TEST("H-3.4-01", "模式层 Fn 位：按下 layer_move(BASE)+layer_on(Fn)，松开回模式层", vim_fn) {
    SETUP_MAC();
    ENTER_NORMAL();
    int m = h_mark();
    h_press(POS_FN);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER_HAS(L_BASE_MAC);
    EXPECT_LAYER_HAS(L_FN_MAC);
    h_tap(POS_1); /* 原厂 Fn 层：1 → LNK_BLE1（自定义码，零字符帧） */
    EXPECT_ZERO();
    h_release(POS_FN);
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
    (void)m;
}

TEST("H-3.4-02", "Fn+M（原厂侧灯层）：BASE+Fn+侧灯层，松开顺序正确", vim_fn_side_layer) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_FN);
    EXPECT_LAYER_HAS(L_BASE_MAC);
    EXPECT_LAYER_HAS(L_FN_MAC);
    h_press(POS_M); /* Fn 层 (4,8) = MO(4) */
    EXPECT_LAYER_HAS(L_BASE_MAC);
    EXPECT_LAYER_HAS(L_FN_MAC);
    EXPECT_LAYER_HAS(L_SIDE);
    h_release(POS_M);
    EXPECT_LAYER_HAS(L_BASE_MAC);
    EXPECT_LAYER_HAS(L_FN_MAC);
    h_release(POS_FN);
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
}

TEST("H-3.4-03", "Fn 临时切换不清 count（3 → Fn → 松开 → j 仍 3 次）", vim_fn_keeps_count) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_press(POS_FN);
    h_release(POS_FN);
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_KEYS("DOWN DOWN DOWN");
    (void)m;
}

TEST("H-3.4-04", "Fn 按住时 Esc：零帧（X-01）", vim_fn_esc) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_FN);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER_HAS(L_BASE_MAC);
    EXPECT_LAYER_HAS(L_FN_MAC);
    h_release(POS_FN);
    (void)m;
}

TEST("H-3.5-01", "Fn 按住期间关闭 Vim：松开后回 BASE（不回模式层）", vim_fn_toggle_off) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_FN);
    VIM_TOGGLE(); /* 关闭 Vim（右 Alt+V） */
    h_release(POS_FN);
    EXPECT_INSERT();
}

TEST("H-3.6-01", "右 Shift+数字：Insert 下是宿主 Shift 符号，不发 F 区", rshift_digit_insert) {
    SETUP_MAC();
    h_press(POS_RSFT);
    int m = h_mark();
    h_tap(POS_1);
    EXPECT_KEYS("RSFT+1");
    h_release(POS_RSFT);
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_F1) h_fail("右 Shift+1 误发 F1");
    }
    (void)m;
}

TEST("H-3.6-02", "Normal 下右 Shift+数字：零帧（Shift 符号被吞）", rshift_digit_normal) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_RSFT);
    int m = h_mark();
    h_tap(POS_1);
    EXPECT_ZERO();
    h_release(POS_RSFT);
    (void)m;
}

TEST("H-3.3.1-13", "右 Alt 按住时 F 行 KC_NO：零帧（F 区只走右 Alt+数字）", alt_frow_no) {
    SETUP_MAC();
    h_press(POS_RALT);
    int m = h_mark();
    h_tap(POS_F1);
    h_tap(POS_F12);
    EXPECT_ZERO();
    h_release(POS_RALT);
    (void)m;
}

TEST("H-2.1.4-03", "右 Alt+数字在任何模式都优先发 F 区（Normal 下）", alt_digit_normal) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_RALT);
    int m = h_mark();
    h_tap(POS_1);
    EXPECT_KEYS("F1");
    EXPECT_LAYER_HAS(L_NORMAL);
    EXPECT_LAYER_HAS(L_FUNCTION);
    EXPECT_HIGHEST(L_FUNCTION);
    h_release(POS_RALT);
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
    (void)m;
}
