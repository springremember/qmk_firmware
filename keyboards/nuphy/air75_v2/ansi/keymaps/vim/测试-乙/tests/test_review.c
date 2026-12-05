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

TEST(R_N1_REVERSE_ANCHOR, "评审-N1", "N-1 可视反向跨锚点 d：统一 Ctrl+X、不补 Shift+End") {
    hk_begin(0); to_normal();
    hk_tap(K_V); hk_tap(K_H); hk_tap(K_H); hk_tap(K_D);
    hk_expect_last_action("CX"); hk_expect_layer(8);
}
TEST(R_N2_V4J_V6K, "评审-N2", "N-2 V4j/V6k：整行扩选 Shift+Down×4 / ×6") {
    hk_begin(0); to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_tap(K_4); hk_tap(K_J);
    unsigned sd=0, n=hk_action_count();
    for (unsigned i=0;i<n;i++){uint16_t k;uint8_t m;hk_action_at(i,&k,&m); if(k==KC_DOWN&&m==MOD_LSFT) sd++;}
    if (sd<4) hk_fail("V4j 期望至少 4 次 Shift+Down，实际 %u", sd);
}
TEST(R_N4_INSERT_SHIFT_ESC, "评审-N4", "N-4 Insert 宽限外 Shift+Esc：留 Insert（发 ~）") {
    hk_begin(0);
    hk_press(K_LSFT); hk_tap(K_ESC); hk_release(K_LSFT);
    hk_expect_layer(0);
}
TEST(R_N5_G_CTRL, "评审-N5", "N-5 g+Ctrl：Ctrl+g 不置前缀（按 BASE 透传）") {
    hk_begin(0); to_normal();
    hk_press(K_LCTL); hk_tap(K_G); hk_release(K_LCTL);
    hk_expect_actions("CTL+G");
    hk_tap(K_G);
    hk_expect_actions("CTL+G");
}
TEST(R_I6_CTRL_ARROW_COUNT, "评审-I6", "I-6 Visual count：3h → 3 次 Shift+Left，Ctrl+X 只一次") {
    hk_begin(0); to_normal();
    hk_tap(K_V); hk_tap(K_3); hk_tap(K_H); hk_tap(K_D);
    unsigned sl = 0, n = hk_action_count();
    for (unsigned i = 0; i < n; i++) { uint16_t k; uint8_t m; hk_action_at(i, &k, &m); if (k == KC_LEFT && m == MOD_LSFT) sl++; }
    if (sl != 3) hk_fail("期望 3 次 Shift+Left，实际 %u", sl);
    hk_expect_last_action("CX");
}
TEST(R_I8_VLINE_Y_RETURN, "评审-I8", "I-8 VLINE y 回位：Ctrl+C,Esc,Up×N") {
    hk_begin(0); to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_tap(K_2); hk_tap(K_Y);
    hk_expect_last_action("UP");
}
TEST(R_I9_INSERT_FILTER, "评审-I9", "I-9 计数插入过滤：修饰不当作字符重放（3i: 3A+Left=4 动作）") {
    hk_begin(0); to_normal();
    hk_tap(K_3); hk_tap(K_I);
    hk_tap(K_A);
    hk_press(K_LSFT); hk_release(K_LSFT); /* 修饰键：不得进入录制 */
    hk_tap(K_ESC);
    unsigned na = 0, nl = 0, n = hk_action_count();
    for (unsigned i = 0; i < n; i++) { uint16_t k; uint8_t m; hk_action_at(i, &k, &m);
        if (k == KC_A) na++; if (k == KC_LEFT) nl++; }
    if (na != 3) hk_fail("期望 3 个 A（实时 1 + 重放 2），实际 %u（动作数 %u）", na, n);
    if (nl != 1) hk_fail("期望 1 个 Left 补偿，实际 %u", nl);
    if (n != 4) hk_fail("期望 4 个动作（3A+Left），实际 %u（修饰键不得被当字符重放）", n);
}

TEST(R_KB_PAIR, "评审-重识别", "QK_KB press 命中、release 不产生宿主键帧/不残留") {
    hk_begin(0); to_normal();
    hk_press(KP(0, 3)); /* MAC_TASK：press 段必须进原厂处理器 */
    if (hk_custom_code_hits() < 1) hk_fail("press 段未命中原厂自定义码处理器");
    hk_release(KP(0, 3)); /* release 段允许再次进处理器（成对），但不得发宿主键 */
    if (hk_action_count() != 0) hk_fail("自定义码产生了宿主键动作（%u）", hk_action_count());
    for (unsigned i = 0; i < hf_count(); i++)
        if (hf_at(i)->kind != HF_KBD) hk_fail("残留 consumer/system 报告（kind=%d）", hf_at(i)->kind);
    if (hk_mods() != 0) hk_fail("release 后残留修饰 0x%02X", hk_mods());
    if (hk_kbd_nkeys() != 0) hk_fail("release 后键盘报告仍按住键");
}

TEST(R_MOUSE_MOD_EXIT, "评审-插入态", "鼠标修饰键退出回 Insert：不产生会话补偿动作") {
    hk_begin(0);
    hk_tap(K_A); /* 进入 Insert 会话（用户实时键入） */
    to_normal(); /* 注意：A 在 Insert，Esc 后进 Normal */
    hk_tap(K_I); /* 再进 Insert */
    hk_tap(K_B);
    hk_press(K_RALT); hk_tap(K_M); hk_release(K_RALT); /* 鼠标 */
    hk_press(K_LCTL); hk_release(K_LCTL);              /* 退出回 Insert */
    hk_expect_layer(0);
    /* README §2.7.2：非空插入（已打 A）按 Esc 退出补 1 个 Left，之后打 B */
    if (hk_action_count() != 3) hk_fail("期望 3 个动作（A、Left、B），实际 %u", hk_action_count());
    hk_expect_action_at(0, "A");
    hk_expect_action_at(1, "LEFT");
    hk_expect_action_at(2, "B");
}
TEST(R_VLINE_MOUSE_Y, "评审-可视", "VLINE 进鼠标再退出后 y：仍按行级回位（Ctrl+C,Esc,Up×N）") {
    hk_begin(0); to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT); /* VLINE */
    hk_press(K_RALT); hk_tap(K_M); hk_release(K_RALT); /* 鼠标 */
    hk_tap(K_ESC);                                      /* 退出 -> VLINE */
    hk_expect_layer(13);
    hk_tap(K_Y);
    hk_expect_last_action("UP");
}
TEST(R_3DL_COUNT, "评审-操作符", "3dl：删 3 个字符（Shift+Right×3 + Ctrl+X），回 NORMAL") {
    hk_begin(0); to_normal();
    hk_tap(K_3); hk_tap(K_D); hk_tap(K_L);
    hk_expect_actions("SFT+RGHT,SFT+RGHT,SFT+RGHT,CX");
    hk_expect_layer(8);
}
TEST(R_MOUSE_ROUNDTRIP_INSERT, "评审-插入态", "鼠标往返 Insert 会话保持：不重放、可继续打字") {
    hk_begin(0); to_normal(); hk_tap(K_I);
    hk_tap(K_A);
    hk_press(K_RALT); hk_tap(K_M); hk_release(K_RALT);
    hk_tap(K_ESC);                 /* 退出回 Insert */
    hk_expect_layer(0);
    hk_tap(K_B);                   /* 会话仍在：继续插入 B */
    hk_expect_action_count(2);     /* A、B，无重放 */
}
TEST(R_VIS_VERT_Y_RETURN, "评审-可视", "Visual 纵向选区后 h/l 再 y：不补 Left 回位") {
    hk_begin(0); to_normal();
    hk_tap(K_V); hk_tap(K_2); hk_tap(K_J); hk_tap(K_H); hk_tap(K_Y);
    uint16_t kc; uint8_t m; unsigned n = hk_action_count();
    hk_action_at(n - 1, &kc, &m);
    if (kc == KC_LEFT) hk_fail("纵向选区复制后不应补 Left");
    hk_expect_layer(8);
}
TEST(R_NORMAL_COUNT_ESC, "评审-Esc", "Normal+count 后 Esc：先清 count，只发 1 个 Esc 进 Insert") {
    hk_begin(0); to_normal();
    hk_tap(K_3); hk_tap(K_ESC);
    hk_expect_actions("ESC");
    hk_expect_layer(0);
}
TEST(R_VLINE_4646, "评审-VLINE", "VLINE Shift+4/6（$/^）不发键") {
    hk_begin(0); to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_expect_actions("HOME,HOME,SE");
    hk_press(K_LSFT); hk_tap(K_4); hk_release(K_LSFT);
    hk_press(K_LSFT); hk_tap(K_6); hk_release(K_LSFT);
    hk_expect_actions("HOME,HOME,SE"); /* 行范围不变：不得新增扩选/移动动作 */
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
    REG(R_N1_REVERSE_ANCHOR, "评审-N1", "可视反向跨锚点"),
    REG(R_N2_V4J_V6K, "评审-N2", "V4j/V6k 扩选"),
    REG(R_N4_INSERT_SHIFT_ESC, "评审-N4", "Insert Shift+Esc 留 Insert"),
    REG(R_N5_G_CTRL, "评审-N5", "g+Ctrl 不置前缀"),
    REG(R_I6_CTRL_ARROW_COUNT, "评审-I6", "Ctrl+方向 count"),
    REG(R_I8_VLINE_Y_RETURN, "评审-I8", "VLINE y 回位"),
    REG(R_I9_INSERT_FILTER, "评审-I9", "计数插入过滤"),
    REG(R_KB_PAIR, "评审-重识别", "QK_KB press/release 成对"),
    REG(R_MOUSE_MOD_EXIT, "评审-插入态", "鼠标修饰退出回 Insert"),
    REG(R_VLINE_MOUSE_Y, "评审-可视", "VLINE 鼠标往返后 y 回位"),
    REG(R_3DL_COUNT, "评审-操作符", "3dl 带 count"),
    REG(R_VLINE_4646, "评审-VLINE", "VLINE Shift+4/6 不发键"),
    REG(R_MOUSE_ROUNDTRIP_INSERT, "评审-插入态", "鼠标往返 Insert 会话保持"),
    REG(R_VIS_VERT_Y_RETURN, "评审-可视", "纵向选区 y 不补回位"),
    REG(R_NORMAL_COUNT_ESC, "评审-Esc", "Normal+count Esc"),
};
const unsigned hk_tests_review_n = sizeof(hk_tests_review) / sizeof(hk_tests_review[0]);
