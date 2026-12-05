/*
 * 第 8 步评审补漏用例（README §2.9 / §2.2.1 / §2.7.3 / §3.4 / §4.1 / §2.3.3 / §2.5）
 *
 *  - g 前缀后接方向键 / Shift+G 的重识别；
 *  - 原厂 QK_KB 自定义码在操作符层 / 鼠标模式下的分支顺序；
 *  - Insert（含 count-insert）进鼠标再退出；
 *  - Insert 下原厂 Fn+Esc（不进 Vim 判定）；
 *  - Visual y 跨度 ≥10 的回位、vh 反向跨锚点；
 *  - cj / ck 补空行。
 */
#include "cases.h"

/* g 后接物理方向键：前缀丢弃，方向键按 Normal 语义执行 */
TEST("H-GAP-01", "g 后按方向键：前缀丢弃，方向键正常生效", gap_g_arrow) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_G);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_RGHT);
    EXPECT_KEYS("RIGHT");
    EXPECT_LAYER(1u << L_NORMAL);
    H_CHECK(h_count_key_press_since(m, KC_HOME) == 0); /* 不得误发 Ctrl+Home */
}

/* g 后接 Shift+G：回原模式并把 G 当新命令（Ctrl+End） */
TEST("H-GAP-02", "g 后按 Shift+G：按 G 重识别（Ctrl+End），不是 gg", gap_g_shift_g) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_G);
    h_press(POS_LSFT);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_G);
    h_release(POS_LSFT);
    EXPECT_KEYS("LCTL+END");
    EXPECT_LAYER(1u << L_NORMAL);
    H_CHECK(h_count_key_press_since(m, KC_HOME) == 0);
}

/* 操作符层非目标键：走真实 VIM_PASS → op_pass → vim_reparse 路径（z 在 Normal 是 KC_NO） */
TEST("H-GAP-03", "操作符层非目标键：真实 VIM_PASS→op_pass→vim_reparse 后吞掉", gap_kb_operator) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    EXPECT_LAYER(1u << L_D_OP);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_Z); /* 层 9 = VIM_PASS → op_pass 重识别回 NORMAL → z 被吞 */
    EXPECT_ZERO();
    EXPECT_HIGHEST(L_NORMAL);
    EXPECT_LAYER_HAS(L_NORMAL);
    (void)m;
}

/* 原厂 QK_KB 经「原厂处理链」：Fn 层 1 → LNK_BLE1，由 process_record_kb 消费 */
TEST("H-GAP-03b", "QK_KB 经原厂链处理（Fn+1：LNK_BLE1 被原厂消费）", gap_kb_chain) {
    SETUP_MAC();
    EXPECT_INSERT();
    h_press(POS_FN); /* 原厂 Fn（MO(1)） */
    EXPECT_LAYER_HAS(L_FN_MAC);
    h_sync_cursor();
    h_tap(POS_1); /* Fn 层 (1,1) = LNK_BLE1 */
    EXPECT_ZERO();
    EXPECT_LAYER_HAS(L_FN_MAC);
    H_CHECK(h_kb_last_keycode() == LNK_BLE1);
    H_CHECK(h_kb_handled_count() >= 1);
    h_release(POS_FN);
    EXPECT_INSERT();
}

/* 原厂 QK_KB 自定义码：鼠标模式下按「其它键」退出并交回原厂，原码不得被吞 */
TEST("H-GAP-04", "QK_KB 在鼠标模式：退出鼠标、交回原厂码、零字符帧", gap_kb_mouse) {
    SETUP_MAC();
    EXPECT_INSERT();
    ENTER_MOUSE();
    EXPECT_LAYER(1u << L_MOUSE);
    h_sync_cursor();
    h_dispatch_keycode(POS_Q, LNK_BLE1, true);
    h_dispatch_keycode(POS_Q, LNK_BLE1, false);
    EXPECT_ZERO();      /* 原厂码不产生宿主字符帧 */
    EXPECT_INSERT();    /* 已退出鼠标，回进入前模式（Insert） */
    H_CHECK(h_kb_last_keycode() == LNK_BLE1); /* 原厂码交回原厂链，不被吞 */
}

/* Insert → 鼠标 → Esc 退出：回 Insert，退出零帧 */
TEST("H-GAP-05", "Insert 进鼠标再 Esc 退出：回 Insert、零帧", gap_insert_mouse_exit) {
    SETUP_MAC();
    EXPECT_INSERT();
    ENTER_MOUSE();
    EXPECT_LAYER(1u << L_MOUSE);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_INSERT();
}

/* count-insert → 鼠标 → Esc：未完成录制丢弃，退出后不重放文本 */
TEST("H-GAP-06", "count-insert 进鼠标再退出：未完成录制丢弃、不重放", gap_count_insert_mouse) {
    SETUP_MAC();
    h_tap(POS_3);
    h_tap(POS_I);
    h_tap(POS_X); /* 已实时输入 1 个字符 */
    ENTER_MOUSE();
    EXPECT_LAYER(1u << L_MOUSE);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_INSERT();
    H_CHECK(h_count_key_press_since(m, KC_X) == 0); /* 退出后不得补重放 */
}

/* Insert（BASE）下原厂 Fn+Esc：按住 Fn 时 Esc 完全归键盘、零帧（X-01） */
TEST("H-GAP-07", "Insert 下原厂 Fn+Esc：零帧、不进 Vim 判定", gap_insert_fn_esc) {
    SETUP_MAC();
    EXPECT_INSERT();
    h_press(POS_FN); /* BASE 的 Fn 位 = MO(1)，原厂 Fn */
    EXPECT_LAYER_HAS(L_FN_MAC);
    h_sync_cursor();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO(); /* X-01：Fn 按住时 Esc 零帧 */
    EXPECT_LAYER_HAS(L_FN_MAC);
    h_release(POS_FN);
    EXPECT_INSERT();
}

/* Visual y：跨度 ≥10 时补 Left×(hi−lo) 回位 */
TEST("H-GAP-08", "Visual y 跨度 ≥10：Ctrl+C + Esc + Left≥10 回位", gap_visual_y_span) {
    SETUP_MAC();
    ENTER_VISUAL();
    for (int i = 0; i < 12; i++) h_tap(POS_L); /* 扩选 12 列 */
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_Y);
    H_CHECK(h_find_chord_index(m, MOD_BIT_LCTRL, KC_C) >= 0);
    H_CHECK(h_count_key_press_since(m, KC_ESC) == 1);
    int lefts = h_count_key_press_since(m, KC_LEFT);
    H_CHECK(lefts >= 10);
    EXPECT_LAYER(1u << L_NORMAL);
}

/* vh 反向跨锚点：活动端到左侧，y 后不补 Left（只 Ctrl+C + Esc） */
TEST("H-GAP-09", "vh 反向跨锚点：y 后不补 Left 回位", gap_vh_reverse_y) {
    SETUP_MAC();
    ENTER_VISUAL();
    for (int i = 0; i < 3; i++) h_tap(POS_H); /* 反向跨过锚点 */
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_Y);
    int cc = h_find_chord_index(m, MOD_BIT_LCTRL, KC_C);
    int esc = h_find_chord_index(m, 0, KC_ESC);
    H_CHECK(cc >= 0);
    H_CHECK(esc >= 0 && esc > cc); /* 先 Ctrl+C 再 Esc */
    int lefts = 0;
    for (int i = esc + 1; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_LEFT) lefts++;
    }
    H_CHECK(lefts == 0);
    EXPECT_LAYER(1u << L_NORMAL);
}

/* cj：改到下一行（含本行），删完补空行（Shift+Enter,←），进 Insert */
TEST("H-GAP-10", "cj：行级修改、补空行、进 Insert", gap_cj) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_C);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_J);
    EXPECT_INSERT();
    H_CHECK(h_find_chord_index(m, MOD_BIT_LCTRL, KC_X) >= 0); /* 一次删除 */
    int cx = h_find_chord_index(m, MOD_BIT_LCTRL, KC_X);
    int sen = h_find_chord_index(m, MOD_BIT_LSHIFT, KC_ENTER);
    int left = h_find_chord_index(m, 0, KC_LEFT);
    H_CHECK(sen > cx);       /* 删完才补空行 */
    H_CHECK(left > sen);     /* 空行后光标左移 */
    H_CHECK(h_count_key_press_since(m, KC_X) == 1);
    /* 不得出现 Shift+↑（向上选择约束） */
    H_CHECK(h_find_chord_index(m, MOD_BIT_LSHIFT, KC_UP) < 0);
}

/* ck：改到上一行，必须先用裸 Up 到上一行行首，再向下选；补空行、进 Insert */
TEST("H-GAP-11", "ck：裸 Up 后向下选、补空行、不出现 Shift+Up", gap_ck) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_C);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_K);
    EXPECT_INSERT();
    H_CHECK(h_find_chord_index(m, MOD_BIT_LCTRL, KC_X) >= 0);
    H_CHECK(h_find_chord_index(m, 0, KC_UP) >= 0);           /* 裸 Up 必须有 */
    H_CHECK(h_find_chord_index(m, MOD_BIT_LSHIFT, KC_UP) < 0); /* 不能先 Shift+Up */
    int sen = h_find_chord_index(m, MOD_BIT_LSHIFT, KC_ENTER);
    int left = h_find_chord_index(m, 0, KC_LEFT);
    H_CHECK(sen >= 0 && left > sen);
}
