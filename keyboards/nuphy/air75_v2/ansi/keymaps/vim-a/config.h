/*
 * qmk-vim-alt / NuPhy Air75 V2 / A 版实现（vim-a）
 *
 * 本文件是 vim-a 的配置唯一来源：
 *   - 构建配置（VIA / 32 位层状态 / 16 层 / 动态键图 8 层）
 *   - 层号（README §5.8.8：层号必须在配置里定义，不在代码里写死）
 *   - 运行期常量上限（README §5.8.3 / §5.5）
 *
 * 注意：本文件由 QMK 的 QMK_KEYMAP_CONFIG_H 机制引入，包含在键盘级
 * config.h 之后，因此可以覆盖键盘级的 DYNAMIC_KEYMAP_LAYER_COUNT。
 * 原厂键盘 config.h（keyboards/nuphy/air75_v2/ansi/config.h）保持原样，不改。
 */

#pragma once

/* ------------------------------------------------------------------------- */
/* 构建配置（README §1.2.3）                                                  */
/* ------------------------------------------------------------------------- */

/* VIA 只管 0-7 层；键盘级原值为 12，这里覆盖为 8。
 * 8-15 层是静态 keymap，由 QMK 核心补丁 61df67af 提供回落（层 >= DKL 时
 * 读取静态 keymap），因此运行期也能取到。 */
#ifdef DYNAMIC_KEYMAP_LAYER_COUNT
#    undef DYNAMIC_KEYMAP_LAYER_COUNT
#endif
#define DYNAMIC_KEYMAP_LAYER_COUNT 8

/* 32 位层状态：16 层方案必须显式指定，否则 QMK 会按 DKL=8 自动选 8 位。 */
#define LAYER_STATE_32BIT

/* 层总数 16：不显式定义时 MAX_LAYER 会退化为 DYNAMIC_KEYMAP_LAYER_COUNT(8)，
 * 层 8-15 不可寻址（见承接报告 H27 / D-14）。 */
#ifdef MAX_LAYER
#    undef MAX_LAYER
#endif
#define MAX_LAYER 16

/* 本键盘矩阵几何（静态断言用，同时也作为层表解析的固定前提）。 */
#define VIM_MATRIX_ROWS 6
#define VIM_MATRIX_COLS 17

/* 灯带锚点（承接报告 §3.2：Esc=LED0 主锚点，Space=LED80 辅锚点）。 */
#define VIM_LED_PRIMARY 0
#define VIM_LED_SECONDARY 80

/* ------------------------------------------------------------------------- */
/* 层号（README §1.2.1 / §5.8.8，全部两两不同）                               */
/* ------------------------------------------------------------------------- */

#define VIM_LAYER_BASE 0      /* Mac BASE（拨档 Mac，原厂层） */
#define VIM_LAYER_FN 1        /* Mac 原厂 Fn（MO(1)） */
#define VIM_LAYER_WIN_BASE 2  /* Win BASE（拨档 Win，原厂层） */
#define VIM_LAYER_WIN_FN 3    /* Win 原厂 Fn（MO(3)） */
#define VIM_LAYER_SIDE 4      /* 侧灯层（Fn+M 进入，原厂层） */
#define VIM_LAYER_NORMAL 8    /* NORMAL */
#define VIM_LAYER_D_OP 9      /* d 操作符层 */
#define VIM_LAYER_C_OP 10     /* c 操作符层 */
#define VIM_LAYER_Y_OP 11     /* y 操作符层 */
#define VIM_LAYER_VISUAL 12   /* 字符选 */
#define VIM_LAYER_VLINE 13    /* 行选 */
#define VIM_LAYER_MOUSE 14    /* 鼠标模式 */
#define VIM_LAYER_FUNCTION 15 /* 右 Alt 功能层（按住叠加） */

/* 层号别名：便于按 README 的层职责阅读。 */
#define VIM_BASE_LAYER VIM_LAYER_BASE
#define VIM_FN_LAYER VIM_LAYER_FN
#define VIM_WIN_BASE_LAYER VIM_LAYER_WIN_BASE
#define VIM_WIN_FN_LAYER VIM_LAYER_WIN_FN
#define VIM_SIDE_LAYER VIM_LAYER_SIDE
#define VIM_NORMAL_LAYER VIM_LAYER_NORMAL
#define VIM_DOP_LAYER VIM_LAYER_D_OP
#define VIM_COP_LAYER VIM_LAYER_C_OP
#define VIM_YOP_LAYER VIM_LAYER_Y_OP
#define VIM_VISUAL_LAYER VIM_LAYER_VISUAL
#define VIM_VLINE_LAYER VIM_LAYER_VLINE
#define VIM_MOUSE_LAYER VIM_LAYER_MOUSE
#define VIM_FUNCTION_LAYER VIM_LAYER_FUNCTION

/* ------------------------------------------------------------------------- */
/* 运行期常量（README §5.5 / §5.8.3）                                          */
/* ------------------------------------------------------------------------- */

#define VIM_GRACE_MS 3000        /* Normal 空闲 Esc 回 Insert 的 3 秒宽限期 */
#define VIM_ESC_SHORT_MS 200     /* 宽限窗口内短按 Esc 的上限（< 200ms） */
#define VIM_ACTION_CAP 250       /* 单条命令最多发 250 个按键动作 */
#define VIM_RECORD_CAP 64        /* 计数插入录制容量（字符键个数） */
#define VIM_SELECTION_CAP 100    /* 可视选区跨度上限 */
#define VIM_STACK_CAP 32         /* 消费栈主配对表深度 */
#define VIM_FN_STACK_CAP 8       /* Fn 转发栈深度 */
#define VIM_REPROCESS_CAP 4      /* 重识别转发栈深度 */
#define VIM_REPASS_CAP 2         /* 透传重解析最多层数 */

/* 禁止打开 STRICT_LAYER_RELEASE：松开必须用按下时缓存的层解析（README §1.2.4）。 */
#ifdef STRICT_LAYER_RELEASE
#    error "qmk-vim-alt: 不允许开启 STRICT_LAYER_RELEASE（README 1.2.4）"
#endif
