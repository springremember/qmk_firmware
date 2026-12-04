// Copyright 2026 qmk-vim-fn
// SPDX-License-Identifier: GPL-2.0-or-later
//
// vim_keymap_common.h — shared keymap layer for the qmk-vim-fn engine.
//
// Design authority: qmk-vim-fn/README.md (32-layer layout) and the Air75 V2
// 承接报告 appendix A.  The layer numbers are configuration, never hard-coded
// in the engine; every keyboard supplies them through vim_cfg_t.

#pragma once

#include <stdint.h>
#include <stdbool.h>

#include QMK_KEYBOARD_H
#include "qmk-vim-fn/engine/include/kv.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------------- */
/* VIM_* layer keycodes                                                        */
/* ------------------------------------------------------------------------- */
/* The mode layers contain these codes instead of host keycodes.  They live in
 * the 0x7F00..0x7F7F range, which the NuPhy Air75 V2 firmware does not use
 * (QK_KB occupies 0x7E00.., QK_USER starts at 0x7E40).  Keeping them away from
 * QK_KB matters: QK_KB_0 is RF_DFU on this keyboard. */
enum {
    VIM_ESC = 0x7F00,
    VIM_MOUSE,
    VIM_TOGGLE,
    VIM_PASSTHRU,

    VIM_1, VIM_2, VIM_3, VIM_4, VIM_5, VIM_6, VIM_7, VIM_8, VIM_9, VIM_0,

    VIM_I, VIM_A, VIM_O, VIM_P, VIM_U, VIM_S,
    VIM_W, VIM_B, VIM_E, VIM_X,
    VIM_D, VIM_C, VIM_Y, VIM_V, VIM_VLINE,

    VIM_D_UPPER, VIM_C_UPPER, VIM_Y_UPPER, VIM_S_UPPER, VIM_W_UPPER,
    VIM_B_UPPER, VIM_E_UPPER, VIM_J_UPPER, VIM_G_UPPER, VIM_P_UPPER,
    VIM_I_UPPER, VIM_A_UPPER, VIM_O_UPPER, VIM_X_UPPER,

    VIM_DOLLAR, VIM_CARET, VIM_DOWN_HOME,
    VIM_GG, VIM_VIS_GG, VIM_VLINE_GG,
    VIM_INDENT_GT, VIM_INDENT_LT,

    VIM_OP_DD, VIM_OP_DW, VIM_OP_DB, VIM_OP_DE, VIM_OP_DJ, VIM_OP_DK,
    VIM_OP_DL, VIM_OP_D0, VIM_OP_DDOL, VIM_OP_DG_OR_GG,
    VIM_OP_CC, VIM_OP_CW, VIM_OP_CB, VIM_OP_CE, VIM_OP_CJ, VIM_OP_CK,
    VIM_OP_CL, VIM_OP_C0, VIM_OP_CDOL, VIM_OP_CG_OR_GG,
    VIM_OP_YY, VIM_OP_YW, VIM_OP_YB, VIM_OP_YE, VIM_OP_YJ, VIM_OP_YK,
    VIM_OP_YL, VIM_OP_Y0, VIM_OP_YDOL, VIM_OP_YG_OR_GG,
    VIM_OP_GT, VIM_OP_LT,
    VIM_OP_IND_W, VIM_OP_IND_B, VIM_OP_IND_E, VIM_OP_IND_J, VIM_OP_IND_K,

    VIM_VIS_H, VIM_VIS_J, VIM_VIS_K, VIM_VIS_L,
    VIM_VIS_W, VIM_VIS_B, VIM_VIS_E,
    VIM_VIS_0, VIM_VIS_CARET, VIM_VIS_DOL,
    VIM_VIS_D, VIM_VIS_X, VIM_VIS_Y, VIM_VIS_C, VIM_VIS_S, VIM_VIS_P,
    VIM_VIS_G,

    VIM_CTRL_F, VIM_CTRL_B,

    /* Internal synthetic codes; never parsed as commands by the engine, but
     * they MUST fall inside IS_VIM_KEYCODE so NORMAL `-` / `/` reach
     * custom_process() instead of falling into QMK's ACTION_NO (review V30:
     * 0x7F80/0x7F81 used to sit outside VIM_LAST). */
    VIMK_UP_HOME, VIMK_FIND,
    /* 8 层方案：FUNCTION(15) 的 M 位；glue 接线在后续阶段 */
    VIM_MOUSE_ENTER,
    /* 8 层方案阶段 5：g 前缀单键（不占层）。NORMAL/VISUAL/VLINE 共用
     * 同一个码，引擎按当前模式进入 ST_GP / s_visual_gp。 */
    VIM_G,
    /* 8 层方案阶段 7：模式层（8/12/13/14）的 Fn 位。按下临时
     * layer_move(BASE) + layer_on(原厂 Fn 1/3)，松开回 saved_mode_layer。 */
    VIM_FN,

    VIM_LAST
};

#define VIM_ZERO VIM_0

#define IS_VIM_KEYCODE(kc) ((kc) >= VIM_ESC && (kc) < VIM_LAST)

/* ------------------------------------------------------------------------- */
/* Keyboard configuration                                                      */
/* ------------------------------------------------------------------------- */
typedef void (*vim_shortcut_fn)(void);

typedef struct {
    uint16_t        base;      /* base QMK keycode; 0 terminates the table */
    uint8_t         mods_req;  /* modifier bits that must be held */
    uint8_t         mods_mask; /* modifier bits compared against mods_req */
    vim_shortcut_fn action;
} vim_shortcut_t;

/* Per-keyboard configuration for the shared layer.  Air75 V2 uses all layer
 * fields below; shift_layer/ctrl_layer are compatibility aliases used by
 * older host tests and older keyboards. */
typedef struct {
    uint8_t  base_layer;
    uint8_t  fn_layer;
    /* Win-mode default layers (Air75 V2: 2/3).  0xFF = no separate Win
     * layers; the shared layer then falls back to base_layer/fn_layer.
     * Kept right after base_layer/fn_layer so the four default layers are
     * adjacent in the config. */
    uint8_t  win_base_layer;
    uint8_t  win_fn_layer;
    /* Layer that Fn itself can open and that must outrank Fn during physical
     * redispatch (Air75 V2: Fn+M -> MO(4), the factory side-light layer).
     * 0 = the keyboard has no such layer. */
    uint8_t  side_light_layer;

    uint8_t  normal_layer;
    uint8_t  normal_shift_l_layer;
    uint8_t  normal_shift_r_layer;
    uint8_t  normal_ctrl_layer;
    uint8_t  delete_op_layer;
    uint8_t  change_op_layer;
    uint8_t  yank_op_layer;
    uint8_t  indent_layer;

    uint8_t  visual_layer;
    uint8_t  visual_shift_layer;
    uint8_t  visual_line_layer;
    uint8_t  visual_line_shift_layer;

    uint8_t  mouse_layer;

    /* FUNCTION 层（右 Alt 全局拦截的独占层；0 = 该键盘没有此层）。
     * Air75 V2 = 15：必须是最高层号，压住 MOUSE 与所有模式层。 */
    uint8_t  function_layer;

    /* Compatibility aliases (keep in sync). */
    uint8_t  shift_layer;
    uint8_t  ctrl_layer;

    /* Mouse entry (bottom Alt / right Cmd position). */
    uint16_t trigger_kc;
    uint16_t mod_win;
    uint16_t mod_mac;
    bool   (*is_mac)(void);
    bool   (*link_ok)(void);
    uint16_t hold_ms;

    /* Shift+Esc combo (Insert only). */
    bool     shift_esc_enable;

    /* RGB indicator. */
    uint16_t led_index;
    uint32_t insert_flash_color;

    /* Optional keyboard hooks (may be NULL). */
    bool (*hook_pre)(uint16_t keycode, keyrecord_t *record);
    bool (*hook_post_myfn)(uint16_t keycode, keyrecord_t *record);
    bool (*myfn_declared)(uint16_t keycode);
    bool (*myfn)(uint16_t keycode, bool pressed);
    void (*vim_set_enabled)(bool enabled);

    const vim_shortcut_t *shortcuts;
} vim_cfg_t;

/* Main pipeline (QMK polarity: true = keep processing the key). */
bool vim_pipeline_process(uint16_t keycode, keyrecord_t *record, const vim_cfg_t *cfg);

/* Lifecycle. */
void vim_keymap_common_init(void);
void vim_keymap_common_task(uint32_t now_ms);

/* Helpers shared with keyboard keymaps. */
void send_plain_tap(uint16_t keycode);
/* Keyboard-supplied factory-key override (U-24; weak no-op in the shared
 * layer).  Return true when the key was consumed. */
bool vim_factory_mac_key(uint16_t keycode, keyrecord_t *record);
bool vim_is_layer_key(uint16_t keycode);
bool vim_is_direct_mapped(uint16_t keycode);

/* RGB state colour (8 colours, see README §1.3). */
void vim_rgb_state_color(bool enabled, kv_mode_t m, bool pending, bool mouse,
                         uint8_t *r, uint8_t *g, uint8_t *b);
/* V6/LED-05: true only for a bare Normal count (yellow); the operator /
 * prefix / indent / g transient layers stay blue even though kv_pending() is
 * true there.  Keymaps should pass this instead of kv_pending(). */
bool vim_rgb_pending(void);
bool vim_insert_flash(void);
bool vim_insert_flash_color(uint8_t *r, uint8_t *g, uint8_t *b);
uint16_t vim_rgb_led_index(void);

/* Timers. */
uint16_t vim_timer_start(void);
bool     vim_timer_elapsed(uint16_t start, uint16_t ms);
uint32_t vim_timer_start32(void);
bool     vim_timer_elapsed32(uint32_t start, uint32_t ms);

extern const vim_shortcut_t vim_default_shortcuts[];

#ifdef __cplusplus
}
#endif
