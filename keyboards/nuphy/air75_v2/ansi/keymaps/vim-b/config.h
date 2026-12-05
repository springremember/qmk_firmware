/* Air75 V2 Vim 键图（B 版）——keymap 级配置
 *
 * 约束（规格 §1.2.3 / 承接报告 D-01 / D-14）：
 *  - VIA 只编辑 0-7 层（DYNAMIC_KEYMAP_LAYER_COUNT=8）
 *  - Vim 层 8-15 走静态 keymap，需要 32 位层状态与 MAX_LAYER=16
 *  - 原厂键盘 config.h 保持不动，全部覆盖只在本文件做
 */
#pragma once

/* 32 位层状态：16 层 + 备用，避免动态键图按 DKL=8 把位宽压成 8 位 */
#define LAYER_STATE_32BIT
/* 层号上限必须显式给出，否则 QMK 会退化为 MAX_LAYER=DKL=8（层 8-15 不可寻址） */
#define MAX_LAYER 16
/* VIA 动态键图只管 0-7；8-15 是静态 Vim 层（依赖核心补丁 61df67af 回落静态键图）
 * 键盘级 config.h 已定义 12，这里必须显式覆盖（先 undef，避免 -Werror 重定义警告） */
#undef DYNAMIC_KEYMAP_LAYER_COUNT
#define DYNAMIC_KEYMAP_LAYER_COUNT 8

/* 本 keymap 不引入新的周期任务；TAP_CODE_DELAY 沿用原厂 8ms，但 glue 用 register/unregister 发键 */
