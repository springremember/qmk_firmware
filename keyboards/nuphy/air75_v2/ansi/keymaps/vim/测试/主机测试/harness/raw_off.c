/*
 * -noraw 变体：强符号覆盖实现里「读 raw matrix」的两个弱钩子，模拟夹具没有矩阵几何。
 *   - vim_platform_raw_mods()       : 看不到任何物理修饰 → 0
 *   - vim_platform_raw_known_mask() : 一个修饰位都不可观测 → 0（实现据此退回影子）
 * 只链接进 `产物/host-tests-<keymap>-noraw`，不影响正常主机测试。
 */
#include "quantum.h"

uint8_t vim_platform_raw_mods(void) { return 0; }
uint8_t vim_platform_raw_known_mask(void) { return 0; }
