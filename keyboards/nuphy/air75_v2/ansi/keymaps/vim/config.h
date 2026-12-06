/*
Copyright 2023 @ Nuphy <https://nuphy.com/>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

/* =====================================================================
 * qmk-vim-alt 键盘层配置（规格 §5.8.8：层号集中定义，代码里不写死）
 * ---------------------------------------------------------------------
 * 原厂层：
 *   0 Mac BASE / 1 Mac Fn / 2 Win BASE / 3 Win Fn / 4 侧灯层
 * Vim 层：
 *   8 NORMAL / 9 D_OP / 10 C_OP / 11 Y_OP
 *   12 VISUAL / 13 VLINE / 14 MOUSE / 15 FUNCTION
 * ===================================================================== */
#define VIM_LAYER_BASE_MAC   0
#define VIM_LAYER_FN_MAC     1
#define VIM_LAYER_BASE_WIN   2
#define VIM_LAYER_FN_WIN     3
#define VIM_LAYER_SIDE       4

#define VIM_LAYER_NORMAL     8
#define VIM_LAYER_D_OP       9
#define VIM_LAYER_C_OP       10
#define VIM_LAYER_Y_OP       11
#define VIM_LAYER_VISUAL     12
#define VIM_LAYER_VLINE      13
#define VIM_LAYER_MOUSE      14
#define VIM_LAYER_FUNCTION   15

/* 哨兵：本键盘两档都存在，保留常量供通用检查逻辑使用 */
#define VIM_LAYER_NONE       0xFF

/* =====================================================================
 * 构建配置（规格 §1.2.3 + 承接报告 D-01/D-14）
 * ---------------------------------------------------------------------
 * 核心补丁 319ee871：MAX_LAYER 可独立于 DYNAMIC_KEYMAP_LAYER_COUNT；
 * 核心补丁 61df67af：层 >= DKL 时回落静态 keymap（层 8-15 隔离）。
 * ===================================================================== */
#define LAYER_STATE_32BIT
#define MAX_LAYER 16

/* VIA 只编辑 0-7；Vim 层 8-15 走静态 keymap */
#undef DYNAMIC_KEYMAP_LAYER_COUNT
#define DYNAMIC_KEYMAP_LAYER_COUNT 8

/* =====================================================================
 * 编译期静态断言（承接报告 D-14）
 * ===================================================================== */
#if !defined(LAYER_STATE_32BIT)
#    error "qmk-vim-alt: 必须使用 32 位层状态（LAYER_STATE_32BIT）"
#endif
#if MAX_LAYER != 16
#    error "qmk-vim-alt: MAX_LAYER 必须为 16（层 8-15 才可寻址）"
#endif
#if DYNAMIC_KEYMAP_LAYER_COUNT != 8
#    error "qmk-vim-alt: DYNAMIC_KEYMAP_LAYER_COUNT 必须为 8（VIA 只管 0-7）"
#endif

/* 层号两两不同（配置检查；哨兵不参与）
 * 评审-2 I-12：0-4 与 8-15 全部 13 个层号两两比较（共 78 对），不再只查子集。 */
#if (VIM_LAYER_BASE_MAC == VIM_LAYER_FN_MAC) || (VIM_LAYER_BASE_MAC == VIM_LAYER_BASE_WIN) || \
    (VIM_LAYER_BASE_MAC == VIM_LAYER_FN_WIN) || (VIM_LAYER_BASE_MAC == VIM_LAYER_SIDE) || \
    (VIM_LAYER_BASE_MAC == VIM_LAYER_NORMAL) || (VIM_LAYER_BASE_MAC == VIM_LAYER_D_OP) || \
    (VIM_LAYER_BASE_MAC == VIM_LAYER_C_OP) || (VIM_LAYER_BASE_MAC == VIM_LAYER_Y_OP) || \
    (VIM_LAYER_BASE_MAC == VIM_LAYER_VISUAL) || (VIM_LAYER_BASE_MAC == VIM_LAYER_VLINE) || \
    (VIM_LAYER_BASE_MAC == VIM_LAYER_MOUSE) || (VIM_LAYER_BASE_MAC == VIM_LAYER_FUNCTION) || \
    (VIM_LAYER_FN_MAC == VIM_LAYER_BASE_WIN) || (VIM_LAYER_FN_MAC == VIM_LAYER_FN_WIN) || \
    (VIM_LAYER_FN_MAC == VIM_LAYER_SIDE) || (VIM_LAYER_FN_MAC == VIM_LAYER_NORMAL) || \
    (VIM_LAYER_FN_MAC == VIM_LAYER_D_OP) || (VIM_LAYER_FN_MAC == VIM_LAYER_C_OP) || \
    (VIM_LAYER_FN_MAC == VIM_LAYER_Y_OP) || (VIM_LAYER_FN_MAC == VIM_LAYER_VISUAL) || \
    (VIM_LAYER_FN_MAC == VIM_LAYER_VLINE) || (VIM_LAYER_FN_MAC == VIM_LAYER_MOUSE) || \
    (VIM_LAYER_FN_MAC == VIM_LAYER_FUNCTION) || (VIM_LAYER_BASE_WIN == VIM_LAYER_FN_WIN) || \
    (VIM_LAYER_BASE_WIN == VIM_LAYER_SIDE) || (VIM_LAYER_BASE_WIN == VIM_LAYER_NORMAL) || \
    (VIM_LAYER_BASE_WIN == VIM_LAYER_D_OP) || (VIM_LAYER_BASE_WIN == VIM_LAYER_C_OP) || \
    (VIM_LAYER_BASE_WIN == VIM_LAYER_Y_OP) || (VIM_LAYER_BASE_WIN == VIM_LAYER_VISUAL) || \
    (VIM_LAYER_BASE_WIN == VIM_LAYER_VLINE) || (VIM_LAYER_BASE_WIN == VIM_LAYER_MOUSE) || \
    (VIM_LAYER_BASE_WIN == VIM_LAYER_FUNCTION) || (VIM_LAYER_FN_WIN == VIM_LAYER_SIDE) || \
    (VIM_LAYER_FN_WIN == VIM_LAYER_NORMAL) || (VIM_LAYER_FN_WIN == VIM_LAYER_D_OP) || \
    (VIM_LAYER_FN_WIN == VIM_LAYER_C_OP) || (VIM_LAYER_FN_WIN == VIM_LAYER_Y_OP) || \
    (VIM_LAYER_FN_WIN == VIM_LAYER_VISUAL) || (VIM_LAYER_FN_WIN == VIM_LAYER_VLINE) || \
    (VIM_LAYER_FN_WIN == VIM_LAYER_MOUSE) || (VIM_LAYER_FN_WIN == VIM_LAYER_FUNCTION) || \
    (VIM_LAYER_SIDE == VIM_LAYER_NORMAL) || (VIM_LAYER_SIDE == VIM_LAYER_D_OP) || \
    (VIM_LAYER_SIDE == VIM_LAYER_C_OP) || (VIM_LAYER_SIDE == VIM_LAYER_Y_OP) || \
    (VIM_LAYER_SIDE == VIM_LAYER_VISUAL) || (VIM_LAYER_SIDE == VIM_LAYER_VLINE) || \
    (VIM_LAYER_SIDE == VIM_LAYER_MOUSE) || (VIM_LAYER_SIDE == VIM_LAYER_FUNCTION) || \
    (VIM_LAYER_NORMAL == VIM_LAYER_D_OP) || (VIM_LAYER_NORMAL == VIM_LAYER_C_OP) || \
    (VIM_LAYER_NORMAL == VIM_LAYER_Y_OP) || (VIM_LAYER_NORMAL == VIM_LAYER_VISUAL) || \
    (VIM_LAYER_NORMAL == VIM_LAYER_VLINE) || (VIM_LAYER_NORMAL == VIM_LAYER_MOUSE) || \
    (VIM_LAYER_NORMAL == VIM_LAYER_FUNCTION) || (VIM_LAYER_D_OP == VIM_LAYER_C_OP) || \
    (VIM_LAYER_D_OP == VIM_LAYER_Y_OP) || (VIM_LAYER_D_OP == VIM_LAYER_VISUAL) || \
    (VIM_LAYER_D_OP == VIM_LAYER_VLINE) || (VIM_LAYER_D_OP == VIM_LAYER_MOUSE) || \
    (VIM_LAYER_D_OP == VIM_LAYER_FUNCTION) || (VIM_LAYER_C_OP == VIM_LAYER_Y_OP) || \
    (VIM_LAYER_C_OP == VIM_LAYER_VISUAL) || (VIM_LAYER_C_OP == VIM_LAYER_VLINE) || \
    (VIM_LAYER_C_OP == VIM_LAYER_MOUSE) || (VIM_LAYER_C_OP == VIM_LAYER_FUNCTION) || \
    (VIM_LAYER_Y_OP == VIM_LAYER_VISUAL) || (VIM_LAYER_Y_OP == VIM_LAYER_VLINE) || \
    (VIM_LAYER_Y_OP == VIM_LAYER_MOUSE) || (VIM_LAYER_Y_OP == VIM_LAYER_FUNCTION) || \
    (VIM_LAYER_VISUAL == VIM_LAYER_VLINE) || (VIM_LAYER_VISUAL == VIM_LAYER_MOUSE) || \
    (VIM_LAYER_VISUAL == VIM_LAYER_FUNCTION) || (VIM_LAYER_VLINE == VIM_LAYER_MOUSE) || \
    (VIM_LAYER_VLINE == VIM_LAYER_FUNCTION) || (VIM_LAYER_MOUSE == VIM_LAYER_FUNCTION)
#    error "qmk-vim-alt: 层号存在重复（0-4 与 8-15 必须两两不同）"
#endif


/* =====================================================================
 * 鼠标指针移动与加速（README §4.2.1，2026-12-06 用户确认）
 * 短按只走一次（MOVE_DELTA）；按住超过 DELAY 后按 INTERVAL 重复，
 * 速度从 1 升到 MAX_SPEED（TIME_TO_MAX 后到顶）。
 * 显式定义，不依赖 QMK 版本默认。
 * ===================================================================== */
#define MOUSEKEY_DELAY           10
#define MOUSEKEY_INTERVAL        20
#define MOUSEKEY_MOVE_DELTA      2
#define MOUSEKEY_MAX_SPEED       10
#define MOUSEKEY_TIME_TO_MAX     30

#define MOUSEKEY_WHEEL_DELAY     10
#define MOUSEKEY_WHEEL_INTERVAL  80
#define MOUSEKEY_WHEEL_DELTA     1
#define MOUSEKEY_WHEEL_MAX_SPEED 8
#define MOUSEKEY_WHEEL_TIME_TO_MAX 40
