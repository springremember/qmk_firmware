/*
 * B 版测试代码 —— 操作符 / 可视 / 行选
 * 依据 README §2.3-§2.5 §2.6 §2.8.4；合并规则 §3.1（X-06 yy 含 Up×N、X-02 dl 两法均可）。
 * 键数预算（§5.5）：dd=N+4、dj=N+5、dk=2N+5、cc=N+6、yy=2N+5。
 */
#include "test_common.h"

static void to_normal(void) {
    hk_tap(K_ESC);
    hk_expect_layer(8);
    hk_expect_zero_frames();
}

/* ---------------- 删除操作符 ---------------- */
TEST(H_OP_DD, "主机-操作符", "dd（N=1）= Home,Home,Shift+End,Shift+→,Ctrl+X（5 动作）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_expect_layer(9);
    hk_tap(K_D);
    hk_expect_actions("HOME,HOME,SE,SR,CX");
    hk_expect_action_count(5);
    hk_expect_layer(8);
}

TEST(H_OP_3DD, "主机-操作符", "3dd = N+4=7 动作，只一次删除") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3);
    hk_tap(K_D);
    hk_tap(K_D);
    hk_expect_actions("HOME,HOME,SD,SD,SE,SR,CX");
    hk_expect_action_count(7);
    hk_expect_layer(8);
}

TEST(H_OP_DJ, "主机-操作符", "dj = N+5=6 动作（Home,Home,Shift+Down,Shift+End,Shift+→,Ctrl+X）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_J);
    hk_expect_actions("HOME,HOME,SD,SE,SR,CX");
    hk_expect_action_count(6);
}

TEST(H_OP_DK, "主机-操作符", "dk（N=1）= Home,Home,Up,Home,Shift+Down×2,Ctrl+X（7 动作）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_K);
    hk_expect_actions("HOME,HOME,UP,HOME,SD,SD,CX");
    hk_expect_action_count(7);
}

TEST(H_OP_DW, "主机-操作符", "dw 以 Ctrl+X 结尾、恰好 2 个动作（选择+删除）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_W);
    hk_expect_action_count(2);
    hk_expect_last_action("CX");
    hk_expect_layer(8);
}

TEST(H_OP_DL, "主机-操作符", "dl 删除当前字符（X-02：Delete 或 Shift+→,Ctrl+X 均可）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_L);
    hk_expect_last_action("CX"); /* 采用 Shift+→,Ctrl+X 实现 */
    if (hk_action_count() == 2) hk_expect_action_at(0, "SR");
    hk_expect_layer(8);
}

TEST(H_OP_D0, "主机-操作符", "d0 删到行首：以 Ctrl+X 结尾") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_0);
    hk_expect_last_action("CX");
    hk_expect_layer(8);
}

TEST(H_OP_D_DOLLAR, "主机-操作符", "d$（物理 4+Shift）→ Shift+End,Ctrl+X") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_press(K_LSFT);
    hk_tap(K_4);
    hk_release(K_LSFT);
    hk_expect_actions("SE,CX");
    hk_expect_layer(8);
}

TEST(H_OP_DG, "主机-操作符", "dG（物理 g+Shift）→ Ctrl+Shift+End,Ctrl+X") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_press(K_LSFT);
    hk_tap(K_G);
    hk_release(K_LSFT);
    hk_expect_actions("CTL+SFT+END,CX");
    hk_expect_layer(8);
}

TEST(H_OP_DGG, "主机-操作符", "dgg（g,g）→ Ctrl+Shift+Home,Ctrl+X") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_G);
    hk_tap(K_G);
    hk_expect_actions("CTL+SFT+HOME,CX");
    hk_expect_layer(8);
}

TEST(H_OP_ESC, "主机-操作符", "操作符层 Esc：1 个 Esc、回 NORMAL、不进 Insert") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_ESC);
    hk_expect_actions("ESC");
    hk_expect_action_count(1);
    hk_expect_layer(8);
    hk_tap(K_J);
    hk_expect_actions("ESC,DOWN"); /* 仍在 Normal（未进 Insert） */
}

TEST(H_OP_DIGIT_CANCEL, "主机-操作符", "d3w：命令取消、3 成新 count、w 移动 3 词") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_3);
    hk_expect_layer(8);
    hk_expect_zero_frames();
    hk_tap(K_W);
    hk_expect_actions("CTL+RGHT,CTL+RGHT,CTL+RGHT");
}

TEST(H_OP_NONTARGET, "主机-操作符", "操作符层非目标键：回 NORMAL 并重新识别（d 后 z 零帧）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_tap(K_Z);
    hk_expect_actions("");
    hk_expect_layer(8);
}

/* ---------------- 修改 / 复制操作符 ---------------- */
TEST(H_OP_CC, "主机-操作符", "cc（N=1）= Home,Home,Shift+End,Shift+→,Ctrl+X,Shift+Enter,Left（7 动作）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_C);
    hk_tap(K_C);
    hk_expect_actions("HOME,HOME,SE,SR,CX,SEN,LEFT");
    hk_expect_action_count(7);
    hk_expect_layer(0); /* 进 Insert */
}

TEST(H_OP_SHIFT_S, "主机-操作符", "Shift+s = S ≡ cc：留空行、进 Insert") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT);
    hk_tap(K_S);
    hk_release(K_LSFT);
    hk_expect_actions("HOME,HOME,SE,SR,CX,SEN,LEFT");
    hk_expect_layer(0);
}

TEST(H_OP_YY, "主机-操作符", "yy（N=1）= Home,Home,Shift+End,Shift+→,Ctrl+C,Esc,Up（7 动作）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_Y);
    hk_tap(K_Y);
    hk_expect_actions("HOME,HOME,SE,SR,CC,ESC,UP");
    hk_expect_action_count(7);
    hk_expect_layer(8);
}

TEST(H_OP_2YY, "主机-操作符", "2yy = 2N+5=9 动作（Shift+Down×1 + Up×2）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_2);
    hk_tap(K_Y);
    hk_tap(K_Y);
    hk_expect_actions("HOME,HOME,SD,SE,SR,CC,ESC,UP,UP");
    hk_expect_action_count(9);
}

TEST(H_OP_CW, "主机-操作符", "cw 不补空行、进 Insert") {
    hk_begin(0);
    to_normal();
    hk_tap(K_C);
    hk_tap(K_W);
    hk_expect_layer(0);
    hk_expect_last_action("CX");
}

/* ---------------- Visual 字符选 ---------------- */
TEST(H_VIS_ENTER, "主机-Visual", "v：先 Shift+→ 预选 1 字符，再进层 12") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_expect_actions("SR");
    hk_expect_layer(12);
}

TEST(H_VIS_HL, "主机-Visual", "Visual h/j/k/l → Shift+方向（3h = 3 次 Shift+Left）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_3);
    hk_tap(K_H);
    hk_expect_actions("SR,SL,SL,SL");
    hk_tap(K_J);
    hk_expect_actions("SR,SL,SL,SL,SD");
}

TEST(H_VIS_WE, "主机-Visual", "Visual w/e → Ctrl+Shift+→；b → Ctrl+Shift+←") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_W);
    hk_expect_actions("SR,CTL+SFT+RGHT");
    hk_tap(K_B);
    hk_expect_actions("SR,CTL+SFT+RGHT,CTL+SFT+LEFT");
}

TEST(H_VIS_DELETE, "主机-Visual", "v d → Ctrl+X，回 NORMAL") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_D);
    hk_expect_actions("SR,CX");
    hk_expect_layer(8);
}

TEST(H_VIS_YANK, "主机-Visual", "v y → Ctrl+C,Esc，回 NORMAL") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_Y);
    hk_expect_actions("SR,CC,ESC,LEFT"); /* 右端选区：复制后补 Left×(hi-lo) 回位 */
    hk_expect_layer(8);
}

TEST(H_VIS_CHANGE, "主机-Visual", "v c → Ctrl+X，进 Insert") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_C);
    hk_expect_actions("SR,CX");
    hk_expect_layer(0);
}

TEST(H_VIS_PASTE, "主机-Visual", "v p → Ctrl+V,Esc，回 NORMAL") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_P);
    hk_expect_actions("SR,CV,ESC");
    hk_expect_layer(8);
}

TEST(H_VIS_SHIFT_D, "主机-Visual", "Visual Shift+D 只作用选区（不追加 Shift+End）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_press(K_LSFT);
    hk_tap(K_D);
    hk_release(K_LSFT);
    hk_expect_actions("SR,CX");
    hk_expect_layer(8);
}

TEST(H_VIS_ESC, "主机-Visual", "Visual Esc：补 1 个 Esc、回 NORMAL") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_ESC);
    hk_expect_actions("SR,ESC");
    hk_expect_layer(8);
}

TEST(H_VIS_ZERO, "主机-Visual", "Visual 非法字母吞掉、留在 Visual（不产生 pending）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_Z);
    hk_expect_actions("SR");
    hk_expect_layer(12);
}

TEST(H_VIS_TO_VLINE, "主机-Visual", "Visual 按 V 切行选") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_press(K_LSFT);
    hk_tap(K_V);
    hk_release(K_LSFT);
    hk_expect_layer(13);
}

/* ---------------- Visual-Line 行选 ---------------- */
TEST(H_VLINE_HL, "主机-VLINE", "VLINE h/l 不发键（行范围不变）") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_expect_actions("HOME,HOME,SE");
    hk_tap(K_H);
    hk_tap(K_L);
    hk_expect_actions("HOME,HOME,SE");
    hk_expect_layer(13);
}

TEST(H_VLINE_WE, "主机-VLINE", "VLINE w/e → Shift+Down；b → Shift+Up") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_tap(K_W);
    hk_expect_actions("HOME,HOME,SE,SD");
    hk_tap(K_B);
    hk_expect_actions("HOME,HOME,SE,SD,SU");
}

TEST(H_VLINE_DELETE, "主机-VLINE", "VLINE d：DOWN 态先 Shift+→ 再 Ctrl+X") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_tap(K_D);
    hk_expect_actions("HOME,HOME,SE,SR,CX");
    hk_expect_layer(8);
}

TEST(H_VLINE_YANK, "主机-VLINE", "VLINE y：Shift+→,Ctrl+C,Esc,Up（行级寄存器）") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_tap(K_Y);
    hk_expect_actions("HOME,HOME,SE,SR,CC,ESC,UP");
    hk_expect_layer(8);
}

TEST(H_VLINE_CHANGE, "主机-VLINE", "VLINE c：删整行、留空行、进 Insert") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_tap(K_C);
    hk_expect_actions("HOME,HOME,SE,SR,CX,SEN,LEFT");
    hk_expect_layer(0);
}

TEST(H_VLINE_TO_VIS, "主机-VLINE", "VLINE 按 v 切字符选") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_tap(K_V);
    hk_expect_layer(12);
}

/* ---------------- g 前缀 ---------------- */
TEST(H_G_G, "主机-g前缀", "g,g → Ctrl+Home（文档首）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_G);
    hk_expect_zero_frames();
    hk_expect_layer(8);
    hk_tap(K_G);
    hk_expect_actions("CTL+HOME");
}

TEST(H_G_OTHER, "主机-g前缀", "g 后按 w：前缀丢弃、w 按 Normal 执行") {
    hk_begin(0);
    to_normal();
    hk_tap(K_G);
    hk_tap(K_W);
    hk_expect_actions("CTL+RGHT");
    hk_expect_layer(8);
}

TEST(H_G_ESC, "主机-g前缀", "g 前缀中 Esc：只发 1 个 Esc、不进 Insert") {
    hk_begin(0);
    to_normal();
    hk_tap(K_G);
    hk_tap(K_ESC);
    hk_expect_actions("ESC");
    hk_expect_layer(8);
}

TEST(H_G_VIS, "主机-g前缀", "Visual g,g → Ctrl+Shift+Home（扩选到文档首）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_G);
    hk_tap(K_G);
    hk_expect_actions("SR,CTL+SFT+HOME");
    hk_expect_layer(12);
}

/* ---------------- count 语义 ---------------- */
TEST(H_COUNT_OVERRIDE, "主机-count", "1 后 3：后按覆盖（3j → 3 次）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_1);
    hk_tap(K_3);
    hk_tap(K_J);
    hk_expect_actions("DOWN,DOWN,DOWN");
}

TEST(H_COUNT_DROP_V, "主机-count", "count 后按 v：count 丢弃（3v 只预选 1 字符）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3);
    hk_tap(K_V);
    hk_expect_actions("SR");
    hk_expect_layer(12);
}

TEST(H_COUNT_RANGE_S, "主机-count", "3s：Shift+→×3 + 一次 Ctrl+X，文本只插一次") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3);
    hk_tap(K_S);
    hk_expect_actions("SR,SR,SR,CX");
    hk_expect_layer(0);
}

TEST(H_COUNT_2DD_RESTORE, "主机-count", "2dd 只一次 Ctrl+X（一次 u 可完整还原）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_2);
    hk_tap(K_D);
    hk_tap(K_D);
    hk_expect_actions("HOME,HOME,SD,SE,SR,CX");
    hk_expect_action_count(6);
}

const hk_test_t hk_tests_ops_visual[] = {
    REG(H_OP_DD, "主机-操作符", "dd 五动作"),
    REG(H_OP_3DD, "主机-操作符", "3dd 七动作"),
    REG(H_OP_DJ, "主机-操作符", "dj 六动作"),
    REG(H_OP_DK, "主机-操作符", "dk 七动作（Up 后向下选）"),
    REG(H_OP_DW, "主机-操作符", "dw 以 Ctrl+X 结尾"),
    REG(H_OP_DL, "主机-操作符", "dl 删当前字符"),
    REG(H_OP_D0, "主机-操作符", "d0 删到行首"),
    REG(H_OP_D_DOLLAR, "主机-操作符", "d$"),
    REG(H_OP_DG, "主机-操作符", "dG"),
    REG(H_OP_DGG, "主机-操作符", "dgg"),
    REG(H_OP_ESC, "主机-操作符", "操作符 Esc 只 1 个"),
    REG(H_OP_DIGIT_CANCEL, "主机-操作符", "d3w 取消并成新 count"),
    REG(H_OP_NONTARGET, "主机-操作符", "非目标键重识别"),
    REG(H_OP_CC, "主机-操作符", "cc 留空行进 Insert"),
    REG(H_OP_SHIFT_S, "主机-操作符", "S 等同 cc"),
    REG(H_OP_YY, "主机-操作符", "yy 七动作"),
    REG(H_OP_2YY, "主机-操作符", "2yy 九动作"),
    REG(H_OP_CW, "主机-操作符", "cw 不补空行"),
    REG(H_VIS_ENTER, "主机-Visual", "v 预选 1 字符"),
    REG(H_VIS_HL, "主机-Visual", "Visual h/j 扩选"),
    REG(H_VIS_WE, "主机-Visual", "Visual w/e/b"),
    REG(H_VIS_DELETE, "主机-Visual", "Visual d"),
    REG(H_VIS_YANK, "主机-Visual", "Visual y"),
    REG(H_VIS_CHANGE, "主机-Visual", "Visual c"),
    REG(H_VIS_PASTE, "主机-Visual", "Visual p"),
    REG(H_VIS_SHIFT_D, "主机-Visual", "Visual Shift+D 只选区"),
    REG(H_VIS_ESC, "主机-Visual", "Visual Esc"),
    REG(H_VIS_ZERO, "主机-Visual", "Visual 非法键"),
    REG(H_VIS_TO_VLINE, "主机-Visual", "Visual→VLINE"),
    REG(H_VLINE_HL, "主机-VLINE", "VLINE h/l 不发键"),
    REG(H_VLINE_WE, "主机-VLINE", "VLINE w/e/b"),
    REG(H_VLINE_DELETE, "主机-VLINE", "VLINE d"),
    REG(H_VLINE_YANK, "主机-VLINE", "VLINE y"),
    REG(H_VLINE_CHANGE, "主机-VLINE", "VLINE c"),
    REG(H_VLINE_TO_VIS, "主机-VLINE", "VLINE→Visual"),
    REG(H_G_G, "主机-g前缀", "gg"),
    REG(H_G_OTHER, "主机-g前缀", "g 后非 g"),
    REG(H_G_ESC, "主机-g前缀", "g 前缀 Esc"),
    REG(H_G_VIS, "主机-g前缀", "Visual gg"),
    REG(H_COUNT_OVERRIDE, "主机-count", "count 覆盖"),
    REG(H_COUNT_DROP_V, "主机-count", "count 丢弃（v）"),
    REG(H_COUNT_RANGE_S, "主机-count", "3s 范围"),
    REG(H_COUNT_2DD_RESTORE, "主机-count", "2dd 一次删除"),
};
const unsigned hk_tests_ops_visual_n = sizeof(hk_tests_ops_visual) / sizeof(hk_tests_ops_visual[0]);
