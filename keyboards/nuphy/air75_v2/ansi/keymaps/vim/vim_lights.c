/*
qmk-vim-alt / NuPhy Air75 V2 —— RGB 状态灯（规格 §2.1.5 + 承接报告 §3.2）

落点（承接报告 §3.2 主方案）：
  - 主锚点 LED 0（Esc），V=128
  - 辅锚点 LED 80（Space），V=64
  - 其余 82 颗键灯不写，保留用户动画；不写 LED 84、不写侧灯

8 色（基色按承接报告 §3.2；实际输出随用户亮度缩放）：
  Insert 绿 (0,128,0)     宽限 橙 (128,63,0)   Normal 蓝 (0,0,128)
  Normal+count 黄 (127,128,0)  Visual 紫 (63,0,128)  VLINE 洋红 (128,0,127)
  Mouse 青 (0,127,128)    Vim 关 红 (128,0,0)

亮度策略（承接报告 §3.2 策略 1）：实际 = 基色 × rgb_matrix_get_val() / 255，
并设下限 24，避免用户调暗后状态灯消失。Esc 锚点用基色，Space 锚点用基色的一半。

必须返回 true：原厂 rgb_matrix_indicators_kb() 在 user 返回 false 时短路，
会跳过 BAT_NUM 绘制与 84 号灯置黑（承接报告 D-18）。
*/
#include "vim.h"

#include "rgb_matrix.h"

/* 单通道亮度缩放：跟随用户亮度，下限 24（避免调暗后不可见） */
/* 平台钩子：固件由 vim_platform.c 提供强定义；主机测试不编译该文件，退回默认
 * （默认视为已连接、侧灯不写，保证测试只验证状态机与主灯）。 */
__attribute__((weak)) bool vim_platform_link_connected(void) { return true; }
__attribute__((weak)) void vim_platform_side_set(uint8_t r, uint8_t g, uint8_t b) {
    (void)r; (void)g; (void)b;
}

/* 链路已连接：USB 或无线已连；未连接时状态灯全部让位给原厂显示 */
static bool vim_link_connected(void) { return vim_platform_link_connected(); }

static uint8_t scale_channel(uint8_t base) {
    if (base == 0) return 0;
    uint16_t v = (uint16_t)base * rgb_matrix_get_val() / 255;
    if (v < 24) v = 24;
    return (uint8_t)v;
}

/* 渲染入口：由 keymap.c 的 rgb_matrix_indicators_user() 调用（实现见本文件）。
 * 返回值由 keymap.c 固定为 true（原厂 D-18 要求）。 */
/* 按当前状态取基色 */
static void vim_light_color(uint8_t *pr, uint8_t *pg, uint8_t *pb) {
    uint8_t r = 0, g = 0, b = 0;

    switch (vim_light_state()) {
        case VIM_LIGHT_INSERT:
            r = 0;
            g = 128;
            b = 0;
            break;
        case VIM_LIGHT_GRACE:
            r = 128;
            g = 63;
            b = 0;
            break;
        case VIM_LIGHT_NORMAL:
            r = 0;
            g = 0;
            b = 128;
            break;
        case VIM_LIGHT_NORMAL_COUNT:
            r = 127;
            g = 128;
            b = 0;
            break;
        case VIM_LIGHT_VISUAL:
            r = 63;
            g = 0;
            b = 128;
            break;
        case VIM_LIGHT_VLINE:
            r = 128;
            g = 0;
            b = 127;
            break;
        case VIM_LIGHT_MOUSE:
            r = 0;
            g = 127;
            b = 128;
            break;
        case VIM_LIGHT_OFF:
        default:
            r = 128;
            g = 0;
            b = 0;
            break;
    }
    *pr = r; *pg = g; *pb = b;
}

/* 单颗灯渲染：供 rgb_matrix_indicators_advanced_user 每帧调用（effect 渲染过程中） */
void vim_lights_render_led(uint8_t idx) {
    if (!vim_link_connected()) return; /* 未连接：保持原厂模式 */
    uint8_t r = 0, g = 0, b = 0;
    vim_light_color(&r, &g, &b);
    if (idx == 0) {
        rgb_matrix_set_color(0, scale_channel(r), scale_channel(g), scale_channel(b));
    } else if (idx == 80) {
        rgb_matrix_set_color(80, scale_channel((uint8_t)(r / 2)), scale_channel((uint8_t)(g / 2)), scale_channel((uint8_t)(b / 2)));
    }
}

bool vim_lights_render(void) {
    if (!vim_link_connected()) return true; /* 未连接：保持原厂模式 */
    uint8_t r = 0, g = 0, b = 0;
    vim_light_color(&r, &g, &b);

    rgb_matrix_set_color(0, scale_channel(r), scale_channel(g), scale_channel(b)); /* Esc：主锚点 */
    /* Space：辅锚点，基色减半后再跟随用户亮度 */
    rgb_matrix_set_color(80, scale_channel((uint8_t)(r / 2)), scale_channel((uint8_t)(g / 2)), scale_channel((uint8_t)(b / 2)));
    return true;
}
/* 侧灯渲染：已连接时用状态色覆盖侧灯（housekeeping_task_user 调用，在原厂 side_led_show 之后）；
 * 未连接时不写，让原厂链路/配对指示照常显示。 */
void vim_lights_render_side(void) {
    if (!vim_link_connected()) return;
    /* 限流：每 50ms 最多写一次，且状态未变不重复写（避免占用原厂时序） */
    static uint32_t last_ms = 0;
    static uint8_t  last_state = 0xFF;
    uint8_t st = vim_light_state();
    if (st == last_state && timer_elapsed32(last_ms) < 50) return;
    last_ms    = timer_read32();
    last_state = st;
    uint8_t r = 0, g = 0, b = 0;
    vim_light_color(&r, &g, &b);
    vim_platform_side_set(r, g, b);
}
