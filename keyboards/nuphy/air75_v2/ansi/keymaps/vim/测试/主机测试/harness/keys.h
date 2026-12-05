/*
 * Air75 V2 ANSI 84 键 —— 物理矩阵位置表（主机测试夹具用）
 *
 * 数据来源：keyboard.json 的 layouts.LAYOUT_ansi_84（matrix 字段），
 * 由 承接报告 §附录 B 逐键核对。格式：`P_XXX` 是「行, 列」两个实参，
 * 只能用于函数调用（h_tap(P_A) 展开为 h_tap(3, 1)）。
 */
#pragma once

/* 功能行（第 0 行） */
#define P_ESC 0, 0
#define P_F1 0, 1
#define P_F2 0, 2
#define P_F3 0, 3
#define P_F4 0, 4
#define P_F5 0, 5
#define P_F6 0, 6
#define P_F7 0, 7
#define P_F8 0, 8
#define P_F9 0, 9
#define P_F10 0, 10
#define P_F11 0, 11
#define P_F12 0, 12
#define P_INS 0, 15
#define P_DEL 0, 14
#define P_PSCR 2, 14

/* 数字行（第 1 行） */
#define P_GRV 1, 0
#define P_1 1, 1
#define P_2 1, 2
#define P_3 1, 3
#define P_4 1, 4
#define P_5 1, 5
#define P_6 1, 6
#define P_7 1, 7
#define P_8 1, 8
#define P_9 1, 9
#define P_0 1, 10
#define P_MINS 1, 11
#define P_EQL 1, 12
#define P_BSPC 1, 13
#define P_HOME 1, 15
#define P_PGUP 1, 16

/* Q 行（第 2 行） */
#define P_TAB 2, 0
#define P_Q 2, 1
#define P_W 2, 2
#define P_E 2, 3
#define P_R 2, 4
#define P_T 2, 5
#define P_Y 2, 6
#define P_U 2, 7
#define P_I 2, 8
#define P_O 2, 9
#define P_P 2, 10
#define P_LBRC 2, 11
#define P_RBRC 2, 12
#define P_BSLS 2, 13
#define P_END 2, 15
#define P_PGDN 2, 16

/* A 行（第 3 行） */
#define P_CAPS 3, 0
#define P_A 3, 1
#define P_S 3, 2
#define P_D 3, 3
#define P_F 3, 4
#define P_G 3, 5
#define P_H 3, 6
#define P_J 3, 7
#define P_K 3, 8
#define P_L 3, 9
#define P_SCLN 3, 10
#define P_QUOT 3, 11
#define P_ENT 3, 13
#define P_RCTL 3, 14

/* Z 行（第 4 行） */
#define P_LSFT 4, 0
#define P_Z 4, 2
#define P_X 4, 3
#define P_C 4, 4
#define P_V 4, 5
#define P_B 4, 6
#define P_N 4, 7
#define P_M 4, 8
#define P_COMM 4, 9
#define P_DOT 4, 10
#define P_SLSH 4, 11
#define P_RSFT 4, 13
#define P_UP 4, 14

/* 底排（第 5 行） */
#define P_LCTL 5, 0
#define P_LALT_MAC 5, 1 /* Mac 档左 Alt；Win 档此位是 LGUI */
#define P_LGUI_MAC 5, 2 /* Mac 档左 Cmd；Win 档此位是 LALT */
#define P_SPC 5, 6
#define P_RALT 5, 9 /* 右 Alt 位（Mac 档 = 右 Cmd / KC_RGUI） */
#define P_FN 5, 10
#define P_LEFT 5, 13
#define P_DOWN 5, 14
#define P_RGHT 5, 15

/* 修饰键对应的物理位置（用于按住/松开修饰） */
#define POS_LSFT_ROW 4
#define POS_LSFT_COL 0
#define POS_RSFT_ROW 4
#define POS_RSFT_COL 13
#define POS_LCTL_ROW 5
#define POS_LCTL_COL 0
#define POS_RCTL_ROW 3
#define POS_RCTL_COL 14
#define POS_CAPS_ROW 3
#define POS_CAPS_COL 0
#define POS_RALT_ROW 5
#define POS_RALT_COL 9
