/*
qmk-vim-alt / NuPhy Air75 V2 —— 原厂环境适配（仅固件构建）

提供 vim_lights.c 的平台钩子强定义：
  - 链路状态：dev_info.link_mode / rf_state（ansi.h）
  - 侧灯写入：set_left_rgb（side.c），只写左侧灯（2026-12-05 裁决）
未连接（USB 未插且无线未连）时 vim_link_connected 返回 false，状态灯让位原厂。
主机测试不编译本文件，由 vim_lights.c 的弱定义退回默认。
*/
#include "vim.h"
#include "ansi.h"

extern DEV_INFO_STRUCT dev_info;

void set_left_rgb(uint8_t r, uint8_t g, uint8_t b);

bool vim_platform_link_connected(void) {
    if (dev_info.link_mode == LINK_USB) return true;
    return dev_info.rf_state == RF_CONNECT;
}

void vim_platform_side_set(uint8_t r, uint8_t g, uint8_t b) {
    /* 2026-12-05 裁决：Vim 状态灯只用左侧 6 颗侧灯；右侧保留原厂指示 */
    set_left_rgb(r, g, b);
}


/* 方案 A：Vim 开启且链路已连接 → 接管左侧灯 */
bool vim_side_active(void) {
    return vim_is_enabled() && vim_platform_link_connected();
}
