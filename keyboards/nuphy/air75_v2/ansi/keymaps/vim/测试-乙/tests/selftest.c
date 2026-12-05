/* B 版测试代码 —— 夹具自检：证明 stub/帧模型/断言本身可信（与被测实现无关） */
#include "test_common.h"

TEST(ST_TAP, "自检-夹具", "tap 产生 1 个动作 + 2 帧") {
    hk_begin(0);
    hk_tap(KP(0, 0)); /* KC_A */
    hk_expect_actions("A");
    hk_expect_frame_count(2);
}

TEST(ST_TRNS, "自检-夹具", "KC_TRNS 下钻到低层") {
    hk_begin(0);
    hk_set_default_layer(1);
    hk_tap(KP(0, 0)); /* 层1 = KC_C */
    hk_expect_actions("C");
}

TEST(ST_LAYER, "自检-夹具", "layer_move 互斥、layer_on/off 叠加") {
    hk_begin(0);
    layer_move(1);
    hk_expect_layer(1);
    layer_on(0);
    hk_expect_layer_mask(L(0) | L(1));
    layer_off(1);
    hk_expect_layer(0);
}

TEST(ST_MOD, "自检-夹具", "修饰键单独按下只发修饰帧、不产生动作") {
    hk_begin(0);
    hk_press(KP(0, 2)); /* KC_LSFT */
    hk_expect_frame_count(1);
    if (hk_mods() != MOD_LSFT) hk_fail("期望 LSFT，实际 0x%02X", hk_mods());
    hk_release(KP(0, 2));
    hk_expect_frame_count(2);
    hk_expect_actions("");
}

TEST(ST_MOUSE, "自检-夹具", "鼠标键码产生鼠标帧（不去重）") {
    hk_begin(0);
    hk_press(KP(0, 3)); /* MS_BTN1 */
    hk_expect_mouse_buttons(1);
    hk_release(KP(0, 3));
    hk_expect_mouse_buttons(0);
}

TEST(ST_CLOCK, "自检-夹具", "虚拟时钟可推进、32 位可回绕") {
    hk_begin(0);
    if (hk_now() != 0) hk_fail("时钟初值应为 0");
    hk_advance(1234);
    if (hk_now() != 1234) hk_fail("推进后应为 1234，实际 %u", hk_now());
    timer_init();
    if (timer_read32() != 1234) hk_fail("timer_read32 与虚拟时钟不一致");
}

TEST(ST_DEDUPE, "自检-夹具", "相同键盘报告去重（第二次 flush 不再发帧）") {
    hk_begin(0);
    send_keyboard_report(); /* 首次 flush 可能发一帧空报告（等价上电） */
    unsigned first = hf_count();
    send_keyboard_report();
    send_keyboard_report();
    if (hf_count() != first) hk_fail("重复 flush 产生了新帧（%u -> %u）", first, hf_count());
}

TEST(ST_LAYER_SWITCH_KEY, "自检-夹具", "MO() 按下/松开切层（QMK 默认动作）") {
    hk_begin(0);
    /* 直接驱动默认动作分派，验证替身的 MO 语义 */
    hk_default_action(MO(1), true);
    hk_expect_layer_mask(L(0) | L(1));
    hk_default_action(MO(1), false);
    hk_expect_layer(0);
}

const hk_test_t hk_tests_selftest[] = {
    REG(ST_TAP, "自检-夹具", "tap 动作与帧"),
    REG(ST_TRNS, "自检-夹具", "TRNS 下钻"),
    REG(ST_LAYER, "自检-夹具", "层叠加/互斥"),
    REG(ST_MOD, "自检-夹具", "修饰帧"),
    REG(ST_MOUSE, "自检-夹具", "鼠标帧"),
    REG(ST_CLOCK, "自检-夹具", "虚拟时钟"),
    REG(ST_DEDUPE, "自检-夹具", "报告去重"),
    REG(ST_LAYER_SWITCH_KEY, "自检-夹具", "MO 切层"),
};
const unsigned hk_tests_selftest_n = sizeof(hk_tests_selftest) / sizeof(hk_tests_selftest[0]);
