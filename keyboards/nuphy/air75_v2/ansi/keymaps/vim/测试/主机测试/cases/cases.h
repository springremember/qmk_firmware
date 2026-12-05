/*
 * 用例公共头：TEST 宏 + 常用准备宏
 *
 * 每个用例文件包含本头即可注册用例；用例 ID 与《测试规则-合并》中的规则 ID 对应
 * （H-* 主机层、S-* 静态层由 static_check.py 覆盖）。
 */
#pragma once

#include <stdlib.h>

#include "harness.h"

void h_register_case(const char *id, const char *name, void (*fn)(void));

/* 组合矩阵基线（cases_matrix.c）：create=1 写基线，否则比对并返回 NEW-FAIL 数 */
int h_matrix_run(const char *path, int create);

#define TEST(id_, name_, fn_)                                              \
    static void fn_(void);                                                 \
    static void __attribute__((constructor)) reg_##fn_(void) {             \
        h_register_case((id_), (name_), fn_);                              \
    }                                                                      \
    static void fn_(void)

/* 常用前置：开机（Mac 档 = Insert 模式，Vim 默认开启） */
#define SETUP_MAC()         \
    do {                    \
        h_boot(1);          \
        h_sync_cursor();    \
    } while (0)

#define SETUP_WIN()         \
    do {                    \
        h_boot(0);          \
        h_sync_cursor();    \
    } while (0)

/* 从 Insert 进入 Normal：Insert 宽限窗口外按一次 Esc（零帧切层） */
#define ENTER_NORMAL()               \
    do {                             \
        h_set_time(0);               \
        h_tap(POS_ESC);              \
        h_sync_cursor();             \
    } while (0)

/* 进入 Visual：Normal 按 v（先 Shift+→ 预选，再切层） */
#define ENTER_VISUAL()               \
    do {                             \
        ENTER_NORMAL();              \
        h_tap(POS_V);                \
        h_sync_cursor();             \
    } while (0)

/* 进入 Visual-Line：Normal 按 Shift+v */
#define ENTER_VLINE()                        \
    do {                                     \
        ENTER_NORMAL();                      \
        h_press(POS_LSFT);                   \
        h_tap(POS_V);                        \
        h_release(POS_LSFT);                 \
        h_sync_cursor();                     \
    } while (0)

/* 进入操作符层：Normal 按 d/c/y */
#define ENTER_OP(keypos_macro)       \
    do {                             \
        ENTER_NORMAL();              \
        h_tap(keypos_macro);         \
        h_sync_cursor();             \
    } while (0)

/* 进入鼠标：右 Alt + M */
#define ENTER_MOUSE()                \
    do {                             \
        h_press(POS_RALT);           \
        h_tap(POS_M);                \
        h_release(POS_RALT);         \
        h_sync_cursor();             \
    } while (0)

/* 右 Alt 开关 Vim */
#define VIM_TOGGLE()                 \
    do {                             \
        h_press(POS_RALT);           \
        h_tap(POS_V);                \
        h_release(POS_RALT);         \
        h_sync_cursor();             \
    } while (0)

/* 2026-12-05 裁决：Vim 状态灯只写左侧侧灯；记录存在时颜色必须匹配 */
#define EXPECT_SIDE(rr, gg, bb) do { int _sr, _sg, _sb; if (h_side_last(&_sr, &_sg, &_sb)) { H_CHECK(_sr == (rr) && _sg == (gg) && _sb == (bb)); } } while (0)
