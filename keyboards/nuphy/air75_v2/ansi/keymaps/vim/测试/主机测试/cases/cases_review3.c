/*
 * 第三轮复审补漏：
 *  - QK_KB 重识别 press/release 成对（Mac F3 consumer 不残留按下）；
 *  - 鼠标修饰键退出回 Insert 的会话补偿（打字 + Esc 补 Left）；
 *  - VLINE 鼠标往返后 y 回位；
 *  - 3dl 带 count；
 *  - VLINE Shift+4/6 与 $/^ 的区分（普通 4/6 是 count，Shift+4/6 是空操作）。
 */
#include "cases.h"

/* Mac F3 = MAC_TASK（QK_KB 原厂码）：press/release 成对交原厂，不残留按下、无宿主帧 */
TEST("H-R3-01", "Mac F3 原厂码：press/release 成对交原厂、不残留按下", r3_qk_kb_pair) {
    SETUP_MAC();
    EXPECT_INSERT();
    int before = h_kb_handled_count();
    h_sync_cursor();
    int m = h_mark();
    h_press(POS_F3); /* Mac BASE (0,3) = MAC_TASK */
    H_CHECK(h_kb_handled_count() == before + 1);
    H_CHECK(h_kb_last_pressed());
    h_release(POS_F3);
    H_CHECK(h_kb_handled_count() == before + 2);
    H_CHECK(!h_kb_last_pressed()); /* release 成对交回，不留孤儿按下 */
    EXPECT_ZERO();                 /* 原厂码不产生宿主字符帧 */
    /* 不残留 consumer 按下：所有消费键帧最终 usage=0（或根本没有帧） */
    for (int i = m; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_CONSUMER && f->usage != 0) h_fail("原厂码残留 consumer usage=0x%02X", f->usage);
    }
    EXPECT_INSERT();
}

/* 操作符层非目标键 → VIM_PASS → op_pass → vim_reparse → Mac F3（QK_KB）仍成对交原厂 */
TEST("H-R3-02", "重识别路径中的 QK_KB：VIM_PASS→reparse→F3 成对、不残留", r3_qk_kb_via_reparse) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    EXPECT_LAYER(1u << L_D_OP);
    int before = h_kb_handled_count();
    h_sync_cursor();
    h_tap(POS_F3); /* 层 9 = VIM_PASS；重识别回 NORMAL→BASE 得到 MAC_TASK */
    H_CHECK(h_kb_handled_count() == before + 2);
    H_CHECK(!h_kb_last_pressed());
    EXPECT_ZERO();
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
}

/* 进鼠标 → 修饰键退出回 Insert（会话恢复）→ 打字 → Esc 应补 Left */
TEST("H-R3-03", "鼠标修饰键退出回 Insert：会话恢复、打字+Esc 补 Left", r3_mouse_exit_insert_comp) {
    SETUP_MAC();
    EXPECT_INSERT();
    ENTER_MOUSE();
    h_press(POS_LCTL); /* 修饰键退出鼠标，回 Insert 并恢复会话 */
    EXPECT_INSERT();
    h_release(POS_LCTL);
    h_sync_cursor();
    h_tap(POS_A); /* 退出后打字：非空插入会话 */
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_ESC); /* 结束插入：补 1 个 Left */
    H_CHECK(h_count_key_press_since(m, KC_LEFT) == 1);
    EXPECT_HIGHEST(L_NORMAL);
}

/* VLINE 进入 → 鼠标往返（非 Esc 退出）→ y：选区模型恢复，Ctrl+C + Esc + Up 回位 */
TEST("H-R3-04", "VLINE 鼠标往返后 y：选区恢复、Ctrl+C+Esc+Up 回位", r3_vline_mouse_y) {
    SETUP_MAC();
    ENTER_VLINE();
    h_press(POS_RALT);
    h_tap(POS_M);
    h_release(POS_RALT);
    EXPECT_LAYER(1u << L_MOUSE);
    h_press(POS_LCTL); /* 非 Esc 退出：恢复进入鼠标前保存的选区模型 */
    EXPECT_LAYER_HAS(L_VLINE);
    h_release(POS_LCTL);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_Y);
    H_CHECK(h_count_key_press_since(m, KC_C) == 1);
    H_CHECK(h_count_key_press_since(m, KC_ESC) == 1);
    H_CHECK(h_count_key_press_since(m, KC_UP) >= 1); /* 行选 y 后 Up 回位 */
    EXPECT_HIGHEST(L_NORMAL);
}

/* 3dl 带 count：按 README §2.5.3 必须删 3 个字符：
 *   ① Delete×3；或 ② Shift+→×3 后一次 Ctrl+X。不接受「取消操作符 + 裸 Right×3」。 */
TEST("H-R3-05", "3dl 带 count：删除 3 个字符（Delete×3 或 Shift+→×3+Ctrl+X）", r3_3dl_count) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_tap(POS_D);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_L);

    int del  = h_count_key_press_since(m, KC_DELETE);
    int cx   = h_count_key_press_since(m, KC_X);
    int bare = 0, sel = 0;
    for (int i = m; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type != FRAME_KBD || f->keys[0] != KC_RGHT) continue;
        if (f->mods == 0) bare++;
        else if (f->mods == MOD_BIT_LSHIFT) sel++;
    }
    (void)bare; /* 裸 Right×3 不是删除，明确不接受 */
    bool ok = (del == 3) || (sel == 3 && cx == 1);
    H_CHECK(ok);
    EXPECT_HIGHEST(L_NORMAL);
}

/* VLINE：普通 4 是 count（j 扩 4 行）；Shift+4 是 $（空操作、不记 count） */
TEST("H-R3-06", "VLINE 普通 4 = count（4j 扩 4 行）", r3_vline_4_count) {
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
}

TEST("H-R3-07", "VLINE Shift+4 = $（空操作、不记 count：随后 j 只 1 行）", r3_vline_shift4_dollar) {
    SETUP_MAC();
    ENTER_VLINE();
    h_press(POS_LSFT);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_4);
    h_sync_cursor();
    EXPECT_ZERO(); /* $：行范围不变、不发键 */
    h_release(POS_LSFT);
    m = h_mark();
    h_tap(POS_J);
    int n = 0;
    for (int i = m; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_DOWN && f->mods == MOD_BIT_LSHIFT) n++;
    }
    H_CHECK(n == 1); /* Shift+4 不记 count */
}

TEST("H-R3-08", "VLINE 普通 6 = count（6k 向上扩 6 行）", r3_vline_6_count) {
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
}

TEST("H-R3-09", "VLINE Shift+6 = ^（空操作、不记 count：随后 k 只 1 行）", r3_vline_shift6_caret) {
    SETUP_MAC();
    ENTER_VLINE();
    h_press(POS_LSFT);
    h_sync_cursor();
    h_tap(POS_6);
    h_sync_cursor();
    EXPECT_ZERO();
    h_release(POS_LSFT);
    int m = h_mark();
    h_tap(POS_K);
    int n = 0;
    for (int i = m; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_UP && f->mods == MOD_BIT_LSHIFT) n++;
    }
    H_CHECK(n == 1);
}

/* 鼠标往返 Insert：会话保常（进入前打的字不清零），退出后 Esc 应补 Left */
TEST("H-R3-10", "鼠标往返 Insert 会话保常：打字不被丢弃、Esc 补 Left", r3_mouse_roundtrip_session) {
    SETUP_MAC();
    EXPECT_INSERT();
    h_tap(POS_A); /* 进入鼠标前已打字（非空会话） */
    h_sync_cursor();
    ENTER_MOUSE();
    h_press(POS_LCTL); /* 修饰键退出回 Insert */
    EXPECT_INSERT();
    h_release(POS_LCTL);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_ESC);
    H_CHECK(h_count_key_press_since(m, KC_LEFT) == 1); /* 会话保常 → 补 Left */
    EXPECT_HIGHEST(L_NORMAL);
}

/* Visual 纵向动作后 h/l：选区模型不可信 → y 不补 Left 回位 */
TEST("H-R3-11", "Visual 纵向动作后 h/l：y 不补 Left", r3_visual_vertical_h_y) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_J); /* 纵向扩选 */
    h_tap(POS_L); /* 再接水平 */
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_Y);
    int cc = h_find_chord_index(m, MOD_BIT_LCTRL, KC_C);
    int esc = h_find_chord_index(m, 0, KC_ESC);
    H_CHECK(cc >= 0 && esc > cc);
    int lefts = 0;
    for (int i = esc + 1; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_LEFT) lefts++;
    }
    H_CHECK(lefts == 0);
    EXPECT_HIGHEST(L_NORMAL);
}

/* Visual 词动作后 h/l：同样不补 Left */
TEST("H-R3-12", "Visual 词动作后 h/l：y 不补 Left", r3_visual_word_h_y) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_W); /* 词动作 */
    h_tap(POS_H);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_Y);
    int cc = h_find_chord_index(m, MOD_BIT_LCTRL, KC_C);
    int esc = h_find_chord_index(m, 0, KC_ESC);
    H_CHECK(cc >= 0 && esc > cc);
    int lefts = 0;
    for (int i = esc + 1; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_LEFT) lefts++;
    }
    H_CHECK(lefts == 0);
    EXPECT_HIGHEST(L_NORMAL);
}

/* Normal 带 count 按 Esc：清 count → 真 Esc → 回 Insert → 开 3s 宽限（灯光橙） */
TEST("H-R3-13", "Normal 带 count 按 Esc：真 Esc、回 Insert、灯光橙、count 清零", r3_normal_count_esc) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3); /* count=3，灯黄 */
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");         /* 真 Esc */
    EXPECT_INSERT();            /* 清 count 后按空闲规则回 Insert */
    H_CHECK(h_count_key_press_since(m, KC_ESC) == 1);
    H_CHECK(h_count_key_press_since(m, KC_LEFT) == 0);
    h_render();
    EXPECT_SIDE(128, 63, 0);  /* Insert + 3s 宽限窗：左侧灯橙（§2.1.5，2026-12-05 裁决） */
    /* 宽限窗仍在：窗内 <200ms 短按 Esc 仍发真 Esc、留 Insert */
    h_set_time(100);
    int m2 = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_INSERT();
    (void)m2;
}
