/*
 * B 版测试代码 —— 物理键位常量（矩阵行列，来源：承接报告 附录 B / keyboard.json）
 * 用法：hk_tap(K_H)、hk_press(K_RALT) 等；keypos_t 复合字面量可直接作实参。
 */
#pragma once
#include "qmk_stub.h"

#define KP(r, c) ((keypos_t){(r), (c)})

/* 功能行 */
#define K_ESC KP(0, 0)
#define K_F1 KP(0, 1)
#define K_F2 KP(0, 2)
#define K_F3 KP(0, 3)
#define K_F4 KP(0, 4)
#define K_F5 KP(0, 5)
#define K_F6 KP(0, 6)
#define K_F7 KP(0, 7)
#define K_F8 KP(0, 8)
#define K_F9 KP(0, 9)
#define K_F10 KP(0, 10)
#define K_F11 KP(0, 11)
#define K_F12 KP(0, 12)
#define K_PRT KP(2, 14)
#define K_INS KP(0, 15)
#define K_DEL KP(0, 14)

/* 数字行 */
#define K_GRV KP(1, 0)
#define K_1 KP(1, 1)
#define K_2 KP(1, 2)
#define K_3 KP(1, 3)
#define K_4 KP(1, 4)
#define K_5 KP(1, 5)
#define K_6 KP(1, 6)
#define K_7 KP(1, 7)
#define K_8 KP(1, 8)
#define K_9 KP(1, 9)
#define K_0 KP(1, 10)
#define K_MINS KP(1, 11)
#define K_EQL KP(1, 12)
#define K_BSPC KP(1, 13)
#define K_PGUP KP(1, 16)

/* Q 行 */
#define K_TAB KP(2, 0)
#define K_Q KP(2, 1)
#define K_W KP(2, 2)
#define K_E KP(2, 3)
#define K_R KP(2, 4)
#define K_T KP(2, 5)
#define K_Y KP(2, 6)
#define K_U KP(2, 7)
#define K_I KP(2, 8)
#define K_O KP(2, 9)
#define K_P KP(2, 10)
#define K_LBRC KP(2, 11)
#define K_RBRC KP(2, 12)
#define K_BSLS KP(2, 13)
#define K_PGDN KP(2, 16)

/* A 行 */
#define K_CAPS KP(3, 0)
#define K_A KP(3, 1)
#define K_S KP(3, 2)
#define K_D KP(3, 3)
#define K_F KP(3, 4)
#define K_G KP(3, 5)
#define K_H KP(3, 6)
#define K_J KP(3, 7)
#define K_K KP(3, 8)
#define K_L KP(3, 9)
#define K_SCLN KP(3, 10)
#define K_QUOT KP(3, 11)
#define K_ENT KP(3, 13)
#define K_HOME KP(1, 15)

/* Z 行 */
#define K_LSFT KP(4, 0)
#define K_Z KP(4, 2)
#define K_X KP(4, 3)
#define K_C KP(4, 4)
#define K_V KP(4, 5)
#define K_B KP(4, 6)
#define K_N KP(4, 7)
#define K_M KP(4, 8)
#define K_COMM KP(4, 9)
#define K_DOT KP(4, 10)
#define K_SLSH KP(4, 11)
#define K_RSFT KP(4, 13)
#define K_UP KP(4, 14)
#define K_END KP(2, 15)

/* 底排 */
#define K_LCTL KP(5, 0)
#define K_LALT KP(5, 1)
#define K_LGUI KP(5, 2)
#define K_SPC KP(5, 6)
#define K_RALT KP(5, 9) /* 逻辑 Alt 位：Win=RALT / Mac=RGUI，被拦截为 FUNCTION 入口 */
#define K_FN KP(5, 10)
#define K_RCTL KP(3, 14)
#define K_LEFT KP(5, 13)
#define K_DOWN KP(5, 14)
#define K_RGHT KP(5, 15)
