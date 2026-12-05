/* Air75 V2 Vim 键图（B 版）——层号与 Vim 专用键码
 *
 * 规格 §5.8.8：层号必须在配置里定义，代码/文档不得写死数字；
 * 所有实际使用的层号必须两两不同（编译期断言见 vim_glue.c）。
 *
 * 键码预算：原厂已占 QK_KB_0..QK_KB_23（24 个），本实现只使用
 * QK_USER_0..QK_USER_31（32 个），不触碰原厂码段（承接报告 D-11 / S-9-01）。
 */
#pragma once

/* ===== 键盘层号（原厂 0-4 + VIA 5-7 + Vim 8-15） ===== */
#define VIM_LAYER_MAC_BASE 0 /* 原厂 Mac BASE（拨档 Mac） */
#define VIM_LAYER_MAC_FN 1   /* 原厂 Mac Fn（MO(1)） */
#define VIM_LAYER_WIN_BASE 2 /* 原厂 Win BASE（拨档 Win） */
#define VIM_LAYER_WIN_FN 3   /* 原厂 Win Fn（MO(3)） */
#define VIM_LAYER_SIDE 4     /* 原厂侧灯层（MO(4)） */

#define VIM_LAYER_NORMAL 8  /* NORMAL：Vim 单键命令 */
#define VIM_LAYER_D_OP 9    /* D_OP：d 操作符目标 */
#define VIM_LAYER_C_OP 10   /* C_OP：c 操作符目标 */
#define VIM_LAYER_Y_OP 11   /* Y_OP：y 操作符目标 */
#define VIM_LAYER_VISUAL 12 /* VISUAL：字符选 */
#define VIM_LAYER_VLINE 13  /* VLINE：行选 */
#define VIM_LAYER_MOUSE 14  /* MOUSE：鼠标模式 */
#define VIM_LAYER_FUNCTION 15 /* FUNCTION：右 Alt 按住功能层 */

#define VIM_LAYER_COUNT 16 /* keymap 必须恰好有这么层 */

/* 无层哨兵：只用于「当前不在任何 Vim 模式层」判断，不参与层号比较 */
#define VIM_NO_LAYER 0xFF

/* ===== Vim 专用键码（只占 QK_USER_0..31） ===== */
enum vim_keycodes {
    VIM_ESC = QK_USER_0, /* Esc 判定（8/9/10/11/12/13） */
    VIM_FN,              /* Vim 模式层 Fn 位（VIM_FN 临时切原厂 Fn） */
    VIM_PASS,            /* 操作符层非目标格：透传标记码 */
    VIM_TOGGLE,          /* 右 Alt+V：Vim 开关 */
    VIM_MOUSE_ENTER,     /* 右 Alt+M：进入鼠标模式 */

    VIM_COUNT, /* 数字 1-9：记 count（物理列决定具体数字） */
    VIM_0,     /* 0：Normal=Home×2；Visual=Shift+Home；Operator=行首目标 */

    /* Normal / Visual / VLINE 共用命令码（模式决定语义） */
    VIM_W,
    VIM_E,
    VIM_B,
    VIM_G,
    VIM_I,
    VIM_A,
    VIM_O,
    VIM_P,
    VIM_U,
    VIM_S,
    VIM_D,
    VIM_X,
    VIM_C,
    VIM_Y,
    VIM_V,

    /* Visual / Visual-Line 专用（必须与物理方向键区分） */
    VIM_H,
    VIM_J,
    VIM_K,
    VIM_L,

    VIM_DOLLAR, /* $：物理 4 位 + Shift（行尾 / 操作符目标） */
    VIM_CARET,  /* ^：物理 6 位 + Shift（行首首个非空白近似） */

    /* 符号命令 */
    VIM_COMM, /* ,：Shift→<<；无 Shift 吞 */
    VIM_DOT,  /* .：Shift→>>；无 Shift 吞 */
    VIM_SLSH, /* /：发 Ctrl+F（宿主查找） */
    VIM_SPACE /* Space：Normal=右移 */
};

/* ===== 状态机 / 发键常量（规格 §5.5 / §5.8.3 / §2.1.2） ===== */
#define VIM_COUNT_MAX 9         /* 单数字计数上限 */
#define VIM_ACTION_MAX 250      /* 单条命令最多按键动作（GAP-12 防御性上限） */
#define VIM_SELECTION_MAX 100   /* 可视/行选跨度上限 */
#define VIM_INSERT_REC_MAX 64   /* 计数插入录制容量 */
#define VIM_CONSUME_MAX 32      /* 主配对表固定 32 项 */
#define VIM_FN_STACK_MAX 8      /* Fn 转发栈深度 */
#define VIM_REPARSE_STACK_MAX 4 /* 重识别转发栈深度 */
#define VIM_REPARSE_MAX_DEPTH 2 /* 透传重解析最多 2 层 */
#define VIM_GRACE_MS 3000       /* Normal 空闲 Esc 回 Insert 的 3 秒宽限 */
#define VIM_ESC_TAP_MS 200      /* 宽限窗内短按 Esc 的时长阈值 */

/* ===== glue 对外接口（keymap.c 的 user 钩子调用） ===== */
void vim_indicators(void);
void vim_init(void);
