/*
 * 灯光状态（README §2.1.5；承接报告 §3.2 双锚点 LED 0 / LED 80）
 *
 * 颜色判据兼容两种亮度策略（X-08）：固定基色，或 基色 × get_val()/255（下限 24）。
 */
#include "cases.h"

#define LED_PRIMARY   0
#define LED_SECONDARY 80
#define LED_UNUSED    84

static void check_only_anchors(void) {
    /* 允许写 {0} 或 {0,80}；不得写 84，不得整屏染色 */
    EXPECT_LED_ONLY_ANCHORS();
    EXPECT_LED_WRITTEN(LED_UNUSED, false);
}

TEST("H-2.1.5-01", "Insert 绿灯（LED 0 = 0,128,0；LED 80 = 0,64,0）", light_insert) {
    SETUP_MAC();
    h_render();
    EXPECT_LED(LED_PRIMARY, 0, 128, 0);
    /* X-08：主方案双锚点；若承接报告声明 B 方案（只写 LED 0）则 LED 80 可不写 */
    int r80 = 0, g80 = 0, b80 = 0;
    if (h_led_last(LED_SECONDARY, &r80, &g80, &b80)) {
        EXPECT_LED(LED_SECONDARY, 0, 64, 0);
    }
    check_only_anchors();
    H_CHECK(h_led_user_ok()); /* 必须返回 true（承接 D-18） */
}

TEST("H-2.1.5-02", "Normal 蓝灯（0,0,128）", light_normal) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_render();
    EXPECT_LED(LED_PRIMARY, 0, 0, 128);
}

TEST("H-2.1.5-03", "Normal + count 黄灯（127,128,0）", light_count) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_render();
    EXPECT_LED(LED_PRIMARY, 127, 128, 0);
}

TEST("H-2.1.5-04", "Visual 紫灯（63,0,128）；VLINE 洋红（128,0,127）", light_visual_vline) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_render();
    EXPECT_LED(LED_PRIMARY, 63, 0, 128);

    SETUP_MAC();
    ENTER_VLINE();
    h_render();
    EXPECT_LED(LED_PRIMARY, 128, 0, 127);
}

TEST("H-2.1.5-05", "鼠标模式青灯（0,127,128）", light_mouse) {
    SETUP_MAC();
    ENTER_MOUSE();
    h_render();
    EXPECT_LED(LED_PRIMARY, 0, 127, 128);
}

TEST("H-2.1.5-06", "Vim 关闭红灯（128,0,0）", light_off) {
    SETUP_MAC();
    VIM_TOGGLE(); /* 关闭 */
    h_render();
    EXPECT_LED(LED_PRIMARY, 128, 0, 0);
}

TEST("H-2.1.5-07", "橙灯只由「Normal 空闲 Esc 回 Insert」开启", light_grace_orange) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_ESC); /* Normal 空闲 Esc → Insert + 开窗 */
    h_render();
    EXPECT_LED(LED_PRIMARY, 128, 63, 0);

    /* 2.9s 仍橙，3.0s 变绿 */
    h_advance(2900);
    h_render();
    EXPECT_LED(LED_PRIMARY, 128, 63, 0);
    h_advance(100);
    h_render();
    EXPECT_LED(LED_PRIMARY, 0, 128, 0);
}

TEST("H-2.1.5-08", "其它进 Insert 路径不亮橙（i）", light_no_orange_on_i) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_I);
    h_render();
    EXPECT_LED(LED_PRIMARY, 0, 128, 0);
}

TEST("H-2.1.5-09", "count 黄灯不覆盖 Visual（仍紫）", light_count_not_over_visual) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_3);
    h_render();
    EXPECT_LED(LED_PRIMARY, 63, 0, 128);
}

TEST("H-2.1.5-10", "操作符层沿用父模式颜色（Normal→蓝；带 count→黄）", light_operator) {
    SETUP_MAC();
    ENTER_OP(POS_D);
    h_render();
    EXPECT_LED(LED_PRIMARY, 0, 0, 128);

    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_tap(POS_D);
    h_render();
    EXPECT_LED(LED_PRIMARY, 127, 128, 0);
}

TEST("H-2.1.5-11", "8 色两两可区分（同一渲染帧内取 LED0 颜色比较）", light_8_distinct) {
    int cols[8][3];
    int n = 0;

    SETUP_MAC();
    h_render();
    h_led_last(LED_PRIMARY, &cols[n][0], &cols[n][1], &cols[n][2]); n++;

    SETUP_MAC(); ENTER_NORMAL(); h_render();
    h_led_last(LED_PRIMARY, &cols[n][0], &cols[n][1], &cols[n][2]); n++;

    SETUP_MAC(); ENTER_NORMAL(); h_tap(POS_3); h_render();
    h_led_last(LED_PRIMARY, &cols[n][0], &cols[n][1], &cols[n][2]); n++;

    SETUP_MAC(); ENTER_VISUAL(); h_render();
    h_led_last(LED_PRIMARY, &cols[n][0], &cols[n][1], &cols[n][2]); n++;

    SETUP_MAC(); ENTER_VLINE(); h_render();
    h_led_last(LED_PRIMARY, &cols[n][0], &cols[n][1], &cols[n][2]); n++;

    SETUP_MAC(); ENTER_MOUSE(); h_render();
    h_led_last(LED_PRIMARY, &cols[n][0], &cols[n][1], &cols[n][2]); n++;

    SETUP_MAC(); VIM_TOGGLE(); h_render();
    h_led_last(LED_PRIMARY, &cols[n][0], &cols[n][1], &cols[n][2]); n++;

    SETUP_MAC(); ENTER_NORMAL(); h_tap(POS_ESC); h_render(); /* 橙 */
    h_led_last(LED_PRIMARY, &cols[n][0], &cols[n][1], &cols[n][2]); n++;

    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            int d = abs(cols[i][0] - cols[j][0]) + abs(cols[i][1] - cols[j][1]) + abs(cols[i][2] - cols[j][2]);
            if (d < 24) h_fail("第 %d 色 (%d,%d,%d) 与第 %d 色 (%d,%d,%d) 不可区分", i, cols[i][0], cols[i][1],
                               cols[i][2], j, cols[j][0], cols[j][1], cols[j][2]);
        }
    }
}

TEST("H-2.1.5-12", "写过的 LED 索引 ⊆ {0,80}，且不写 84（承接 X-08/X-09）", light_anchors) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_3);
    h_render();
    check_only_anchors();
}

TEST("H-2.1.5-13", "渲染钩子存在且返回 true（承接 D-18）", light_hook_true) {
    SETUP_MAC();
    h_render();
    H_CHECK(h_led_user_ok());
}

TEST("H-2.1.5-14", "宽限窗内反复渲染颜色稳定（32 位计时不误判）", light_grace_stable) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_ESC);
    for (int i = 0; i < 5; i++) {
        h_advance(400);
        h_render();
        EXPECT_LED(LED_PRIMARY, 128, 63, 0);
    }
}
