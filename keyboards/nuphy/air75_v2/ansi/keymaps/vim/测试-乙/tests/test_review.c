/* 第 8 步评审补测：g 前缀边界、自定义码重识别、插入态进出鼠标、raw 缺失回退、可视大跨度 */
#include "test_common.h"

static void to_normal(void) { hk_tap(K_ESC); hk_expect_layer(8); }

TEST(R_G_J, "评审-g前缀", "g 后接方向键 j：不触发 Ctrl+Home，按 Normal 执行") {
    hk_begin(0); to_normal();
    hk_tap(K_G); hk_tap(K_J);
    hk_expect_actions("DOWN"); hk_expect_layer(8);
}

TEST(R_G_SHIFT_G, "评审-g前缀", "g,G：不触发 gg，Shift+G 走 G（Ctrl+End）") {
    hk_begin(0); to_normal();
    hk_tap(K_G);
    hk_press(K_LSFT); hk_tap(K_G); hk_release(K_LSFT);
    hk_expect_actions("CTL+END"); hk_expect_layer(8);
}

TEST(R_INSERT_FN_ESC, "评审-Esc", "Insert 下原厂 Fn+Esc 零帧（X-01）") {
    hk_begin(0);
    hk_press(K_FN); hk_tap(K_ESC); hk_expect_zero_frames(); hk_release(K_FN);
}

TEST(R_OP_CUSTOM_REPARSE, "评审-重识别", "操作符层遇到原厂自定义码：回 NORMAL 并重识别（MAC_TASK）") {
    hk_begin(0); to_normal();
    hk_tap(K_D);
    hk_tap(KP(0, 3)); /* 层 9 该格为透传标记码；回 NORMAL 后应落到 BASE 的 MAC_TASK */
    hk_expect_layer(8);
    if (hk_custom_code_hits() < 1) hk_fail("自定义码未到达原厂处理器（重识别失败）");
    if (hk_last_custom_code() != MAC_TASK) hk_fail("期望 MAC_TASK，实际 0x%04X", hk_last_custom_code());
}

TEST(R_MOUSE_CUSTOM_REPARSE, "评审-重识别", "鼠标模式遇到原厂自定义码：退出并重识别") {
    hk_begin(0); to_normal();
    hk_press(K_RALT); hk_tap(K_M); hk_release(K_RALT);
    hk_tap(KP(0, 3));
    hk_expect_layer(8);
    if (hk_custom_code_hits() < 1) hk_fail("鼠标退出后未重识别自定义码");
    if (hk_last_custom_code() != MAC_TASK) hk_fail("期望 MAC_TASK，实际 0x%04X", hk_last_custom_code());
}

TEST(R_INSERT_MOUSE, "评审-插入态", "非空插入中进鼠标再退出：不重放旧文本、回 Insert") {
    hk_begin(0); to_normal();
    hk_tap(K_I);
    hk_tap(K_A); hk_tap(K_B);          /* 用户实时打的 1 遍 */
    hk_press(K_RALT); hk_tap(K_M); hk_release(K_RALT); /* 进鼠标 */
    hk_tap(K_ESC);                      /* 退出 → 回 Insert（进入前模式） */
    hk_expect_layer(0);
    unsigned n = hk_action_count();     /* 只应有 A、B 两个动作，退出不得重放 */
    if (n != 2) hk_fail("退出后动作数 %u（期望 2：A、B，不得重放旧文本）", n);
}

TEST(R_INSERT_COUNT_MOUSE, "评审-插入态", "count 插入（3i）中进鼠标再退出：不重放、count 不被消费") {
    hk_begin(0); to_normal();
    hk_tap(K_3); hk_tap(K_I);
    hk_tap(K_A);
    hk_press(K_RALT); hk_tap(K_M); hk_release(K_RALT);
    hk_tap(K_ESC);
    hk_expect_layer(0);
    if (hk_action_count() != 1) hk_fail("退出时发生了重放/额外动作（动作数 %u，期望 1）", hk_action_count());
}

TEST(R_VIS_YANK_SPAN, "评审-可视", "可视 y 水平大跨度（10）：右端补 Left×10 回位") {
    hk_begin(0); to_normal();
    hk_tap(K_V);
    hk_tap(K_9); hk_tap(K_L);   /* 水平扩选 9 列（纵向/词动作按 §2.3.3 不补回位） */
    hk_tap(K_Y);
    unsigned left = 0, n = hk_action_count();
    for (unsigned i = 0; i < n; i++) { uint16_t kc; uint8_t m; hk_action_at(i, &kc, &m); if (kc == KC_LEFT && m == 0) left++; }
    if (left != 10) hk_fail("期望 10 个裸 Left 回位，实际 %u（动作数 %u）", left, n);
    hk_expect_layer(8);
}

TEST(R_VIS_YANK_REVERSE, "评审-可视", "vh 反向跨锚点：活动端在左，不补 Left 回位") {
    hk_begin(0); to_normal();
    hk_tap(K_V);
    hk_tap(K_H); hk_tap(K_H);   /* 反向移动，活动端在左 */
    hk_tap(K_Y);
    uint16_t kc; uint8_t m;
    unsigned n = hk_action_count();
    hk_action_at(n - 1, &kc, &m);
    if (kc == KC_LEFT) hk_fail("反向选区复制后不应补 Left（实际最后动作 Left）");
    hk_expect_layer(8);
}

TEST(R_RAW_MISSING, "评审-同scan", "无矩阵几何（raw 不可用）时退回影子语义：dd 仍按无 Shift") {
    hk_begin(0); to_normal();
    hk_raw_disable(true);
    hk_raw_set(K_LSFT, true); /* 无效：raw 不可用 */
    hk_tap(K_D); hk_tap(K_D);
    hk_expect_layer(8);
    hk_expect_last_action("CX");
    hk_raw_disable(false);
}

TEST(R_RAW_PRESENT, "评审-同scan", "有 raw 几何时 Shift 同 scan 补判：d 按 D（d$）") {
    hk_begin(0); to_normal();
    hk_raw_set(K_LSFT, true); /* 物理已按下，事件尚未处理 */
    hk_tap(K_D);
    hk_expect_actions("SE,CX");
    hk_raw_set(K_LSFT, false);
}

const hk_test_t hk_tests_review[] = {
    REG(R_G_J, "评审-g前缀", "g 后接 j"),
    REG(R_G_SHIFT_G, "评审-g前缀", "g 后接 Shift+G"),
    REG(R_INSERT_FN_ESC, "评审-Esc", "Insert 下 Fn+Esc 零帧"),
    REG(R_OP_CUSTOM_REPARSE, "评审-重识别", "操作符层自定义码重识别"),
    REG(R_MOUSE_CUSTOM_REPARSE, "评审-重识别", "鼠标模式自定义码重识别"),
    REG(R_INSERT_MOUSE, "评审-插入态", "插入态进出鼠标不重放"),
    REG(R_INSERT_COUNT_MOUSE, "评审-插入态", "count 插入进出鼠标"),
    REG(R_VIS_YANK_SPAN, "评审-可视", "可视 y 大跨度回位"),
    REG(R_VIS_YANK_REVERSE, "评审-可视", "可视 y 反向跨锚点"),
    REG(R_RAW_MISSING, "评审-同scan", "raw 缺失退回影子"),
    REG(R_RAW_PRESENT, "评审-同scan", "raw 存在同 scan 补判"),
};
const unsigned hk_tests_review_n = sizeof(hk_tests_review) / sizeof(hk_tests_review[0]);
