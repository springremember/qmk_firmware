/*
 * raw matrix 缺失时的回退语义（README §2.10.2 / 测试规则 F-09、C HC-11）
 *
 * 这些用例只在 `-noraw` 变体（链接 harness/raw_off.c，把实现的
 * vim_platform_raw_mods() 强符号覆盖为「看不见 raw」）里跑：
 *   - 顺序路径（修饰已按住）以修饰影子为准，Shift+D 必须成立；
 *   - 同 scan 竞态无法用 raw 补判时退回顺序语义（影子判定），不得崩溃/错层。
 */
#include "cases.h"

TEST("H-RAW-01", "无 raw 几何：顺序路径 Shift+D 仍按 D 执行", raw_off_sequential) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);
    h_sync_cursor();
    int m = h_mark();
    h_tap(POS_D);
    EXPECT_KEYS("LSFT+END LCTL+X");
    EXPECT_LAYER(1u << L_NORMAL);
    h_release(POS_LSFT);
    H_CHECK(h_count_key_press_since(m, KC_X) == 1);
}

TEST("H-RAW-02", "无 raw 几何：同 scan 退回影子（Shift 仍按住 → D）", raw_off_same_scan_shadow) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_press(POS_LSFT);          /* 影子：Shift 按住 */
    h_raw_set(POS_LSFT, false); /* raw 显示松开，但夹具无 raw 几何，不能据此改判 */
    h_sync_cursor();
    int m = h_mark();
    h_press(POS_D);
    /* 退回顺序语义：影子说 Shift 仍按住 → 大写 D（Shift+End, Ctrl+X） */
    H_CHECK(h_find_chord_index(m, MOD_BIT_LSHIFT, KC_END) >= 0);
    H_CHECK(h_find_chord_index(m, MOD_BIT_LCTRL, KC_X) >= 0);
    EXPECT_LAYER(1u << L_NORMAL);
    h_matrix_set(POS_LSFT, false);
    h_release(POS_LSFT);
}
