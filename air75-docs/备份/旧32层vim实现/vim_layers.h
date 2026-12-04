#pragma once
/* 层号集中定义（唯一权威；keymap.c 的层表下标、g_vim_cfg、MO/TO 全部引用这里）。
 *
 * 阶段 1：只做宏化，值保持与重排前一致（bin 逐字节不变）。
 * 阶段 2：侧灯 4→15、FN Mac 1→13、FN Win 3→14（暂定号，避开当时仍占
 *          16-31 的 vim 层）。
 * 阶段 3（当前，最终编号）：vim 层整体搬到 4-19，腾出的 29/30/31 交给
 *          原厂侧灯层与 Fn 层，三类层一次性原子落位。32 层全表：
 *
 *            0   BASE (Mac)         1   空
 *            2   BASE (Win)         3   空
 *            4-19  vim（16 层）     20-28  空/预留
 *            29  原厂侧灯层 (Fn+M)  30  FN (Mac)   31  FN (Win)
 *
 * 层序：Fn(30/31) > 侧灯(29) > vim(4-19) > BASE(0/2)。Fn 是真正的最高层，
 * Fn 输出不再依赖 fn_reparse_process() 的物理位置重解析；侧灯层仍需该函数
 * 的 side 分支先读（它压在 vim 之上、Fn 之下）。
 *
 * 注意：修改任何数字后，keymap.c 的层表块会随宏自动落到新下标；
 * 但 g_vim_cfg 的字段值和 fn_reparse_process() 里 31 的注释要一起复核。 */

/* 原厂层 */
#define L_MAC_BASE   0
#define L_WIN_BASE   2
#define L_MAC_FN     30
#define L_WIN_FN     31
#define L_SIDE_LIGHT 29

/* vim 层（4-19，连续 16 层） */
#define L_NORMAL      4
#define L_NORMAL_SL   5
#define L_NORMAL_SR   6
#define L_NORMAL_CTRL 7
#define L_G_NORMAL    8
#define L_D_OP        9
#define L_C_OP        10
#define L_Y_OP        11
#define L_INDENT      12
#define L_VISUAL      13
#define L_VISUAL_SL   14
#define L_G_VISUAL    15
#define L_VLINE       16
#define L_VLINE_SL    17
#define L_G_VLINE     18
#define L_MOUSE       19
