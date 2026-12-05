/*
 * B 版测试代码 —— 鼠标 / FUNCTION(15) / 原厂 Fn / 灯光 / 边界
 * 依据 README §2.1.5 §3.3 §3.4 §4.1-§4.4；X-01/X-08/X-09/X-10 裁决。
 */
#include "test_common.h"

static void to_normal(void) {
    hk_tap(K_ESC);
    hk_expect_layer(8);
    hk_expect_zero_frames();
}

/* 从 Insert 进鼠标；返回层 = Insert */
static void to_mouse(void) {
    hk_press(K_RALT);
    hk_tap(K_M); /* (4,8) */
    hk_expect_layer(14);
    hk_release(K_RALT);
    hk_expect_layer(14);
}

/* ---------------- 鼠标 ---------------- */
TEST(H_MOUSE_ENTER, "主机-鼠标", "右Alt+M 进鼠标：两次切换均零帧，松开右Alt 留在层 14") {
    hk_begin(0);
    to_mouse();
    hk_expect_zero_frames();
    hk_expect_layer(14);
}

TEST(H_MOUSE_HJKL, "主机-鼠标", "h/j/k/l → 指针左/下/上/右（鼠标帧）") {
    hk_begin(0);
    to_mouse();
    hk_tap(K_H);
    hk_expect_mouse_move(-1, 0);
    hk_tap(K_J);
    hk_expect_mouse_move(0, 1);
    hk_tap(K_K);
    hk_expect_mouse_move(0, -1);
    hk_tap(K_L);
    hk_expect_mouse_move(1, 0);
    hk_expect_layer(14);
}

TEST(H_MOUSE_ARROWS, "主机-鼠标", "物理方向键 → 指针移动且不退出（关键回归 R-01）") {
    hk_begin(0);
    to_mouse();
    hk_tap(K_LEFT);
    hk_expect_mouse_move(-1, 0);
    hk_tap(K_RGHT);
    hk_expect_mouse_move(1, 0);
    hk_tap(K_DOWN);
    hk_expect_mouse_move(0, 1);
    hk_tap(K_UP);
    hk_expect_mouse_move(0, -1);
    hk_expect_layer(14);
    hk_expect_no_keyboard_frames();
}

TEST(H_MOUSE_SCROLL, "主机-鼠标", "Shift+J/K → 滚轮下/上，不退出") {
    hk_begin(0);
    to_mouse();
    hk_press(K_LSFT);
    hk_tap(K_J);
    hk_expect_mouse_wheel(-1);
    hk_tap(K_K);
    hk_expect_mouse_wheel(1);
    hk_release(K_LSFT);
    hk_expect_layer(14);
}

TEST(H_MOUSE_SPACE, "主机-鼠标", "Space 按下即按住左键、松开释放") {
    hk_begin(0);
    to_mouse();
    hk_press(K_SPC);
    hk_expect_mouse_buttons(0x01);
    hk_release(K_SPC);
    hk_expect_mouse_buttons(0x00);
    hk_expect_layer(14);
}

TEST(H_MOUSE_ENTER_BTN, "主机-鼠标", "Enter → 右键（按下按住、松开释放）") {
    hk_begin(0);
    to_mouse();
    hk_press(K_ENT);
    hk_expect_mouse_buttons(0x02);
    hk_release(K_ENT);
    hk_expect_mouse_buttons(0x00);
}

TEST(H_MOUSE_SHIFT_NOT_EXIT, "主机-鼠标", "Shift 不退出鼠标") {
    hk_begin(0);
    to_mouse();
    hk_press(K_LSFT);
    hk_expect_layer(14);
    hk_release(K_LSFT);
    hk_expect_layer(14);
}

TEST(H_MOUSE_CTRL_EXIT2, "主机-鼠标", "Ctrl 退出并重识别：宿主收到 Ctrl 修饰报告") {
    hk_begin(0);
    to_normal();
    to_mouse();
    hk_press(K_LCTL);
    hk_expect_layer(8);
    if (hk_mods() != MOD_LCTL) hk_fail("退出后 Ctrl 未重识别（mods=0x%02X）", hk_mods());
    hk_release(K_LCTL);
}

TEST(H_MOUSE_OTHER_EXIT, "主机-鼠标", "其它键退出鼠标并重识别（z 在 Normal 被吞：零帧）") {
    hk_begin(0);
    to_normal();
    to_mouse();
    hk_tap(K_Z);
    hk_expect_layer(8);
    hk_expect_zero_frames();
}

TEST(H_MOUSE_ESC_EXIT, "主机-鼠标", "Esc 退出鼠标回原模式、零帧、不恢复选区") {
    hk_begin(0);
    to_normal();
    to_mouse();
    hk_tap(K_ESC);
    hk_expect_layer(8);
    hk_expect_zero_frames();
}

TEST(H_MOUSE_FKEY, "主机-鼠标", "鼠标模式内 右Alt+1 → F1，不退出") {
    hk_begin(0);
    to_mouse();
    hk_press(K_RALT);
    hk_tap(K_1);
    hk_expect_actions("F1");
    hk_release(K_RALT);
    hk_expect_layer(14);
}

TEST(H_MOUSE_RALT_NOEXIT, "主机-鼠标", "右 Alt 按下不进「修饰键退出」：层 14+15、不退出") {
    hk_begin(0);
    to_mouse();
    hk_press(K_RALT);
    hk_expect_layer_mask(L(0) | L(14) | L(15));
    hk_release(K_RALT);
    hk_expect_layer(14);
}

/* ---------------- FUNCTION(15) ---------------- */
TEST(H_TOGGLE_OFF, "主机-FUNCTION", "右Alt+V：第一次关→BASE、第二次开→NORMAL，零帧") {
    hk_begin(0);
    hk_expect_layer(0); /* 开机 Insert（Vim 开） */
    /* 第一次：关闭 → BASE */
    hk_press(K_RALT);
    hk_tap(K_V);
    hk_expect_layer(0);
    hk_release(K_RALT);
    hk_expect_layer(0);
    hk_expect_zero_frames();
    hk_tap(K_A); /* 关闭后就是原厂键盘：出 A */
    hk_expect_actions("A");
    /* 第二次：开启 → NORMAL */
    hk_press(K_RALT);
    hk_tap(K_V);
    hk_expect_layer(8);
    hk_release(K_RALT);
    hk_expect_layer(8);
    /* 开关本身零帧已由第一段覆盖（零帧断言是累计计数，不能与前置 A 键混用） */
}

TEST(H_FUNC_FKEYS, "主机-FUNCTION", "右Alt+1/-/= → F1/F11/F12") {
    hk_begin(0);
    hk_press(K_RALT);
    hk_tap(K_1);
    hk_expect_actions("F1");
    hk_tap(K_MINS);
    hk_expect_actions("F1,F11");
    hk_tap(K_EQL);
    hk_expect_actions("F1,F11,F12");
    hk_release(K_RALT);
}

TEST(H_FUNC_NOKEY, "主机-FUNCTION", "层 15 的 Esc/Del 等 KC_NO：零帧") {
    hk_begin(0);
    hk_press(K_RALT);
    hk_tap(K_ESC);
    hk_tap(K_DEL);
    hk_tap(K_LBRC); /* (2,11) 在层 15 也应是 KC_NO */
    hk_expect_zero_frames();
    hk_release(K_RALT);
}

TEST(H_FUNC_VOLUME, "主机-FUNCTION", "←/→ 音量、↑/↓ 亮度（消费键）") {
    hk_begin(0);
    hk_press(K_RALT);
    hk_tap(K_LEFT);
    hk_expect_consumer("0xAA,0");
    hk_tap(K_RGHT);
    hk_expect_consumer("0xAA,0,0xA9,0");
    hk_tap(K_UP);
    hk_expect_consumer("0xAA,0,0xA9,0,0xBD,0");
    hk_tap(K_DOWN);
    hk_expect_consumer("0xAA,0,0xA9,0,0xBD,0,0xBE,0");
    hk_release(K_RALT);
    hk_expect_no_keyboard_frames();
}

TEST(H_FUNC_BAT, "主机-FUNCTION", "右Alt+Space → BAT_SHOW（原厂自定义码放行）") {
    hk_begin(0);
    hk_press(K_RALT);
    hk_tap(K_SPC);
    if (hk_custom_code_hits() < 1) hk_fail("BAT_SHOW 未到达原厂自定义码处理器");
    if (hk_last_custom_code() != BAT_SHOW)
        hk_fail("期望 BAT_SHOW(0x%04X)，实际 0x%04X", BAT_SHOW, hk_last_custom_code());
    hk_expect_zero_frames();
    hk_release(K_RALT);
}

TEST(H_FUNC_LINK, "主机-FUNCTION", "右Alt+Q/W/R/T → LNK_BLE1/2/3/RF") {
    hk_begin(0);
    hk_press(K_RALT);
    hk_tap(KP(2, 1));
    if (hk_last_custom_code() != LNK_BLE1) hk_fail("Q 期望 LNK_BLE1，实际 0x%04X", hk_last_custom_code());
    hk_tap(KP(2, 2));
    if (hk_last_custom_code() != LNK_BLE2) hk_fail("W 期望 LNK_BLE2，实际 0x%04X", hk_last_custom_code());
    hk_tap(KP(2, 4));
    if (hk_last_custom_code() != LNK_BLE3) hk_fail("R 期望 LNK_BLE3，实际 0x%04X", hk_last_custom_code());
    hk_tap(KP(2, 5));
    if (hk_last_custom_code() != LNK_RF) hk_fail("T 期望 LNK_RF，实际 0x%04X", hk_last_custom_code());
    hk_release(K_RALT);
    hk_expect_zero_frames();
}

TEST(H_FUNC_RALT_FN, "主机-FUNCTION", "右Alt+Fn：零帧（FUNCTION 优先于 VIM_FN）") {
    hk_begin(0);
    hk_press(K_RALT);
    hk_tap(K_FN);
    hk_expect_zero_frames();
    hk_expect_layer_mask(L(0) | L(15));
    hk_release(K_RALT);
}

/* ---------------- 原厂 Fn 内自定义码放行（D-11） ---------------- */
TEST(H_FN_CUSTOM, "主机-原厂Fn", "Fn+[ → DEV_RESET（24 个原厂自定义码必须放行）") {
    hk_begin(0);
    to_normal();
    hk_press(K_FN);
    hk_tap(K_LBRC);
    if (hk_custom_code_hits() < 1) hk_fail("Fn+[ 未到达原厂自定义码处理器（D-11）");
    if (hk_last_custom_code() != DEV_RESET)
        hk_fail("期望 DEV_RESET，实际 0x%04X", hk_last_custom_code());
    hk_expect_zero_frames();
    hk_release(K_FN);
    hk_expect_layer(8);
}

TEST(H_FN_SIDE_LAYER, "主机-原厂Fn", "Fn+M 进侧灯层 4，松开回到模式层") {
    hk_begin(0);
    to_normal();
    hk_press(K_FN);
    hk_press(K_M); /* MO(4) */
    hk_expect_layer_mask(L(0) | L(1) | L(4));
    hk_release(K_M);
    hk_release(K_FN);
    hk_expect_layer(8);
}

/* ---------------- 灯光 ---------------- */
TEST(H_LED_INSERT, "主机-灯光", "Insert 绿灯（LED0 绿色类）") {
    hk_begin(0);
    hk_render();
    hk_expect_led_class(0, 'g');
    hk_expect_led_written(0, true);
}

TEST(H_LED_NORMAL, "主机-灯光", "Normal 蓝灯") {
    hk_begin(0);
    to_normal();
    hk_render();
    hk_expect_led_class(0, 'b');
}

TEST(H_LED_COUNT, "主机-灯光", "Normal+count 黄灯") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3);
    hk_render();
    hk_expect_led_class(0, 'y');
}

TEST(H_LED_VISUAL, "主机-灯光", "Visual 紫灯；count 不覆盖（仍紫）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_V);
    hk_tap(K_3);
    hk_render();
    hk_expect_led_class(0, 'p');
}

TEST(H_LED_VLINE, "主机-灯光", "VLINE 洋红灯") {
    hk_begin(0);
    to_normal();
    hk_press(K_LSFT); hk_tap(K_V); hk_release(K_LSFT);
    hk_render();
    hk_expect_led_class(0, 'm');
}

TEST(H_LED_MOUSE, "主机-灯光", "鼠标青灯") {
    hk_begin(0);
    to_mouse();
    hk_render();
    hk_expect_led_class(0, 'c');
}

TEST(H_LED_OFF, "主机-灯光", "关闭红 / 再开 Normal 蓝") {
    hk_begin(0);
    hk_render();
    hk_expect_led_class(0, 'g'); /* Insert 绿 */
    /* 第一次按：关 → BASE，红 */
    hk_press(K_RALT); hk_tap(K_V); hk_release(K_RALT);
    hk_expect_layer(0);
    hk_render();
    hk_expect_led_class(0, 'r');
    /* 第二次按：开 → NORMAL，蓝 */
    hk_press(K_RALT); hk_tap(K_V); hk_release(K_RALT);
    hk_expect_layer(8);
    hk_render();
    hk_expect_led_class(0, 'b');
}

TEST(H_LED_GRACE, "主机-灯光", "橙只由 Normal 空闲 Esc 回 Insert 开启") {
    hk_begin(0);
    to_normal();
    hk_tap(K_ESC); /* 开窗 */
    hk_render();
    hk_expect_led_class(0, 'o');
    hk_advance(3100);
    hk_render();
    hk_expect_led_class(0, 'g'); /* 窗过期回绿 */
}

TEST(H_LED_PATH_NO_ORANGE, "主机-灯光", "其余进 Insert 路径不亮橙（i 后为绿）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_I);
    hk_render();
    hk_expect_led_class(0, 'g');
}

TEST(H_LED_WRITE_SET, "主机-灯光", "用户渲染只写 LED 0/80（不得写 84、不得写侧灯）") {
    hk_begin(0);
    hk_render();
    const char *ok1 = "0,80";
    const char *ok2 = "0";
    (void)ok1;
    (void)ok2;
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        if (!hk_led_user_written(i)) continue;
        if (i != 0 && i != 80)
            hk_fail("用户渲染写了 LED %d（只允许 0 与 80，且 84 绝对禁止，侧灯不参与）", i);
    }
    if (!hk_led_user_written(0)) hk_fail("主锚点 LED 0 必须写");
}

TEST(H_LED_RETURN_TRUE, "主机-灯光", "rgb_matrix_indicators_user() 必须返回 true（D-18）") {
    hk_begin(0);
    hk_render();
    if (hk_rgb_user_returned_false()) hk_fail("user 钩子返回 false -> 原厂电量数字/84 号置黑被短路");
    if (!hk_rgb_user_return()) hk_fail("user 钩子返回值为 false");
}

/* ---------------- 边界 / 零周期 ---------------- */
TEST(H_NO_PERIODIC, "主机-边界", "连续 2000 次周期钩子零帧（零周期发键）") {
    hk_begin(0);
    to_normal();
    hk_tap(K_3); /* 挂一个 pending，防漏测“周期推进状态机” */
    unsigned n = hk_run_periodic(2000);
    if (n != 0) hk_fail("周期钩子产生了 %u 帧（违反零周期发键）", n);
    hk_expect_layer(8);
}

TEST(H_ESC_ZERO_MS, "主机-边界", "Esc 按下即放（0ms）不得异常") {
    hk_begin(0);
    hk_tap(K_ESC);
    hk_expect_zero_frames();
    hk_expect_layer(8);
}

TEST(H_TOGGLE_RAPID, "主机-边界", "连续开关 Vim 10 次后状态一致（偶数次=开启）") {
    hk_begin(0);
    for (int i = 0; i < 10; i++) {
        hk_press(K_RALT);
        hk_tap(K_V);
        hk_release(K_RALT);
    }
    hk_expect_layer(8); /* 10 次 = 开/关各 5 次，回到开启（NORMAL） */
    hk_tap(K_ESC);      /* Normal 空闲 Esc → Insert */
    hk_tap(K_A);
    hk_expect_actions("ESC,A");
}

TEST(H_MOUSE_INOUT, "主机-边界", "连续进出鼠标 10 次不残留状态") {
    hk_begin(0);
    to_normal();
    for (int i = 0; i < 10; i++) {
        hk_press(K_RALT);
        hk_tap(K_M);
        hk_release(K_RALT);
        hk_expect_layer(14);
        hk_press(K_RALT);
        hk_tap(K_M); /* 再按 M 退出 */
        hk_release(K_RALT);
        hk_expect_layer(8);
    }
    hk_tap(K_J);
    hk_expect_layer(8);
}

const hk_test_t hk_tests_mouse_altfn[] = {
    REG(H_MOUSE_ENTER, "主机-鼠标", "右Alt+M 进鼠标"),
    REG(H_MOUSE_HJKL, "主机-鼠标", "h/j/k/l 指针"),
    REG(H_MOUSE_ARROWS, "主机-鼠标", "物理方向键不退出"),
    REG(H_MOUSE_SCROLL, "主机-鼠标", "Shift+J/K 滚轮"),
    REG(H_MOUSE_SPACE, "主机-鼠标", "Space 左键按住"),
    REG(H_MOUSE_ENTER_BTN, "主机-鼠标", "Enter 右键"),
    REG(H_MOUSE_SHIFT_NOT_EXIT, "主机-鼠标", "Shift 不退出"),
    REG(H_MOUSE_CTRL_EXIT2, "主机-鼠标", "Ctrl 退出并重识别"),
    REG(H_MOUSE_OTHER_EXIT, "主机-鼠标", "其它键退出重识别"),
    REG(H_MOUSE_ESC_EXIT, "主机-鼠标", "Esc 退出零帧"),
    REG(H_MOUSE_FKEY, "主机-鼠标", "鼠标内右Alt+1=F1"),
    REG(H_MOUSE_RALT_NOEXIT, "主机-鼠标", "右Alt 不退出鼠标"),
    REG(H_TOGGLE_OFF, "主机-FUNCTION", "右Alt+V 开关"),
    REG(H_FUNC_FKEYS, "主机-FUNCTION", "F 区入口"),
    REG(H_FUNC_NOKEY, "主机-FUNCTION", "层15 KC_NO 零帧"),
    REG(H_FUNC_VOLUME, "主机-FUNCTION", "音量/亮度"),
    REG(H_FUNC_BAT, "主机-FUNCTION", "电量 BAT_SHOW"),
    REG(H_FUNC_LINK, "主机-FUNCTION", "蓝牙/2.4G 码"),
    REG(H_FUNC_RALT_FN, "主机-FUNCTION", "右Alt+Fn 零帧"),
    REG(H_FN_CUSTOM, "主机-原厂Fn", "原厂自定义码放行"),
    REG(H_FN_SIDE_LAYER, "主机-原厂Fn", "Fn+M 侧灯层"),
    REG(H_LED_INSERT, "主机-灯光", "Insert 绿"),
    REG(H_LED_NORMAL, "主机-灯光", "Normal 蓝"),
    REG(H_LED_COUNT, "主机-灯光", "count 黄"),
    REG(H_LED_VISUAL, "主机-灯光", "Visual 紫（count 不覆盖）"),
    REG(H_LED_VLINE, "主机-灯光", "VLINE 洋红"),
    REG(H_LED_MOUSE, "主机-灯光", "鼠标青"),
    REG(H_LED_OFF, "主机-灯光", "关闭红"),
    REG(H_LED_GRACE, "主机-灯光", "宽限橙"),
    REG(H_LED_PATH_NO_ORANGE, "主机-灯光", "i 后不亮橙"),
    REG(H_LED_WRITE_SET, "主机-灯光", "LED 落点 ⊆{0,80}"),
    REG(H_LED_RETURN_TRUE, "主机-灯光", "user 渲染返回 true"),
    REG(H_NO_PERIODIC, "主机-边界", "零周期钩子"),
    REG(H_ESC_ZERO_MS, "主机-边界", "0ms Esc"),
    REG(H_TOGGLE_RAPID, "主机-边界", "连续开关 10 次"),
    REG(H_MOUSE_INOUT, "主机-边界", "连续进出鼠标 10 次"),
};
const unsigned hk_tests_mouse_altfn_n = sizeof(hk_tests_mouse_altfn) / sizeof(hk_tests_mouse_altfn[0]);
