/*
 * qmk-vim-alt / NuPhy Air75 V2 / A 版实现（vim-a）
 *
 * Vim 引擎对外接口：keymap.c 只做「层表 + QMK 钩子转发」，全部运行期逻辑在
 * vim_engine.c 中。
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "quantum.h"

/* process_record_user 转发入口：返回 false = 已消费（含 release 配对）。 */
bool vim_engine_process(uint16_t keycode, keyrecord_t *record);

/* rgb_matrix_indicators_user 转发入口：必须返回 true（承接报告 D-18）。 */
bool vim_engine_render(void);

/* keyboard_post_init_user：初始化运行期状态（不写 EEPROM）。 */
void vim_engine_init(void);

/* layer_state_set_user：内部切换用标志保护，外部切层时做最小清理。 */
layer_state_t vim_engine_layer_state_set(layer_state_t state);

/* ------------------------------------------------------------------------- */
/* 可替换的物理矩阵钩子（README §2.10.2）                                      */
/* ------------------------------------------------------------------------- */
/* 生产固件读 quantum/matrix_common.c 的 raw_matrix（去抖前）；主机测试夹具若
 * 没有矩阵几何，可提供强符号 vim_raw_available() 返回 false，退回顺序语义
 * （影子判定），引擎不得因此越界或崩溃。 */
bool vim_raw_available(void);
bool vim_raw_pressed(uint8_t row, uint8_t col);
