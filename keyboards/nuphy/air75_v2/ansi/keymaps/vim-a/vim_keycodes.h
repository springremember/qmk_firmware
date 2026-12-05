/*
 * qmk-vim-alt / NuPhy Air75 V2 / A 版实现（vim-a）
 *
 * Vim 专用键码定义（README §5.8.8 / 承接报告 H45 / D-11）。
 *
 * 约束：
 *   - 原厂 24 个自定义码 QK_KB_0 .. QK_KB_23 必须放行，不能被占用；
 *   - Vim 专用码只用 QK_USER_0 .. QK_USER_31（共 32 个，恰好用满）。
 *
 * 设计说明（为什么只有 32 个码却覆盖全部命令）：
 *   键码只承担「这一类键归 Vim 管」的标记；真正的命令由 glue 按
 *   「当前层 + 物理位置 (row,col) + 物理修饰」解析。因此同一族语义复用
 *   同一个码，并用宏别名让 keymap 表保持可读（例如 VIM_OP_W 与 VIM_W
 *   是同一个键码，进入操作符层后按层号区分语义）。
 *   Esc / Fn / 操作符透传标记 / Vim 开关 / 鼠标入口必须有独立码：
 *   它们分别承担「原生 Esc 与 Vim Esc 的区分」「Fn 临时层」「非目标重识别」
 *   「层 15 专用」「鼠标入口」的角色。
 */

#pragma once

#include "quantum.h"

/* 32 个 Vim 专用码：QK_USER_0 .. QK_USER_31（0x7E40 .. 0x7E5F）。 */
enum vim_keycodes {
    VIM_ESC = QK_USER_0, /* Esc（模式层专用；BASE 层仍写原生 KC_ESC） */
    VIM_FN,              /* 模式层的 Fn 位：临时切原厂 Fn 层 */
    VIM_COUNT,           /* 数字计数（1-9 共用一个码，数值由物理列决定） */
    VIM_0,               /* Normal 的 0：行首（Home×2） */
    VIM_MINS,            /* Normal 的 -：上一行行首（↑,Home） */
    VIM_EQL,             /* Normal 的 =：Shift 时下一行行首（↓,Home） */
    VIM_BKSP,            /* Normal 的 Backspace：左移 */
    VIM_W,               /* w / 操作符 w 目标 / Visual w */
    VIM_E,               /* e */
    VIM_B,               /* b */
    VIM_I,               /* i 插入入口 */
    VIM_A,               /* a 插入入口 */
    VIM_O,               /* o 插入入口 */
    VIM_P,               /* p 粘贴 */
    VIM_U,               /* u 撤销 */
    VIM_S,               /* s 改字符 */
    VIM_X,               /* x 删字符 */
    VIM_D,               /* d 操作符入口 / dd 自叠 / Visual d */
    VIM_C,               /* c 操作符入口 / cc 自叠 / Visual c */
    VIM_Y,               /* y 操作符入口 / yy 自叠 / Visual y */
    VIM_G,               /* g 前缀 / G / gg */
    VIM_COMM,            /* , 缩进（Shift 时 <<） */
    VIM_DOT,             /* . 缩进（Shift 时 >>） */
    VIM_SLSH,            /* / 宿主查找（Ctrl+F） */
    VIM_SPACE,           /* Normal 的 Space：右移 */
    VIM_H,               /* Visual / VLINE 的 h */
    VIM_J,               /* Visual / VLINE 的 j */
    VIM_K,               /* Visual / VLINE 的 k */
    VIM_L,               /* Visual / VLINE 的 l */
    VIM_OP_PASS,         /* 操作符层非目标格的透传标记码 / VLINE 无操作码 */
    VIM_TOGGLE,          /* 层 15 的 V：开关 Vim */
    VIM_MOUSE_ENTER,     /* 层 15 的 M：进入鼠标模式 */
};

/* ------------------------------------------------------------------------- */
/* keymap 可读性别名                                                          */
/* ------------------------------------------------------------------------- */
/* 注：别名与目标码数值相同，仅用于让 keymap 表按 README / 测试规则的语义书写。 */

/* 计数：1-9 共用一个码，数值 = 物理列号（(1,1)..(1,9)）。 */
#define VIM_COUNT_1 VIM_COUNT
#define VIM_COUNT_2 VIM_COUNT
#define VIM_COUNT_3 VIM_COUNT
#define VIM_COUNT_4 VIM_COUNT
#define VIM_COUNT_5 VIM_COUNT
#define VIM_COUNT_6 VIM_COUNT
#define VIM_COUNT_7 VIM_COUNT
#define VIM_COUNT_8 VIM_COUNT
#define VIM_COUNT_9 VIM_COUNT

/* Normal 的 v：进入字符选（无独立码，按层与物理位置区分）。 */
#define VIM_V KC_V
/* Visual / VLINE 的 $ 与 ^：物理位置分别是 4 位与 6 位，Shift 时生效。 */
#define VIM_DOLLAR KC_4
#define VIM_CARET KC_6

/* 操作符层：自叠与 11 种目标。 */
#define VIM_DD VIM_D
#define VIM_CC VIM_C
#define VIM_YY VIM_Y
#define VIM_OP_W VIM_W
#define VIM_OP_B VIM_B
#define VIM_OP_E VIM_E
#define VIM_OP_J VIM_J
#define VIM_OP_K VIM_K
#define VIM_OP_L VIM_L
#define VIM_OP_0 VIM_0
#define VIM_OP_4 KC_4
#define VIM_OP_G VIM_G

/* Visual / VLINE 动作。 */
#define VIM_VIS_D VIM_D
#define VIM_VIS_X VIM_X
#define VIM_VIS_Y VIM_Y
#define VIM_VIS_C VIM_C
#define VIM_VIS_S VIM_S
#define VIM_VIS_P VIM_P
#define VIM_VIS_V VIM_V

/* VLINE 的移动与无操作格。 */
#define VIM_VLINE_W VIM_W
#define VIM_VLINE_E VIM_E
#define VIM_VLINE_B VIM_B
#define VIM_VLINE_J VIM_J
#define VIM_VLINE_K VIM_K
#define VIM_VLINE_NOOP VIM_OP_PASS
