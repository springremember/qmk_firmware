/*
qmk-vim-alt / NuPhy Air75 V2 —— Vim 引擎公共接口

实现分文件：
  vim_core.c   状态机（模式/计数/g 前缀/Esc 判定/操作符/可视/插入/粘贴）
  vim_emit.c   修饰影子 / 同 scan 补判 / 发键原语 / 消费栈
  vim_mouse.c  鼠标模式
  vim_lights.c RGB 状态灯（Esc LED0 + Space LED80）

键码预算：Vim 专用码只用 QK_USER_0..31（规格 §任务约束）；
层 8-13 的普通键写字面键码，由 glue 按「当前层 + 键码 + 物理位置 + 修饰影子」解析，
这样 Ctrl/Alt/GUI 组合可以按 BASE 值透传（规格 §2.2.3/§2.2.4）。
*/
#pragma once

#include "quantum.h"
#include "action_layer.h"
#include "keymap_introspection.h"
#include "mousekey.h"
#include "matrix.h"

/* ---------------- Vim 专用键码（QK_USER_0..31） ---------------- */
enum vim_keycodes {
    VIM_ESC = QK_USER_0, /* 层 8-13 的 Esc 位（模式层统一判定） */
    VIM_FN,              /* 模式层 Fn 位：临时切原厂 Fn */
    VIM_TOGGLE,          /* 右 Alt + V：开关 Vim */
    VIM_MOUSE_ENTER,     /* 右 Alt + M：进入鼠标模式 */
    VIM_PASS,            /* 操作符层透传标记码：重识别回原模式 */
    VIM_SAFE_RANGE
};

/* ---------------- 实现上限（规格 §5.5 / §5.8.3） ---------------- */
#define VIM_CONSUME_STACK_SIZE 32  /* 主配对表 */
#define VIM_FN_STACK_SIZE 8        /* Fn 转发栈 */
#define VIM_REPARSE_STACK_SIZE 4   /* 重识别转发深度 */
#define VIM_REPARSE_MAX_DEPTH 2    /* 透传重解析最多 2 层 */
#define VIM_MAX_REPEAT 9           /* 单数字计数上限 */
#define VIM_MAX_ACTIONS 250        /* 单条命令按键动作上限 */
#define VIM_RECORD_MAX 64          /* 计数插入录制容量 */
#define VIM_VISUAL_SPAN_MAX 100    /* 可视选区跨度上限 */

/* ---------------- 消费栈释放动作 ---------------- */
enum vim_release_kind {
    VIM_REL_NONE = 0,  /* 只吞，无释放动作 */
    VIM_REL_ESC,       /* Esc：release 时按 2.1.2 判定 */
    VIM_REL_FN,        /* Fn 临时切换：release 时退出原厂 Fn */
    VIM_REL_MOUSE_DIR, /* 鼠标方向：release 时松开 MS_* 码 */
    VIM_REL_PASSTHRU,  /* 重识别透传：release 时松开记录键码 */
    VIM_REL_KB16       /* 16 位原厂码：release 时用同一码回调 process_record_kb */
};

/* ---------------- 灯光状态（规格 §2.1.5） ---------------- */
enum vim_light_state {
    VIM_LIGHT_OFF = 0,    /* Vim 已关闭：红 */
    VIM_LIGHT_INSERT,     /* 绿 */
    VIM_LIGHT_GRACE,      /* 橙（仅 Normal 空闲 Esc 回 Insert 的 3s 窗） */
    VIM_LIGHT_NORMAL,     /* 蓝 */
    VIM_LIGHT_NORMAL_COUNT, /* 黄（Normal 已按数字） */
    VIM_LIGHT_VISUAL,     /* 紫 */
    VIM_LIGHT_VLINE,      /* 洋红 */
    VIM_LIGHT_MOUSE       /* 青 */
};

/* ---------------- 层工具（vim_core.c） ---------------- */
uint8_t  vim_base_layer(void);   /* 按 default_layer 动态取 BASE（0 或 2） */
uint8_t  vim_fn_layer(void);     /* 按 default_layer 动态取原厂 Fn（1 或 3） */
uint16_t vim_key_at(uint8_t layer, uint8_t row, uint8_t col);
uint8_t  vim_current_layer(void); /* layer_state | default_layer_state 最高位 */
bool     vim_layer_is_mode(uint8_t layer); /* 8-13 */

bool vim_process_record(uint16_t keycode, keyrecord_t *record);
void vim_init(void);
void vim_matrix_task(void); /* matrix_scan_user：链路/睡眠后的状态复位 */
layer_state_t vim_layer_state_set(layer_state_t state); /* layer_state_set_user */

uint8_t vim_light_state(void);
bool vim_is_enabled(void);

/* ---------------- 灯光渲染（vim_lights.c） ---------------- */
bool vim_lights_render(void);
void vim_lights_render_led(uint8_t idx);
void vim_lights_render_side(void); /* keymap.c 的 rgb_matrix_indicators_user 转调 */

/* ---------------- 修饰影子 / 同 scan（vim_emit.c） ---------------- */
void    vim_shadow_update(uint16_t keycode, bool pressed);
void    vim_shadow_pos_update(uint8_t row, uint8_t col, uint16_t keycode, bool pressed);
void    vim_sync_native_mods(void); /* 原生放行前把真实修饰同步为有效修饰（D-2） */
void    vim_shadow_caps(bool pressed);
void    vim_shadow_reset(void);
uint8_t vim_shadow_mods(void);
uint8_t vim_mods_effective(void); /* 影子 | raw matrix 补判 */
bool    vim_shift_effective(void);
bool    vim_ctrl_effective(void);
bool    vim_alt_effective(void);
bool    vim_gui_effective(void);
bool    vim_shift_physical(void); /* 影子单独判定（顺序路径） */
uint8_t vim_mods_arrow(void);     /* 归一化方向键要保留的修饰（Ctrl/Alt/GUI） */

/* ---------------- 发键原语（vim_emit.c） ---------------- */
void vim_emit_key(uint16_t kc);                 /* 清全部物理修饰 → 单键 */
void vim_emit_chord(uint8_t mods, uint16_t kc); /* 单报告和弦（清全部物理修饰） */
void vim_emit_arrow(uint16_t kc, uint8_t n);    /* 方向键：保留 Ctrl/Alt/GUI、清 Shift */
void vim_emit_n(uint16_t kc, uint8_t n);
void vim_emit_seq(const uint16_t *seq, uint8_t len);

/* 单条命令动作预算（250）：命令开始时 reset，发送每个按键动作时递增 */
void     vim_action_reset(void);
bool     vim_action_left(void);
uint16_t vim_action_used(void);

/* ---------------- 消费栈（vim_emit.c） ---------------- */
void vim_consume_push(uint8_t row, uint8_t col, uint8_t kind, uint16_t data, uint8_t layer);
bool vim_consume_take(uint8_t row, uint8_t col, uint8_t *kind, uint16_t *data, uint8_t *layer);
void vim_consume_clear(void);
bool vim_consume_dirty(void); /* 有残留消费栈/影子（睡眠复位判据） */

/* ---------------- 鼠标（vim_mouse.c） ---------------- */
bool vim_mouse_process(uint16_t keycode, keyrecord_t *record);
void vim_mouse_enter(void);
void vim_mouse_exit(uint8_t row, uint8_t col, bool reparse, keyrecord_t *record);
void vim_mouse_scroll(uint16_t kc, uint8_t n);
void vim_mouse_release_all(void);
void vim_mouse_dir_released(uint16_t ms); /* 物理方向键 release：清对应按住位 */

/* ---------------- 供 vim_core 与 vim_mouse 共用 ---------------- */
void vim_reparse(uint8_t layer, uint8_t row, uint8_t col, keyrecord_t *record);

/* core 暴露给 mouse：进入前模式层、丢弃未完成命令、可视选区模型存取 */
uint8_t vim_mode_layer_for_mouse(void);
void    vim_discard_pending(void);
void    vim_resume_insert_session(void); /* 鼠标退回 BASE 时重开插入会话 */
void    vim_visual_get(uint8_t *span, bool *right, bool *linear, uint8_t *vdir, uint8_t *host_w, int16_t *vline_off);
void    vim_visual_set(uint8_t span, bool right, bool linear, uint8_t vdir, uint8_t host_w, int16_t vline_off);
