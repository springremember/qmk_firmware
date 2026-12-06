/*
 * Esc 判定 / 模式切换 / Caps / 开关（README §2.1；测试规则 §2.2.1、§2.2.2）
 *
 * 帧级断言用记号：LSFT+DOWN = 单报告和弦；HOME = 单键一按一抬；
 * 纯修饰帧写作 LSFT（按住期间宿主只收到修饰变化）。
 */
#include "cases.h"

/* ------------------------------------------------------------------------- */
/* 默认状态与开关                                                             */
/* ------------------------------------------------------------------------- */
TEST("H-2.1.4-01", "开机即 Insert：默认层 BASE，普通键直通", boot_insert) {
    SETUP_MAC();
    EXPECT_DEFAULT(L_BASE_MAC);
    EXPECT_INSERT();
    int m = h_mark();
    h_tap(POS_A);
    EXPECT_KEYS("A");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.1.4-02", "右 Alt+V 关闭 Vim 回 BASE，再开回 NORMAL，全程零字符帧", toggle_vim) {
    SETUP_MAC();
    int m = h_mark();
    VIM_TOGGLE(); /* 默认开启 → 关闭 */
    EXPECT_INSERT();
    EXPECT_ZERO();
    VIM_TOGGLE(); /* 关闭 → 开启 NORMAL */
    EXPECT_LAYER(1u << L_NORMAL);
    EXPECT_ZERO();
    (void)m;
    /* 关闭后普通字符恢复 */
    VIM_TOGGLE();
    int m2 = h_mark();
    h_tap(POS_A);
    EXPECT_KEYS("A");
    (void)m2;
}

/* ------------------------------------------------------------------------- */
/* Insert 侧 Esc                                                              */
/* ------------------------------------------------------------------------- */
TEST("H-2.1.2-01", "Insert 宽限外 Esc：进 Normal，宿主零帧", esc_insert_normal) {
    SETUP_MAC();
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.1.2-01b", "Insert 长按 Esc 5s 仍是进 Normal 零帧", esc_insert_long) {
    SETUP_MAC();
    h_press(POS_ESC);
    h_advance(5000);
    int m = h_mark();
    h_release(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.1.2-04", "Normal 空闲 Esc：发真 Esc、进 Insert、开 3s 窗", esc_normal_idle) {
    SETUP_MAC();
    ENTER_NORMAL();
    EXPECT_LAYER(1u << L_NORMAL);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_INSERT();
    (void)m;
    /* 窗口内再按短 Esc：仍发真 Esc、留 Insert */
    h_set_time(100);
    m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.1.2-02", "Insert 窗内 199ms：发真 Esc、留 Insert", esc_window_199) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_ESC); /* 进 Insert，开窗 */
    h_sync_cursor();
    int m = h_mark();
    h_press(POS_ESC);
    h_advance(199);
    h_release(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.1.2-03", "Insert 窗内 200ms（含边界）：进 Normal、零帧、清窗", esc_window_200) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_ESC); /* 进 Insert */
    h_sync_cursor();
    int m = h_mark();
    h_press(POS_ESC);
    h_advance(200);
    h_release(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.1.2-08", "宽限窗 2999ms 仍在窗内，3000ms 过期", esc_window_3s) {
    /* 2999：窗内 → 短按发真 Esc、留 Insert */
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_ESC);
    h_sync_cursor();
    h_set_time(2999);
    int m = h_mark();
    h_press(POS_ESC);
    h_advance(1); /* 3000 前 release？这里 release 时刻恰 3000，判定应按 press 时状态 */
    h_release(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_INSERT();
    (void)m;

    /* 3000：窗口过期 → 按 Insert 规则进 Normal、零帧 */
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_ESC);
    h_sync_cursor();
    h_set_time(3000);
    m = h_mark();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.1.2-09", "32 位计时回绕：窗内判定不受 65.5s 回绕影响", esc_window_wrap) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_set_time(0xFFFFF000u);
    h_tap(POS_ESC); /* 开窗，起点接近回绕 */
    h_set_time(0x00000100u); /* 回绕后 512ms */
    int m = h_mark();
    h_press(POS_ESC);
    h_release(POS_ESC);
    EXPECT_KEYS("ESC"); /* 512ms < 3000 → 仍在窗内 */
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* Visual / VLINE / 操作符                                                     */
/* ------------------------------------------------------------------------- */
TEST("H-2.1.2-05", "Visual Esc：退选区回 Normal，Esc + Left（清选中）", esc_visual) {
    SETUP_MAC();
    ENTER_VISUAL();
    EXPECT_LAYER(1u << L_VISUAL);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC LEFT"); /* §2.1.2 2026-12-06：Visual 退出补 Left 清宿主选中 */;
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.1.2-06", "VLINE Esc：退选区回 Normal，Esc + Left（清选中）", esc_vline) {
    SETUP_MAC();
    ENTER_VLINE();
    EXPECT_LAYER(1u << L_VLINE);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC LEFT"); /* §2.1.2 2026-12-06：VLINE 退出 Esc 后再补 Left 清宿主选中 */
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.1.2-07", "操作符层 Esc：回 NORMAL、只发 1 个 Esc、不进 Insert", esc_operator) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    EXPECT_LAYER(1u << L_D_OP);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 修饰 + Esc                                                                 */
/* ------------------------------------------------------------------------- */
TEST("H-2.1.2-06b", "Ctrl+Esc（Insert）：保留 Ctrl 发 1 个 Esc，模式不变", esc_ctrl) {
    SETUP_MAC();
    h_press(POS_LCTL);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("LCTL+ESC");
    EXPECT_INSERT();
    h_release(POS_LCTL);
    (void)m;
}

TEST("H-2.1.2-06c", "Alt+Esc（Normal）：保留 Alt 发 1 个 Esc，模式不变", esc_alt) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LALT_MAC);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("LALT+ESC");
    EXPECT_LAYER(1u << L_NORMAL);
    h_release(POS_LALT_MAC);
    (void)m;
}

TEST("H-2.1.2-14", "左 Shift+Esc（Insert）→ 宿主收到 ~（LSFT+GRAVE）", esc_lshift) {
    SETUP_MAC();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("LSFT+GRAVE");
    EXPECT_INSERT();
    h_release(POS_LSFT);
    (void)m;
}

TEST("H-2.1.2-15", "右 Shift+Esc（Insert）→ 右 Shift 被剥离，只发 GRAVE", esc_rshift) {
    SETUP_MAC();
    h_press(POS_RSFT);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("GRAVE");
    EXPECT_INSERT();
    h_release(POS_RSFT);
    (void)m;
    /* 右 Shift 不残留：随后普通字符不得带 Shift */
    m = h_mark();
    h_tap(POS_A);
    EXPECT_KEYS("A");
    (void)m;
}

TEST("H-2.1.2-58", "Normal + Shift+Esc（合并裁决）：清 Shift 发裸 ESC 并进 Insert", esc_normal_shift) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_KEYS("ESC");
    EXPECT_INSERT();
    h_release(POS_LSFT);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* Fn / 右 Alt 按住时的 Esc                                                    */
/* ------------------------------------------------------------------------- */
TEST("H-2.1.2-13", "Fn 按住时 Esc：零帧、不进入 Vim 判定", esc_with_fn) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_FN);
    EXPECT_LAYER((1u << L_BASE_MAC) | (1u << L_FN_MAC));
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    h_release(POS_FN);
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-3.3.1-13", "右 Alt 按住时 Esc：层 15 的 KC_NO → 零帧", esc_with_ralt) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_RALT);
    EXPECT_LAYER((1u << L_NORMAL) | (1u << L_FUNCTION));
    int m = h_mark();
    h_tap(POS_ESC);
    EXPECT_TOTAL_ZERO();
    h_release(POS_RALT);
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

/* ------------------------------------------------------------------------- */
/* 异常序列                                                                   */
/* ------------------------------------------------------------------------- */
TEST("H-2.1.2-11", "Esc press/release 成对吞，无孤儿 release", esc_pairing) {
    SETUP_MAC();
    h_press(POS_ESC);
    h_advance(50);
    h_release(POS_ESC);
    EXPECT_LAYER(1u << L_NORMAL);
    EXPECT_TOTAL_ZERO();
}

TEST("H-2.1.2-12", "Esc 长按期间按其它键不取消判定", esc_long_with_key) {
    SETUP_MAC();
    h_press(POS_ESC);
    h_advance(100);
    int m = h_mark();
    h_tap(POS_A); /* Insert 下正常打字 */
    EXPECT_KEYS("A");
    h_release(POS_ESC); /* 仍按 Insert 规则：进 Normal、零帧 */
    EXPECT_LAYER(1u << L_NORMAL);
    (void)m;
}

TEST("H-2.1.2-11b", "press/release 之间关闭 Vim：丢弃判定、release 仍吞", esc_toggle_between) {
    SETUP_MAC();
    h_press(POS_ESC);
    VIM_TOGGLE(); /* 关闭 Vim（右 Alt+V），Esc 仍按着 */
    int m = h_mark();
    h_release(POS_ESC);
    EXPECT_TOTAL_ZERO();
    EXPECT_INSERT();
    (void)m;
}

TEST("H-2.1.4-05", "连续开关 20 次稳定（不泄漏、不残留修饰）", toggle_20x) {
    SETUP_MAC();
    for (int i = 0; i < 10; i++) {
        VIM_TOGGLE(); /* off */
        VIM_TOGGLE(); /* on  */
    }
    EXPECT_LAYER(1u << L_NORMAL);
    EXPECT_ZERO();
    h_render();
    /* 开状态应恢复蓝灯 */
    EXPECT_SIDE(0, 0, 128);
}

/* ------------------------------------------------------------------------- */
/* Caps = Ctrl                                                                */
/* ------------------------------------------------------------------------- */
TEST("H-2.1.3-01", "Mac BASE 的 Caps 位 = 左 Ctrl（无 Caps Lock）", caps_mac) {
    SETUP_MAC();
    h_press(POS_CAPS);
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("LCTL+C");
    h_release(POS_CAPS);
    (void)m;
    /* 全程不得出现 KC_CAPS */
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (f->type == FRAME_KBD && f->keys[0] == KC_CAPS) h_fail("Caps Lock 被发送（应映射为左 Ctrl）");
    }
}

TEST("H-2.1.3-02", "Win BASE 的 Caps 位 = 左 Ctrl", caps_win) {
    SETUP_WIN();
    h_press(POS_CAPS);
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("LCTL+C");
    h_release(POS_CAPS);
    (void)m;
}

TEST("H-2.1.3-03", "Visual 下 Caps+C 是「修改选区」，不是 Ctrl+C", caps_visual_c) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_press(POS_CAPS); /* 物理 Caps → 左 Ctrl */
    int m = h_mark();
    h_tap(POS_C);
    /* 可视化 c：Ctrl+X 删选区并进 Insert */
    EXPECT_KEYS("LCTL+X");
    EXPECT_INSERT();
    h_release(POS_CAPS);
    (void)m;
}
