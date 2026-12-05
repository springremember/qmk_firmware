/*
 * -noraw 变体：模拟「主机夹具没有矩阵几何」，验证 raw 缺失时退回修饰影子。
 *
 * 说明：当前实现的 vim_mods_effective() 内部直接调用静态 raw_scan()，不再经过
 * vim_platform_raw_* 弱钩子（复审待改）；因此这里用链接器 --wrap 包住
 * vim_key_at()：把 7 个候选修饰位在「BASE 层查询」时统一报 KC_NO，
 * 使 raw_scan() 认为这些位「不是修饰键 / 不可观测」，从而退回影子。
 * 只链接进 `产物/host-tests-<keymap>-noraw`，不影响正常主机测试。
 */
#include "quantum.h"

uint16_t __real_vim_key_at(uint8_t layer, uint8_t row, uint8_t col);

uint16_t __wrap_vim_key_at(uint8_t layer, uint8_t row, uint8_t col) {
    /* 只影响 raw_scan 的「候选修饰位」探测；其余查询照常 */
    if (row == 4 && (col == 0 || col == 13)) return KC_NO;      /* LShift / RShift */
    if (row == 5 && (col == 0 || col == 1 || col == 2)) return KC_NO; /* LCtrl / Alt / GUI */
    if (row == 3 && (col == 14 || col == 0)) return KC_NO;      /* RCtrl / Caps */
    return __real_vim_key_at(layer, row, col);
}

/* 保留旧钩子的强符号覆盖：兼容仍走 vim_platform_raw_* 的实现版本 */
uint8_t vim_platform_raw_mods(void) { return 0; }
uint8_t vim_platform_raw_known_mask(void) { return 0; }
