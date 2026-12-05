/*
 * 夹具自检（F-18）：先证明夹具本身可信，再相信功能用例的结论。
 *
 * 这些用例不依赖 Vim 实现（被测实现不存在也应全绿），验证：
 *   - 6KRO 报告去重、和弦单报告；
 *   - 层 move/on/off 语义、最高位求层；
 *   - 32 位定时器与回绕；
 *   - raw/matrix 双快照可独立注入；
 *   - 默认动作（BASE 层普通键/修饰键）能到达宿主。
 */
#include "cases.h"

TEST("H-SELF-01", "夹具：Mac 档 BASE 层 A 键发送 KC_A", selftest_mac_a) {
    SETUP_MAC();
    EXPECT_DEFAULT(L_BASE_MAC);
    int m = h_mark();
    h_tap(POS_A);
    EXPECT_KEYS("A");
    H_CHECK(h_frame_count() > m);
    /* 按下与松开各一帧（6KRO 去重后） */
    H_CHECK(h_frame_count() - m == 2);
    (void)m;
}

TEST("H-SELF-02", "夹具：Win 档 Caps(3,0) 落 BASE 的 KC_LCTL，与 C 组成 LCTL+C", selftest_win_caps) {
    SETUP_WIN();
    EXPECT_DEFAULT(L_BASE_WIN);
    h_press(POS_CAPS);
    int m = h_mark();
    h_tap(POS_C);
    EXPECT_KEYS("LCTL+C");
    h_release(POS_CAPS);
    (void)m;
    /* Caps 位解析出的键码必须是 KC_LCTL（不是 KC_CAPS） */
    h_press(POS_CAPS);
    EXPECT_LAST_KEY(KC_LCTL);
    h_release(POS_CAPS);
}

TEST("H-SELF-03", "夹具：32 位 timer 与回绕", selftest_timer_wrap) {
    h_reset();
    h_set_time(0xFFFFFF00u);
    uint32_t start = timer_read32();
    h_set_time(0x00000100u);
    H_CHECK(timer_elapsed32(start) == 0x200u);
    H_CHECK(timer_read32() == 0x100u);
    h_set_time(199);
    H_CHECK(timer_elapsed32(0) == 199);
}

TEST("H-SELF-04", "夹具：layer_move 单层 / layer_on-off 叠加", selftest_layers) {
    h_reset();
    EXPECT_LAYER(0);
    layer_on(L_NORMAL);
    layer_on(L_FUNCTION);
    EXPECT_LAYER((1u << L_NORMAL) | (1u << L_FUNCTION));
    H_CHECK(h_highest() == L_FUNCTION);
    layer_off(L_FUNCTION);
    EXPECT_LAYER(1u << L_NORMAL);
    layer_move(L_VISUAL);
    EXPECT_LAYER(1u << L_VISUAL);
    H_CHECK(h_highest() == L_VISUAL);
    default_layer_set(1u << L_BASE_WIN);
    EXPECT_DEFAULT(L_BASE_WIN);
    H_CHECK(h_base_layer() == L_BASE_WIN);
}

TEST("H-SELF-05", "夹具：raw/matrix 双快照可独立注入", selftest_raw_matrix) {
    h_reset();
    h_raw_set(POS_RSFT, true);
    H_CHECK(h_pressed(POS_RSFT));
    H_CHECK((matrix_get_row(4) & ((matrix_row_t)1 << 13)) == 0);
    h_matrix_set(POS_RSFT, true);
    H_CHECK((matrix[4] & ((matrix_row_t)1 << 13)) != 0);
    h_raw_set(POS_RSFT, false);
    H_CHECK(!h_pressed(POS_RSFT));
    H_CHECK((matrix[4] & ((matrix_row_t)1 << 13)) != 0);
    h_clear_matrix();
    H_CHECK(matrix[4] == 0 && raw_matrix[4] == 0);
}

TEST("H-SELF-06", "夹具：6KRO 报告去重与和弦单报告", selftest_chord) {
    h_reset();
    int m = h_mark();
    register_code16(LCTL(KC_X));
    /* 和弦：一份报告同时含修饰与键码 */
    H_CHECK(h_frame_count() - m == 1);
    H_CHECK(h_frame(0)->mods == MOD_BIT_LCTRL);
    H_CHECK(h_frame(0)->keys[0] == KC_X);
    unregister_code16(LCTL(KC_X));
    H_CHECK(h_frame_count() - m == 2);
    /* 再发同样报告应被去重（不产生第三帧） */
    send_keyboard_report();
    H_CHECK(h_frame_count() - m == 2);
}

TEST("H-SELF-07", "夹具：默认动作层键 MO/TO 生效", selftest_layer_keys) {
    h_reset();
    layer_move(L_BASE_MAC);
    default_layer_set(1u << L_BASE_MAC);
    h_probe_keycode(MO(L_SIDE), true);
    EXPECT_LAYER((1u << L_BASE_MAC) | (1u << L_SIDE));
    h_probe_keycode(MO(L_SIDE), false);
    EXPECT_LAYER(1u << L_BASE_MAC);
    h_probe_keycode(TO(L_D_OP), true);
    EXPECT_LAYER(1u << L_D_OP);
}
