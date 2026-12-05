/*
 * B 版测试代码 —— Esc 判定 / 模式切换 / Normal 键位 / 修饰组合
 * 依据：README §2.1.2 §2.1.3 §2.1.4 §2.2.1-§2.2.4 §2.9 §2.10.3；
 *       合并规则 §2.2.2-§2.2.7 与 §3.1 裁决（X-01 Fn+Esc 零帧等）。
 * 帧级：每个动作 = 按下帧 + 抬起帧；零帧 = 不产生任何 HID 报告。
 */
#include "test_common.h"

/* 从 Insert 进入 Normal（Insert 的 Esc 一律吞掉且零帧） */
static void to_normal(void) {
    hk_tap(K_ESC);
    hk_expect_layer(8);
    hk_expect_zero_frames();
}

/* ---------------- 模式与开关 ---------------- */
TEST(H_BOOT_INSERT, "主机-模式", "开机即 Insert：直接打字、层为 BASE") {
    hk_begin(0);
    hk_expect_layer(0);
    hk_tap(K_A);
    hk_expect_actions("A");
    hk_expect_layer(0);
}

TEST(H_ESC_INSERT, "主机-Esc", "Insert 按 Esc：进 Normal、宿主零帧") {
    hk_begin(0);
    hk_tap(K_ESC);
    hk_expect_zero_frames();
    hk_expect_layer(8);
    hk_tap(K_I); /* i 回 Insert，零帧 */
    hk_expect_zero_frames();
    hk_expect_layer(0);
}

TEST(H_ESC_INSERT_LONG, "主机-Esc", "Insert 长按 5s 再放：仍进 Normal、零帧") {
    hk_begin(0);
    hk_tap_dur(K_ESC, 5000);
    hk_expect_zero_frames();
    hk_expect_layer(8);
}

TEST(H_ESC_NORMAL_IDLE, "主机-Esc", "Normal 空闲 Esc：发真 Esc、回 Insert") {
    hk_begin(0);
    to_normal();
    hk_tap(K_ESC);
    hk_expect_actions("ESC");
    hk_expect_layer(0);
}

TEST(H_ESC_GRACE_100MS, "主机-Esc", "宽限窗内 <200ms：真 Esc、留 Insert") {
    hk_begin(0);
    to_normal();
    hk_tap(K_ESC); /* 开窗 */
    hk_expect_actions("ESC");
    hk_expect_layer(0);
    hk_tap(K_ESC); /* 窗内再按：仍真 Esc，且保持 Insert */
    hk_expect_actions("ESC,ESC");
    hk_expect_layer(0);
}

TEST(H_ESC_GRACE_199MS, "主机-Esc", "宽限窗内 199ms：真 Esc（边界）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_ESC); /* 开窗，action[0] */
    hk_press(K_ESC);
    hk_advance(199);
    hk_release(K_ESC);
    hk_expect_actions("ESC,ESC");
    hk_expect_layer(0);
}

TEST(H_ESC_GRACE_200MS, "主机-Esc", "宽限窗内 200ms：进 Normal、零帧（≥200 分支）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_ESC); /* 开窗 */
    hk_press(K_ESC);
    hk_advance(200);
    hk_release(K_ESC);
    hk_expect_actions("ESC"); /* 只有开窗那次 */
    hk_expect_layer(8);
}

TEST(H_ESC_GRACE_2999, "主机-Esc", "3s 窗边界 2999ms：仍窗内（真 Esc）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_ESC);
    hk_advance(2999);
    hk_tap(K_ESC);
    hk_expect_actions("ESC,ESC");
    hk_expect_layer(0);
}

TEST(H_ESC_GRACE_3000, "主机-Esc", "3s 窗边界 3000ms：已过期（按 Insert 规则回 Normal）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_ESC);
    hk_advance(3000);
    hk_tap(K_ESC);
    hk_expect_actions("ESC");
    hk_expect_layer(8);
}

TEST(H_ESC_GRACE_PATH, "主机-Esc", "i 后 Esc 无宽限：宿主零帧") {
    hk_begin(0);
    to_normal();
    hk_tap(K_I); /* 经 i 进 Insert，不开宽限窗 */
    hk_advance(100);
    hk_tap(K_ESC);
    hk_expect_zero_frames();
    hk_expect_layer(8);
}

TEST(H_ESC_CTRL, "主机-Esc", "Ctrl+Esc：保留 Ctrl 发 1 个 Esc，模式不变") {
    hk_begin(0);
    hk_press(K_LCTL);
    hk_tap(K_ESC);
    hk_release(K_LCTL);
    hk_expect_actions("CTL+ESC");
    hk_expect_layer(0);
}

TEST(H_ESC_SHIFT_L, "主机-Esc", "左 Shift+Esc（Insert）：发 Shift+`（宿主 ~）") {
    hk_begin(0);
    hk_press(K_LSFT);
    hk_tap(K_ESC);
    hk_release(K_LSFT);
    hk_expect_actions("SFT+GRV");
    hk_expect_layer(0);
}

TEST(H_ESC_SHIFT_R, "主机-Esc", "右 Shift+Esc（Insert）：裸 `，右 Shift 被剥离") {
    hk_begin(0);
    hk_press(K_RSFT);
    hk_tap(K_ESC);
    hk_release(K_RSFT);
    hk_expect_actions("GRV");
    hk_expect_layer(0);
}

TEST(H_ESC_NORMAL_SHIFT, "主机-Esc", "Normal+Shift+Esc：清 Shift 发裸 Esc、回 Insert") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT);
    hk_tap(K_ESC);
    hk_release(K_LSFT);
    hk_expect_actions("ESC");
    hk_expect_layer(0);
}

/* ---------------- Normal 键位 ---------------- */
TEST(H_NORMAL_HJKL, "主机-Normal", "h/j/k/l → 左/下/上/右方向键") {
    hk_begin(0);
    to_normal();
    hk_tap(K_H); hk_expect_actions("LEFT");
    hk_tap(K_J); hk_expect_actions("LEFT,DOWN");
    hk_tap(K_K); hk_expect_actions("LEFT,DOWN,UP");
    hk_tap(K_L); hk_expect_actions("LEFT,DOWN,UP,RGHT");
}

TEST(H_NORMAL_HOLD, "主机-Normal", "按住 h 只发 1 个按下报告，固件不自连发") {
    hk_begin(0);
    to_normal();
    hk_press(K_H);
    hk_expect_frame_count(1);
    if (hk_run_periodic(50) != 0) hk_fail("按住期间周期钩子产生了新帧（固件自连发）");
    hk_release(K_H);
    hk_expect_frame_count(2);
}

TEST(H_NORMAL_COUNT_MOVE, "主机-Normal", "3j → 下移 3 行（3 个独立动作）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3);
    hk_expect_zero_frames();
    hk_tap(K_J);
    hk_expect_actions("DOWN,DOWN,DOWN");
}

TEST(H_NORMAL_WBE, "主机-Normal", "w/b/e → Ctrl+→ / Ctrl+← / Ctrl+→") {
    hk_begin(0);
    to_normal();
    hk_tap(K_W); hk_expect_actions("CTL+RGHT");
    hk_tap(K_B); hk_expect_actions("CTL+RGHT,CTL+LEFT");
    hk_tap(K_E); hk_expect_actions("CTL+RGHT,CTL+LEFT,CTL+RGHT");
}

TEST(H_NORMAL_ZERO, "主机-Normal", "0 → Home,Home") {
    hk_begin(0);
    to_normal();
    hk_tap(K_0);
    hk_expect_actions("HOME,HOME");
}

TEST(H_NORMAL_X, "主机-Normal", "x → Delete；3x → Delete×3") {
    hk_begin(0);
    to_normal();
    hk_tap(K_X);
    hk_expect_actions("DEL");
    hk_tap(K_3);
    hk_tap(K_X);
    hk_expect_actions("DEL,DEL,DEL,DEL");
}

TEST(H_NORMAL_U, "主机-Normal", "u → Ctrl+Z；3u → Ctrl+Z×3") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3);
    hk_tap(K_U);
    hk_expect_actions("CZ,CZ,CZ");
}

TEST(H_NORMAL_INSERT_ENTRY, "主机-Normal", "i/a/I/A/o/O 插入入口序列") {
    /* i：零帧进 Insert */
    hk_begin(0); to_normal(); hk_tap(K_I);
    hk_expect_actions(""); hk_expect_layer(0);
    /* a：先右移 */
    hk_begin(0); to_normal(); hk_tap(K_A);
    hk_expect_actions("RGHT"); hk_expect_layer(0);
    /* I：先 Home */
    hk_begin(0); to_normal();
    hk_press(K_LSFT); hk_tap(K_I); hk_release(K_LSFT);
    hk_expect_actions("HOME"); hk_expect_layer(0);
    /* A：先 End */
    hk_begin(0); to_normal();
    hk_press(K_LSFT); hk_tap(K_A); hk_release(K_LSFT);
    hk_expect_actions("END"); hk_expect_layer(0);
    /* o：End + Shift+Enter */
    hk_begin(0); to_normal(); hk_tap(K_O);
    hk_expect_actions("END,SEN"); hk_expect_layer(0);
    /* O：Home + Shift+Enter + Up */
    hk_begin(0); to_normal();
    hk_press(K_LSFT); hk_tap(K_O); hk_release(K_LSFT);
    hk_expect_actions("HOME,SEN,UP"); hk_expect_layer(0);
}

TEST(H_NORMAL_P, "主机-Normal", "p（字符级寄存器）→ →,Ctrl+V") {
    hk_begin(0);
    to_normal();
    hk_tap(K_P);
    hk_expect_actions("RGHT,CV");
    hk_expect_layer(8);
}

TEST(H_NORMAL_PASSTHRU, "主机-Normal", "Enter/Tab 透传；其它字母零帧") {
    hk_begin(0);
    to_normal();
    hk_tap(K_ENT);
    hk_expect_actions("ENT");
    hk_tap(K_TAB);
    hk_expect_actions("ENT,TAB");
    hk_tap(K_Z);
    hk_expect_actions("ENT,TAB");
    hk_tap(K_Q);
    hk_expect_actions("ENT,TAB");
}

TEST(H_NORMAL_SLASH, "主机-Normal", "/ → 清修饰后 Ctrl+F") {
    hk_begin(0);
    to_normal();
    hk_tap(K_SLSH);
    hk_expect_actions("CTL+F");
}

TEST(H_NORMAL_MINS_EQL, "主机-Normal", "- → ↑,Home；Shift+= → ↓,Home") {
    hk_begin(0);
    to_normal();
    hk_tap(K_MINS);
    hk_expect_actions("UP,HOME");
    hk_press(K_LSFT);
    hk_tap(K_EQL);
    hk_release(K_LSFT);
    hk_expect_actions("UP,HOME,DOWN,HOME");
}

TEST(H_NORMAL_BSPC_SPC, "主机-Normal", "Backspace → 左移；Space → 右移") {
    hk_begin(0);
    to_normal();
    hk_tap(K_BSPC);
    hk_expect_actions("LEFT");
    hk_tap(K_SPC);
    hk_expect_actions("LEFT,RGHT");
}

TEST(H_NORMAL_MOD_TRNS, "主机-Normal", "修饰键位不吞：Shift 只发修饰报告、层不变") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT);
    hk_expect_frame_count(1);
    hk_expect_layer(8);
    hk_release(K_LSFT);
    hk_expect_frame_count(2);
    hk_expect_actions("");
}

/* ---------------- 操作符入口 / Shift 组合 ---------------- */
TEST(H_OP_ENTRY, "主机-操作符", "d/c/y 进入层 9/10/11，零帧") {
    hk_begin(0);
    to_normal();
    hk_tap(K_D);
    hk_expect_zero_frames();
    hk_expect_layer(9);
    hk_tap(K_ESC); /* 操作符层 Esc：只发 1 个 Esc 回 NORMAL */
    hk_expect_actions("ESC");
    hk_expect_layer(8);
    hk_tap(K_C);
    hk_expect_layer(10);
    hk_tap(K_ESC);
    hk_expect_layer(8);
    hk_tap(K_Y);
    hk_expect_layer(11);
    hk_tap(K_ESC);
    hk_expect_layer(8);
}

TEST(H_SHIFT_D, "主机-Normal", "Shift+d = D → Shift+End, Ctrl+X（不是整行）") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT);
    hk_tap(K_D);
    hk_release(K_LSFT);
    hk_expect_actions("SE,CX");
    hk_expect_layer(8);
}

TEST(H_SHIFT_C, "主机-Normal", "Shift+c = C → Shift+End, Ctrl+X，然后进 Insert") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT);
    hk_tap(K_C);
    hk_release(K_LSFT);
    hk_expect_actions("SE,CX");
    hk_expect_layer(0);
}

TEST(H_SHIFT_Y, "主机-Normal", "Shift+y = Y → 行级复制（Home,Home,Shift+End,Shift+→,Ctrl+C,Esc,Up）") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT);
    hk_tap(K_Y);
    hk_release(K_LSFT);
    hk_expect_actions("HOME,HOME,SE,SR,CC,ESC,UP");
    hk_expect_layer(8);
}

TEST(H_SHIFT_J, "主机-Normal", "Shift+j = J → End,Space,Delete,Left") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT);
    hk_tap(K_J);
    hk_release(K_LSFT);
    hk_expect_actions("END,SPC,DEL,LEFT");
    hk_expect_layer(8);
}

TEST(H_SHIFT_4_6, "主机-Normal", "Shift+4 → End；Shift+6 → Home（单次）") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_4); hk_release(K_LSFT);
    hk_expect_actions("END");
    hk_press(K_LSFT); hk_tap(K_6); hk_release(K_LSFT);
    hk_expect_actions("END,HOME");
}

TEST(H_INDENT, "主机-Normal", "Shift+. → Tab；Shift+, → Shift+Tab；3>> 仍只缩进 1 次") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_DOT); hk_release(K_LSFT);
    hk_expect_actions("TAB");
    hk_press(K_LSFT); hk_tap(K_COMM); hk_release(K_LSFT);
    hk_expect_actions("TAB,STAB");
    hk_tap(K_3);
    hk_press(K_LSFT); hk_tap(K_DOT); hk_release(K_LSFT); /* >> 忽略 count */
    hk_expect_actions("TAB,STAB,TAB");
}

TEST(H_SHIFT_V, "主机-Normal", "Shift+v = V → Home,Home,Shift+End，进 VLINE") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT);
    hk_tap(K_V);
    hk_release(K_LSFT);
    hk_expect_actions("HOME,HOME,SE");
    hk_expect_layer(13);
}

TEST(H_SHIFT_G, "主机-Normal", "Shift+g = G → Ctrl+End（count 丢弃）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3);
    hk_press(K_LSFT);
    hk_tap(K_G);
    hk_release(K_LSFT);
    hk_expect_actions("CTL+END");
}

TEST(H_SHIFT_UNLISTED, "主机-Normal", "Shift+未列入字母（z/m/n/q）零帧") {
    hk_begin(0);
    to_normal();
    const keypos_t keys[] = {K_Z, K_M, K_N, K_Q};
    for (int i = 0; i < 4; i++) {
        hk_press(K_LSFT);
        hk_tap(keys[i]);
        hk_release(K_LSFT);
    }
    hk_expect_actions(""); /* 吞键：不得有任何键动作（清修饰产生的修饰帧不判失败） */
}

/* ---------------- Ctrl / Alt / GUI ---------------- */
TEST(H_CTRL_FB, "主机-Ctrl", "Ctrl+f/b → 清 Ctrl 后裸 PageDown/PageUp") {
    hk_begin(0);
    to_normal();
    hk_press(K_LCTL);
    hk_tap(K_F);
    hk_release(K_LCTL);
    hk_expect_actions("PGDN");
    hk_press(K_LCTL);
    hk_tap(K_B);
    hk_release(K_LCTL);
    hk_expect_actions("PGDN,PGUP");
}

TEST(H_CTRL_DIGIT, "主机-Ctrl", "Ctrl+1 → 宿主 Ctrl+1 和弦，不记 count") {
    hk_begin(0);
    to_normal();
    hk_press(K_LCTL);
    hk_tap(K_1);
    hk_release(K_LCTL);
    hk_expect_actions("CTL+1");
    hk_tap(K_J); /* 若记了 count 会变成多次 DOWN */
    hk_expect_actions("CTL+1,DOWN");
}

TEST(H_CTRL_LETTER, "主机-Ctrl", "Ctrl+h → 透传 BASE 字母 Ctrl+H") {
    hk_begin(0);
    to_normal();
    hk_press(K_LCTL);
    hk_tap(K_H);
    hk_release(K_LCTL);
    hk_expect_actions("CTL+H");
}

TEST(H_CTRL_D, "主机-Ctrl", "Ctrl+d 不触发 Vim 删除命令（透传 Ctrl+D）") {
    hk_begin(0);
    to_normal();
    hk_press(K_LCTL);
    hk_tap(K_D);
    hk_release(K_LCTL);
    hk_expect_actions("CTL+D");
    hk_expect_layer(8);
}

TEST(H_ALT_LETTER, "主机-Alt", "Alt+x → BASE 透传 Alt+X") {
    hk_begin(0);
    to_normal();
    hk_press(K_LALT);
    hk_tap(K_X);
    hk_release(K_LALT);
    hk_expect_actions("ALT+X");
}

TEST(H_GUI_LETTER, "主机-GUI", "GUI+x → BASE 透传 GUI+X（Win 档；GUI 在 (5,1)）") {
    hk_begin(2);
    hk_expect_layer(2);
    hk_tap(K_ESC);
    hk_expect_layer(8);
    hk_press(KP(5, 1)); /* Win 档 (5,1)=LGUI；(5,2)=LALT */
    hk_tap(K_X);
    hk_release(KP(5, 1));
    hk_expect_actions("GUI+X");
}

TEST(H_CAPS_CTRL, "主机-Caps", "Caps（Mac/Win BASE）→ 左 Ctrl，不产生 Caps Lock") {
    hk_begin(0);
    hk_press(K_CAPS);
    hk_expect_frame_count(1);
    if (hk_mods() != MOD_LCTL) hk_fail("Mac 档 Caps 期望 LCTL，实际 0x%02X", hk_mods());
    hk_tap(K_C);
    hk_release(K_CAPS);
    hk_expect_actions("CTL+C");
    hk_begin(2);
    hk_press(K_CAPS);
    if (hk_mods() != MOD_LCTL) hk_fail("Win 档 Caps 期望 LCTL，实际 0x%02X", hk_mods());
    hk_release(K_CAPS);
}

TEST(H_CAPS_NORMAL, "主机-Caps", "Normal 下 Caps 仍是 Ctrl（Caps+h = Ctrl+H 透传）") {
    hk_begin(0);
    to_normal();
    hk_press(K_CAPS);
    hk_tap(K_H);
    hk_release(K_CAPS);
    hk_expect_actions("CTL+H");
    hk_expect_layer(8);
}

/* ---------------- 右 Alt / Fn ---------------- */
TEST(H_RALT_ENTRY, "主机-FUNCTION", "右 Alt 按下进层 15、零帧；松开回原模式层") {
    hk_begin(0);
    to_normal();
    hk_press(K_RALT);
    hk_expect_layer_mask(L(0) | L(8) | L(15));
    hk_expect_zero_frames();
    hk_release(K_RALT);
    hk_expect_layer(8);
    hk_expect_zero_frames();
}

TEST(H_FUNC_SWALLOW, "主机-FUNCTION", "层 15 非功能键全部吞掉（h/d/c/y/Esc 零帧）") {
    hk_begin(0);
    hk_press(K_RALT);
    const keypos_t keys[] = {K_H, K_D, K_C, K_Y, K_ESC};
    for (int i = 0; i < 5; i++) hk_tap(keys[i]);
    hk_expect_zero_frames();
    hk_expect_layer_mask(L(0) | L(15));
    hk_release(K_RALT);
}

TEST(H_FN_LAYER, "主机-原厂Fn", "模式层 Fn：按下 BASE+原厂Fn，松开回模式层") {
    hk_begin(0);
    to_normal();
    hk_press(K_FN);
    hk_expect_layer_mask(L(0) | L(1));
    hk_expect_zero_frames();
    hk_release(K_FN);
    hk_expect_layer(8);
    hk_expect_zero_frames();
}

TEST(H_FN_ESC, "主机-Esc", "Fn 按住时 Esc 零帧、不进入 Esc 判定（X-01）") {
    hk_begin(0);
    to_normal();
    hk_press(K_FN);
    hk_tap(K_ESC);
    hk_expect_zero_frames();
    hk_release(K_FN);
    hk_expect_layer(8);
}

TEST(H_FN_KEEP_COUNT, "主机-原厂Fn", "Fn 临时切换不清 count（3 Fn j → 3 次下移）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3);
    hk_press(K_FN);
    hk_release(K_FN);
    hk_tap(K_J);
    hk_expect_actions("DOWN,DOWN,DOWN");
}

TEST(H_BASE_WIN, "主机-模式", "Win 档开机：层 2、直接打字") {
    hk_begin(2);
    hk_expect_layer(2);
    hk_tap(K_A);
    hk_expect_actions("A");
}

const hk_test_t hk_tests_esc_normal[] = {
    REG(H_BOOT_INSERT, "主机-模式", "开机 Insert 直接打字"),
    REG(H_ESC_INSERT, "主机-Esc", "Insert Esc 进 Normal 零帧"),
    REG(H_ESC_INSERT_LONG, "主机-Esc", "Insert 长按 Esc 仍零帧"),
    REG(H_ESC_NORMAL_IDLE, "主机-Esc", "Normal 空闲 Esc 发真 Esc"),
    REG(H_ESC_GRACE_100MS, "主机-Esc", "窗内短按真 Esc"),
    REG(H_ESC_GRACE_199MS, "主机-Esc", "199ms 边界真 Esc"),
    REG(H_ESC_GRACE_200MS, "主机-Esc", "200ms 边界进 Normal"),
    REG(H_ESC_GRACE_2999, "主机-Esc", "2999ms 仍窗内"),
    REG(H_ESC_GRACE_3000, "主机-Esc", "3000ms 已过期"),
    REG(H_ESC_GRACE_PATH, "主机-Esc", "i 后 Esc 无宽限（占位）"),
    REG(H_ESC_CTRL, "主机-Esc", "Ctrl+Esc 保留修饰"),
    REG(H_ESC_SHIFT_L, "主机-Esc", "左 Shift+Esc → ~"),
    REG(H_ESC_SHIFT_R, "主机-Esc", "右 Shift+Esc → `"),
    REG(H_ESC_NORMAL_SHIFT, "主机-Esc", "Normal Shift+Esc 裸 Esc"),
    REG(H_NORMAL_HJKL, "主机-Normal", "h/j/k/l 方向键"),
    REG(H_NORMAL_HOLD, "主机-Normal", "按住不连发"),
    REG(H_NORMAL_COUNT_MOVE, "主机-Normal", "3j 下移 3 次"),
    REG(H_NORMAL_WBE, "主机-Normal", "w/b/e"),
    REG(H_NORMAL_ZERO, "主机-Normal", "0 → Home×2"),
    REG(H_NORMAL_X, "主机-Normal", "x/3x 删除"),
    REG(H_NORMAL_U, "主机-Normal", "3u 撤销"),
    REG(H_NORMAL_INSERT_ENTRY, "主机-Normal", "插入入口序列"),
    REG(H_NORMAL_P, "主机-Normal", "p 字符级粘贴"),
    REG(H_NORMAL_PASSTHRU, "主机-Normal", "Enter/Tab 透传、其它吞"),
    REG(H_NORMAL_SLASH, "主机-Normal", "/ → Ctrl+F"),
    REG(H_NORMAL_MINS_EQL, "主机-Normal", "-/Shift+= 行首"),
    REG(H_NORMAL_BSPC_SPC, "主机-Normal", "Backspace/Space 左右移"),
    REG(H_NORMAL_MOD_TRNS, "主机-Normal", "修饰键不吞"),
    REG(H_OP_ENTRY, "主机-操作符", "d/c/y 进层 + Esc 退出"),
    REG(H_SHIFT_D, "主机-Shift", "Shift+d = d$"),
    REG(H_SHIFT_C, "主机-Shift", "Shift+c = c$ 进 Insert"),
    REG(H_SHIFT_Y, "主机-Shift", "Shift+y 行级复制"),
    REG(H_SHIFT_J, "主机-Shift", "Shift+j 合并行"),
    REG(H_SHIFT_4_6, "主机-Shift", "Shift+4/6"),
    REG(H_INDENT, "主机-Shift", ">> / << 固定 1 次"),
    REG(H_SHIFT_V, "主机-Shift", "Shift+v 进 VLINE"),
    REG(H_SHIFT_G, "主机-Shift", "Shift+g 文档末"),
    REG(H_SHIFT_UNLISTED, "主机-Shift", "Shift+未列入字母零帧"),
    REG(H_CTRL_FB, "主机-Ctrl", "Ctrl+f/b 翻页"),
    REG(H_CTRL_DIGIT, "主机-Ctrl", "Ctrl+数字不记 count"),
    REG(H_CTRL_LETTER, "主机-Ctrl", "Ctrl+h 透传"),
    REG(H_CTRL_D, "主机-Ctrl", "Ctrl+d 不触发删除"),
    REG(H_ALT_LETTER, "主机-Alt", "Alt 透传"),
    REG(H_GUI_LETTER, "主机-GUI", "GUI 透传"),
    REG(H_CAPS_CTRL, "主机-Caps", "两档 Caps=Ctrl"),
    REG(H_CAPS_NORMAL, "主机-Caps", "Normal 下 Caps=Ctrl"),
    REG(H_RALT_ENTRY, "主机-FUNCTION", "右 Alt 进层 15"),
    REG(H_FUNC_SWALLOW, "主机-FUNCTION", "层 15 非功能键吞"),
    REG(H_FN_LAYER, "主机-原厂Fn", "Fn 临时切层"),
    REG(H_FN_ESC, "主机-Esc", "Fn+Esc 零帧"),
    REG(H_FN_KEEP_COUNT, "主机-原厂Fn", "Fn 不清 count"),
    REG(H_BASE_WIN, "主机-模式", "Win 档开机"),
};
const unsigned hk_tests_esc_normal_n = sizeof(hk_tests_esc_normal) / sizeof(hk_tests_esc_normal[0]);
