// Copyright 2026 qmk-vim-fn
// SPDX-License-Identifier: GPL-2.0-or-later
//
// vim_keymap_common.c — the shared keymap layer.
//
// The engine owns parsing/emission.  This file owns everything QMK-specific:
//   * mode <-> QMK layer synchronisation (TO-style, strictly exclusive)
//   * the Esc state machine and the 3 s real-Esc grace window
//   * Shift/Ctrl overlay layers (manual layer_on/off: LM() only has 4 bits)
//   * the 200 ms right-Cmd/BASE-Alt mouse entry (short tap = mode, long = mod)
//   * Fn physical-position redispatch (Fn outranks every vim layer)
//   * the PREFIX / OPERATOR / INDENT layer return-and-reidentify rules
//   * RGB indicator colours and the "back to typing" flash
//
// The 32 layer numbers come from vim_cfg_t; nothing here hard-codes 16..31.

#include "qmk-vim-fn/qmk/vim_keymap_common.h"
#include "qmk-vim-fn/qmk/vim_glue.h"
#include "qmk-vim-fn/engine/src/emit.h"

/* ------------------------------------------------------------------------- */
/* keyboard-level dispatch                                                    */
/* ------------------------------------------------------------------------- */
/* Real QMK's keyrecord_t has no `keycode` field: re-entering
 * process_record_quantum() re-resolves the code from the active layer, which
 * corrupts Fn-layer (SIDE_*) and re-identified codes.  process_record_kb()
 * takes the exact keycode, so that is the firmware transport.  The weak
 * fallbacks (host stubs only) live in vim_glue.c: a weak definition in this
 * TU would bind locally and could shadow the real QMK symbol in the firmware. */
#ifdef MOUSEKEY_ENABLE
#    include "mousekey.h"
#else
void mousekey_on(uint8_t code);
void mousekey_off(uint8_t code);
#endif
bool process_record_kb(uint16_t keycode, keyrecord_t *record);
void register_code16(uint16_t keycode);
void unregister_code16(uint16_t keycode);

/* ------------------------------------------------------------------------- */
/* timing                                                                     */
/* ------------------------------------------------------------------------- */
#define VIM_ESC_HOLD_MS  200u
#define VIM_ESC_GRACE_MS 3000u

uint32_t vim_timer_start32(void) {
    uint32_t t = timer_read32();
    return t ? t : 1;
}

bool vim_timer_elapsed32(uint32_t start, uint32_t ms) {
    return start != 0 && timer_elapsed32(start) >= ms;
}

uint16_t vim_timer_start(void) {
    uint16_t t = timer_read();
    return t ? t : 1;
}

bool vim_timer_elapsed(uint16_t start, uint16_t ms) {
    return start != 0 && timer_elapsed(start) >= ms;
}

/* ------------------------------------------------------------------------- */
/* QMK layer-key predicates                                                   */
/* ------------------------------------------------------------------------- */
#ifndef IS_QK_MOMENTARY
#    define IS_QK_MOMENTARY(kc) false
#endif
#ifndef IS_QK_LAYER_TAP
#    define IS_QK_LAYER_TAP(kc) false
#endif
#ifndef IS_QK_LAYER_MOD
#    define IS_QK_LAYER_MOD(kc) false
#endif
#ifndef IS_QK_LAYER_TAP_TOGGLE
#    define IS_QK_LAYER_TAP_TOGGLE(kc) false
#endif
#ifndef IS_QK_ONE_SHOT_LAYER
#    define IS_QK_ONE_SHOT_LAYER(kc) false
#endif
#ifndef IS_QK_TO
#    define IS_QK_TO(kc) false
#endif
#ifndef IS_QK_TOGGLE_LAYER
#    define IS_QK_TOGGLE_LAYER(kc) false
#endif
#ifndef IS_QK_DEF_LAYER
#    define IS_QK_DEF_LAYER(kc) false
#endif

bool vim_is_layer_key(uint16_t keycode) {
    return IS_QK_MOMENTARY(keycode) || IS_QK_LAYER_TAP(keycode) ||
           IS_QK_LAYER_MOD(keycode) || IS_QK_LAYER_TAP_TOGGLE(keycode) ||
           IS_QK_ONE_SHOT_LAYER(keycode) || IS_QK_TO(keycode) ||
           IS_QK_TOGGLE_LAYER(keycode) || IS_QK_DEF_LAYER(keycode);
}

bool vim_is_direct_mapped(uint16_t keycode) {
    switch (keycode) {
        case KC_LEFT: case KC_DOWN: case KC_UP: case KC_RGHT:
        case KC_HOME: case KC_END: case KC_PGUP: case KC_PGDN:
        case KC_DEL: case KC_BSPC: case KC_ENT: case KC_TAB:
            return true;
        default:
            return false;
    }
}

static bool is_basic_or_consumer(uint16_t kc) {
    /* QMK basic keycodes (letters, F-row, media/consumer, edit keys) all live
     * below 0x100.  Everything above it is a quantum/vendor code and must be
     * forwarded to QMK's own handler (BLE, reset, RGB_TEST, ...). */
    return kc != KC_NO && kc != KC_TRNS && kc < 0x100 &&
           !IS_MODIFIER_KEYCODE(kc);
}

static bool is_shift_held(void) {
    return (vim_glue_mods() & (MOD_BIT(KC_LSFT) | MOD_BIT(KC_RSFT))) != 0;
}

static bool is_ctrl_held(void) {
    return (vim_glue_mods() & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL))) != 0;
}

/* ------------------------------------------------------------------------- */
/* state                                                                      */
/* ------------------------------------------------------------------------- */
static const vim_cfg_t *s_cfg;
static kv_mode_t        s_last_mode;

/* Recursion guard: process_record_quantum() re-enters process_record_user on
 * real QMK.  While the Fn redispatch is running the second entry must be a
 * no-op so process_record_kb handles the custom/quantum keycode exactly once. */
static bool s_redispatch;

/* Esc state machine (README §1.1 / TR-1.1-09/10/13 / ESC-10/23).
 *
 * The press is swallowed and only records a SNAPSHOT (timestamp, mode, pending
 * state, Shift side, grace state).  All keys and every mode/layer change happen
 * on the release, using that snapshot and the press->release duration.  This is
 * the "press 吞、release 判" contract; doing it on the press made a long hold
 * emit on the first frame and switched the mode before the host saw the key. */
typedef enum {
    ESC_KIND_NONE = 0,
    ESC_KIND_NORMAL_IDLE,   /* NORMAL, no unfinished command */
    ESC_KIND_NORMAL_PENDING,/* NORMAL + operator/prefix/indent/count */
    ESC_KIND_VISUAL,        /* VISUAL / VISUAL_LINE: exit + exactly 1 Esc */
    ESC_KIND_INSERT,        /* INSERT: decision from the grace snapshot + hold */
    ESC_KIND_SHIFT_ESC_L,   /* INSERT + Shift+Esc -> '~' */
    ESC_KIND_SHIFT_ESC_R,   /* INSERT + Shift+Esc -> '`' (Shift stripped) */
    ESC_KIND_CAG,           /* Ctrl/Alt/GUI+Esc: host chord + strict clear */
} esc_kind_t;

static bool       s_esc_consumed;
static bool       s_esc_pressed;        /* a press is waiting for its release */
static esc_kind_t s_esc_kind;
static kv_mode_t  s_esc_mode;           /* mode snapshot taken on the press */
static bool       s_esc_grace_at_press; /* INSERT: 3 s window open on press */
static bool       s_esc_vim_lost;       /* vim toggled while Esc was held */
static uint32_t   s_esc_press_at;
static keypos_t   s_esc_pos;            /* physical position (pairing) */
static bool       s_esc_pos_valid;
static uint32_t   s_esc_grace;

/* E22: Esc pressed in VISUAL/VLINE.  Until the release decides, every key
 * that could cut/yank/replace the selection is swallowed (zero frames) so the
 * press snapshot cannot be overtaken by `d`/`c`/`y` typed during the hold.
 * Modifiers, layer keys, the mouse trigger and every Fn-layer key stay live. */
static bool       s_esc_freeze;

/* E2: a release-time layer_move() while Fn is physically held would clear the
 * Fn layer.  Defer the move to vim_keymap_common_task() after Fn is released. */
static uint8_t    s_defer_layer;
static bool       s_defer_layer_valid;

/* Fn redispatch consumption stack, keyed by physical position. */
enum { FN_KIND_PLAIN = 0, FN_KIND_CUSTOM = 1, FN_KIND_LAYER = 2 };
typedef struct {
    keypos_t pos;
    uint16_t kc;
    uint8_t  kind;
    uint8_t  layer; /* layer the code was resolved from (for forwarding) */
} fn_entry_t;
#define FN_STACK 8
static fn_entry_t s_fn_stack[FN_STACK];
static uint8_t    s_fn_n;

/* Re-identified key (VIM_PASSTHRU) release forwarding. */
#define REID_STACK 4
static fn_entry_t s_reid_stack[REID_STACK];
static uint8_t    s_reid_n;

/* Right-Shift + digit -> F-row consumption stack. */
#define RS_STACK 8
static keypos_t s_rs_pos[RS_STACK];
static uint8_t  s_rs_n;

/* Mouse entry FSM. */
static bool      s_mouse_down;
static bool      s_mouse_mod_sent;
static bool      s_mouse_passthrough;
static uint32_t  s_mouse_at;
static uint8_t   s_mouse_ret_layer;
static kv_mode_t s_mouse_ret_mode;

/* Fn+Caps toggling while Fn is held: only flip vim_enabled now, move layers on
 * Fn release (README §1.2 / §2.0.1). */
static bool s_toggle_pending;

/* defined later; used by the Fn redispatch and the mouse exit re-identify path */
static int  esc_press_process(uint16_t keycode, keyrecord_t *record);
static int  mode_entry_process(uint16_t keycode, keyrecord_t *record);
static bool is_alt_gui_held(void);
static void apply_layer_key(uint16_t kc, bool pressed);
static uint16_t mouse_modifier(void);
static void mouse_mod_apply(bool pressed);
static void mouse_release_all(void);

/* Review E1 regression: MOUSE is a temporary mode.  Its entry runs
 * kv_set_mode(MOUSE), which resets the VISUAL/VLINE offset model (the E1
 * contract for every path that leaves Visual).  A short mouse round-trip from
 * VISUAL must restore the entry model, otherwise the next `k`/`j` is emitted
 * against a reset model and the selection moves differ from a fresh session.
 * Save the model on entry and put it back only when returning to the same
 * VISUAL/VLINE mode. */
static kv_visual_snapshot_t s_mouse_visual;
static bool                 s_mouse_visual_valid;

/* Mouse keys whose press QMK already executed.  mouse_exit() force-releases
 * them (README §三.4 "松开所有鼠标键/指针/滚轮").  Shift+J/K wheels are
 * executed directly through mousekey_on/off and are tracked by physical
 * position so their release can be paired. */
#define MOUSE_HELD_MAX 8
static uint16_t s_mouse_held[MOUSE_HELD_MAX];
static uint8_t  s_mouse_held_n;
typedef struct {
    keypos_t pos;
    uint16_t kc;
} mouse_wheel_t;
static mouse_wheel_t s_mouse_wheel[MOUSE_HELD_MAX];
static uint8_t       s_mouse_wheel_n;

/* ------------------------------------------------------------------------- */
/* small helpers                                                              */
/* ------------------------------------------------------------------------- */
/* Defined after vim_layer_for_mode(), but used by it for the INSERT default. */
static uint8_t cfg_base_layer(void);

static uint8_t cfg_layer(uint8_t layer, uint8_t fallback) {
    return (layer == 0xFF) ? fallback : layer;
}

static uint8_t vim_layer_for_mode(kv_mode_t m) {
    if (!s_cfg) return 0;
    switch (m) {
        case KV_MODE_NORMAL:      return cfg_layer(s_cfg->normal_layer, 16);
        case KV_MODE_VISUAL:      return cfg_layer(s_cfg->visual_layer, 25);
        case KV_MODE_VISUAL_LINE: return cfg_layer(s_cfg->visual_line_layer, 28);
        case KV_MODE_MOUSE:       return cfg_layer(s_cfg->mouse_layer, 31);
        case KV_MODE_INSERT:
        default:                  return cfg_base_layer();
    }
}

/* Default-layer resolution.  ansi.c stores only the *base* layer in
 * default_layer_state: Mac -> 0, Win -> 2.  Layer 3 is the Win Fn MO() layer
 * and never becomes a default layer, so a Win Fn hold does not disturb the
 * detection.  0xFF disables the Win pair (older keyboards). */
static bool cfg_win_active(void) {
    return s_cfg && s_cfg->win_base_layer != 0xFF &&
           layer_state_cmp(default_layer_state, s_cfg->win_base_layer);
}

static uint8_t cfg_base_layer(void) {
    if (!s_cfg) return 0;
    if (cfg_win_active()) return s_cfg->win_base_layer;
    return cfg_layer(s_cfg->base_layer, 0);
}

static uint8_t cfg_fn_layer(void) {
    if (!s_cfg) return 0xFF;
    if (cfg_win_active()) return s_cfg->win_fn_layer;
    return s_cfg->fn_layer;
}

/* ------------------------------------------------------------------------- */
/* Raw-matrix modifiers (final7 / P2-R)                                       */
/* ------------------------------------------------------------------------- */
/* NORMAL_CTRL (layer 19) is applied by vim_keymap_common_task(), i.e. after
 * the whole matrix scan.  When Ctrl (bottom row) and a Shift+<key> change in
 * the SAME scan, QMK's matrix_task() processes the rows top-down: the letter's
 * event arrives BEFORE the Ctrl event, and its keycode was resolved through
 * NORMAL_SHIFT (17) as a VIM_*_UPPER command (or KC_NO).  Neither the physical
 * modifier shadow nor get_mods() can see Ctrl yet, but the debounced raw matrix
 * already contains it, so the shared layer checks the physical Ctrl positions
 * before letting such a key run a data-modifying vim command.
 *
 * The Ctrl positions are discovered from the BASE layer once per config (no
 * hard-coded matrix geometry in the firmware path).  Host harnesses that do not
 * model the matrix link the weak matrix_is_on() below; a probe may override it
 * with a strong definition to inject the same-scan modifier state. */
#if !defined(__arm__)
__attribute__((weak)) bool matrix_is_on(uint8_t row, uint8_t col) {
    (void)row;
    (void)col;
    return false;
}
/* The A host harness reports a flat 1x84 matrix while keymap lookups use the
 * real 6x17 physical grid; scan the grid the harness actually resolves. */
#    define VIM_RAW_MATRIX_ROWS 6
#    define VIM_RAW_MATRIX_COLS 17
#else
#    define VIM_RAW_MATRIX_ROWS MATRIX_ROWS
#    define VIM_RAW_MATRIX_COLS MATRIX_COLS
#endif

/* final10 / P2+P3: physical (pre-debounce) matrix access.
 *
 * matrix_is_on() returns the DEBOUNCED matrix.  QMK processes the changed keys
 * of one matrix scan row by row, and a modifier pressed in the same scan as a
 * letter has not necessarily been confirmed by the debouncer yet (Air75 V2
 * uses DEBOUNCE=2 and a ~1 ms scan): the letter's event (row 3) is processed
 * before the modifier's event (row 4/5), so neither get_mods(), the vim
 * modifier shadow nor the debounced matrix can see it.  raw_matrix[] already
 * holds this scan's physical levels, which is exactly what the host-chord
 * guards need.
 *
 * Air75 V2 is a single (non-split) board.  Other builds keep the debounced
 * matrix; host harnesses may provide a strong definition with a separate
 * physical matrix (verify/probe-fix-alt does exactly that). */
#if defined(__arm__) && !defined(SPLIT_KEYBOARD)
extern matrix_row_t raw_matrix[MATRIX_ROWS];
bool vim_raw_matrix_is_on(uint8_t row, uint8_t col) {
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) return false;
    return (raw_matrix[row] & ((matrix_row_t)1u << col)) != 0;
}
/* The firmware reads real physical levels.  Host harnesses do not, unless a
 * probe overrides this hook together with vim_raw_matrix_is_on(). */
bool vim_raw_matrix_modeled(void) { return true; }
#else
__attribute__((weak)) bool vim_raw_matrix_is_on(uint8_t row, uint8_t col) {
    return matrix_is_on(row, col);
}
/* Host harnesses that only model the debounced matrix must not run the
 * physical-shift re-resolution: their raw reads are always 0 and would turn
 * every sequential `Shift+J` back into the lowercase command.  A probe that
 * models both matrices overrides this with a strong `true`. */
__attribute__((weak)) bool vim_raw_matrix_modeled(void) { return false; }
#endif

#define VIM_RAW_MOD_MAX 8
static keypos_t         s_raw_mod_pos[VIM_RAW_MOD_MAX];
static uint8_t          s_raw_mod_bit[VIM_RAW_MOD_MAX];
static uint8_t          s_raw_mod_n;
static const vim_cfg_t *s_raw_mod_cfg;

/* QMK MOD_BIT mask of every modifier (Ctrl/Shift/Alt/GUI) held in the
 * PHYSICAL matrix (see vim_raw_matrix_is_on above).
 *
 * final7 / review-3 P2-R added the scan for Ctrl only; final8 extended it to
 * Alt/GUI (same-scan `3 + Alt/GUI + Shift + J` executed `3J`).  final10:
 *   - read the pre-debounce matrix (the debounced one is one or more scans
 *     late for a modifier pressed in the same scan);
 *   - collect Shift too, because the mouse-mode wheel (Shift+J/K) and the
 *     Alt+Shift+J/K host chords need the physical Shift before QMK processes
 *     it.
 * raw_host_mod_mask() deliberately filters Shift out: the P2-B guard must not
 * treat a plain (sequential) Shift+J as a host chord. */
#define VIM_HOST_MOD_MASK                                                   \
    (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL) | MOD_BIT(KC_LALT) |              \
     MOD_BIT(KC_RALT) | MOD_BIT(KC_LGUI) | MOD_BIT(KC_RGUI))
#define VIM_SHIFT_MOD_MASK (MOD_BIT(KC_LSFT) | MOD_BIT(KC_RSFT))

static uint8_t raw_mod_mask_all(void) {
    if (!s_cfg) return 0;
    if (s_raw_mod_cfg != s_cfg) {
        s_raw_mod_cfg = s_cfg;
        s_raw_mod_n   = 0;
        const uint8_t base = cfg_base_layer();
        for (uint8_t row = 0; row < VIM_RAW_MATRIX_ROWS; row++) {
            for (uint8_t col = 0; col < VIM_RAW_MATRIX_COLS; col++) {
                const uint16_t kc =
                    keymap_key_to_keycode(base, (keypos_t){row, col});
                uint8_t mod = 0;
                switch (kc) {
                    case KC_LCTL: mod = MOD_BIT(KC_LCTL); break;
                    case KC_RCTL: mod = MOD_BIT(KC_RCTL); break;
                    case KC_LSFT: mod = MOD_BIT(KC_LSFT); break;
                    case KC_RSFT: mod = MOD_BIT(KC_RSFT); break;
                    case KC_LALT: mod = MOD_BIT(KC_LALT); break;
                    case KC_RALT: mod = MOD_BIT(KC_RALT); break;
                    case KC_LGUI: mod = MOD_BIT(KC_LGUI); break;
                    case KC_RGUI: mod = MOD_BIT(KC_RGUI); break;
                    default: continue;
                }
                if (s_raw_mod_n < VIM_RAW_MOD_MAX) {
                    s_raw_mod_pos[s_raw_mod_n] = (keypos_t){row, col};
                    s_raw_mod_bit[s_raw_mod_n] = mod;
                    s_raw_mod_n++;
                }
            }
        }
    }
    uint8_t mask = 0;
    for (uint8_t i = 0; i < s_raw_mod_n; i++) {
        if (vim_raw_matrix_is_on(s_raw_mod_pos[i].row, s_raw_mod_pos[i].col))
            mask |= s_raw_mod_bit[i];
    }
    return mask;
}

static uint8_t raw_host_mod_mask(void) {
    return (uint8_t)(raw_mod_mask_all() & VIM_HOST_MOD_MASK);
}

static bool raw_shift_held(void) {
    return (raw_mod_mask_all() & VIM_SHIFT_MOD_MASK) != 0;
}

/* The keycodes NORMAL_SHIFT (17/18) maps to.  With Ctrl physically held these
 * are host chords (the NORMAL_CTRL layer maps the same positions to their BASE
 * codes); the same-scan race must not execute the vim command instead. */
static bool normal_shift_command(uint16_t kc) {
    switch (kc) {
        case VIM_D_UPPER: case VIM_C_UPPER: case VIM_Y_UPPER: case VIM_S_UPPER:
        case VIM_W_UPPER: case VIM_B_UPPER: case VIM_E_UPPER: case VIM_J_UPPER:
        case VIM_G_UPPER: case VIM_P_UPPER: case VIM_I_UPPER: case VIM_A_UPPER:
        case VIM_O_UPPER: case VIM_X_UPPER:
        case VIM_DOLLAR: case VIM_CARET: case VIM_DOWN_HOME:
        case VIM_VLINE: case VIM_INDENT_LT: case VIM_INDENT_GT:
            return true;
        default:
            return false;
    }
}

static bool vim_transient_active(void) {
    if (!s_cfg) return false;
    const uint8_t ls[] = {
        s_cfg->g_normal, s_cfg->delete_op_layer, s_cfg->change_op_layer,
        s_cfg->yank_op_layer, s_cfg->indent_layer,
        s_cfg->g_visual, s_cfg->g_vline,
    };
    for (unsigned i = 0; i < sizeof(ls) / sizeof(ls[0]); i++) {
        if (ls[i] != 0xFF && layer_state_cmp(layer_state, ls[i])) return true;
    }
    return false;
}

static bool vim_fn_active(void) {
    return s_cfg && cfg_fn_layer() != 0xFF && layer_state_cmp(layer_state, cfg_fn_layer());
}

/* E2 / README §1.2: while Fn is physically held, layer_move() would clear the
 * Fn layer (the layer state is a single set, not a stack).  Record the target
 * and let vim_keymap_common_task() apply it after Fn is released.  This is the
 * same rule already used by the vim-toggle path (s_toggle_pending). */
static void vim_move_layer_or_defer(uint8_t layer) {
    if (vim_fn_active()) {
        s_defer_layer       = layer;
        s_defer_layer_valid = true;
        return;
    }
    s_defer_layer_valid = false;
    layer_move(layer);
}

/* True for a layer owned by the vim state machine (mode / modifier / transient
 * layers).  A Fn-opened *factory* layer is not in this set. */
static bool vim_cfg_layer(uint8_t layer) {
    if (!s_cfg || layer == 0xFF) return false;
    const uint8_t ls[] = {
        cfg_base_layer(), s_cfg->normal_layer, s_cfg->normal_shift_l_layer,
        s_cfg->normal_shift_r_layer, s_cfg->normal_ctrl_layer,
        s_cfg->g_normal, s_cfg->delete_op_layer, s_cfg->change_op_layer,
        s_cfg->yank_op_layer, s_cfg->indent_layer, s_cfg->visual_layer,
        s_cfg->visual_shift_layer, s_cfg->g_visual, s_cfg->visual_line_layer,
        s_cfg->visual_line_shift_layer, s_cfg->g_vline, s_cfg->mouse_layer,
    };
    for (unsigned i = 0; i < sizeof(ls) / sizeof(ls[0]); i++) {
        if (ls[i] == layer) return true;
    }
    return false;
}

static void fn_push(fn_entry_t *stack, uint8_t *n, uint8_t cap,
                    keypos_t pos, uint16_t kc, uint8_t kind, uint8_t layer) {
    if (*n < cap) {
        stack[*n].pos = pos;
        stack[*n].kc = kc;
        stack[*n].kind = kind;
        stack[*n].layer = layer;
        (*n)++;
    }
}

static bool fn_take(fn_entry_t *stack, uint8_t *n, keypos_t pos,
                    fn_entry_t *out) {
    for (uint8_t i = 0; i < *n; i++) {
        if (stack[i].pos.row == pos.row && stack[i].pos.col == pos.col) {
            *out = stack[i];
            stack[i] = stack[--(*n)];
            return true;
        }
    }
    return false;
}

/* Deliver an exact custom/vendor keycode to QMK's keyboard handler.  Real QMK
 * keyrecord_t has no `keycode` field, so re-entering process_record_quantum()
 * would re-resolve the code from the active layer (Fn layer 4 -> RGB_SPD,
 * layer 31 -> MS_DOWN).  process_record_kb() receives the code directly.  The
 * layer is forced to the code's source only for host stubs whose keyboard
 * handler model (process_record_quantum) still resolves by layer. */
static void dispatch_custom(uint16_t kc, keyrecord_t *record, bool pressed,
                            uint8_t source_layer) {
    (void)kc;
    keyrecord_t r = *record;
    r.event.pressed = pressed;

    /* Force the layer the code was resolved from, then re-enter the *quantum*
    * handler.  This is the whole QMK chain: process_record_kb() (vendor keys)
    * followed by the core handlers such as process_rgb() (F13/F14: calling
    * process_record_kb() directly skipped process_rgb, so Fn+`,`/`.` no longer
    * changed the RGB speed).  Host stubs re-resolve by layer exactly like the
    * firmware (get_record_keycode), so the test transport is firmware-
    * homomorphic (review item 15). */
    const layer_state_t saved = layer_state;
    if (source_layer != 0xFF) layer_move(source_layer);

    s_redispatch = true;
    process_record_quantum(&r);
    s_redispatch = false;
    layer_state = saved;
}

/* ------------------------------------------------------------------------- */
/* Shift / Ctrl overlay layers                                                */
/* ------------------------------------------------------------------------- */
static void update_overlay_layers(void) {
    if (!s_cfg) return;

    const bool enabled = kv_vim_enabled() && !vim_fn_active();
    const kv_mode_t m = kv_get_mode();
    const bool in_normal = enabled && m == KV_MODE_NORMAL &&
                           layer_state_cmp(layer_state, cfg_layer(s_cfg->normal_layer, 16)) &&
                           !vim_transient_active();
    const bool in_visual = enabled && m == KV_MODE_VISUAL &&
                           layer_state_cmp(layer_state, cfg_layer(s_cfg->visual_layer, 25)) &&
                           !vim_transient_active();
    const bool in_vline = enabled && m == KV_MODE_VISUAL_LINE &&
                          layer_state_cmp(layer_state, cfg_layer(s_cfg->visual_line_layer, 28)) &&
                          !vim_transient_active();

    const bool lsft = (vim_glue_mods() & MOD_BIT(KC_LSFT)) != 0;
    const bool rsft = (vim_glue_mods() & MOD_BIT(KC_RSFT)) != 0;

    if (in_normal && lsft) layer_on(cfg_layer(s_cfg->normal_shift_l_layer, 17));
    else                   layer_off(cfg_layer(s_cfg->normal_shift_l_layer, 17));

    if (in_normal && rsft) layer_on(cfg_layer(s_cfg->normal_shift_r_layer, 18));
    else                   layer_off(cfg_layer(s_cfg->normal_shift_r_layer, 18));

    if (in_visual && (lsft || rsft)) layer_on(cfg_layer(s_cfg->visual_shift_layer, 26));
    else                             layer_off(cfg_layer(s_cfg->visual_shift_layer, 26));

    if (in_vline && (lsft || rsft)) layer_on(cfg_layer(s_cfg->visual_line_shift_layer, 29));
    else                            layer_off(cfg_layer(s_cfg->visual_line_shift_layer, 29));

    const bool ctrl_ok = enabled && m == KV_MODE_NORMAL &&
                         layer_state_cmp(layer_state, cfg_layer(s_cfg->normal_layer, 16)) &&
                         !vim_transient_active() && is_ctrl_held();
    if (ctrl_ok) layer_on(cfg_layer(s_cfg->normal_ctrl_layer, 19));
    else         layer_off(cfg_layer(s_cfg->normal_ctrl_layer, 19));
}

/* Level-triggered mode/layer sync, but only on a mode *transition* so the
 * temporary g/operator/indent layers are not immediately clobbered. */
static void sync_mode_layers(void) {
    if (!s_cfg) return;
    const kv_mode_t m = kv_get_mode();
    if (m == s_last_mode) return;
    if (vim_transient_active() || vim_fn_active()) return; /* retry later */

    const uint8_t target = vim_layer_for_mode(m);
    /* enter_normal()/enter_visual() in the host tests set the layer directly;
     * do not clobber a layer (or an overlay just opened on top of it) when the
     * target mode layer is already the active one. */
    if (!layer_state_cmp(layer_state, target)) layer_move(target);
    s_last_mode = m;
}

/* ------------------------------------------------------------------------- */
/* RGB / flash                                                                */
/* ------------------------------------------------------------------------- */
/* V6 / TR-2.0.1-07 / LED-05 / LED-12 / EXC-05/06: only a bare Normal count is
 * "pending" for the status LED (yellow).  The operator / prefix / indent / g
 * layers also keep kv_pending() true while their transient layer is active,
 * but the 承接报告 §2.5.1 says they keep the parent Normal colour (blue);
 * yellow is reserved for "Normal and a count digit has been pressed". */
bool vim_rgb_pending(void) {
    if (!s_cfg) return kv_pending();
    return kv_pending() && !vim_transient_active();
}

void vim_rgb_state_color(bool enabled, kv_mode_t m, bool pending, bool mouse,
                         uint8_t *r, uint8_t *g, uint8_t *b) {
    if (mouse)    { *r = 0x00; *g = 0xFF; *b = 0xFF; return; } /* cyan  */
    if (!enabled) { *r = 0xFF; *g = 0x00; *b = 0x00; return; } /* red   */
    switch (m) {
        case KV_MODE_VISUAL:      *r = 0x80; *g = 0x00; *b = 0x80; break; /* purple */
        case KV_MODE_VISUAL_LINE: *r = 0xFF; *g = 0x00; *b = 0x80; break; /* rose   */
        case KV_MODE_NORMAL:
            if (pending) { *r = 0xFF; *g = 0xFF; *b = 0x00; }
            else         { *r = 0x00; *g = 0x00; *b = 0xFF; }
            break;
        case KV_MODE_INSERT:
        default:                  *r = 0x00; *g = 0xFF; *b = 0x00; break; /* green */
    }
}

uint16_t vim_rgb_led_index(void) { return s_cfg ? s_cfg->led_index : 0; }

bool vim_insert_flash(void) {
    if (!s_cfg || !kv_vim_enabled()) return false;
    if (kv_get_mode() != KV_MODE_INSERT) return false;
    if (!s_esc_grace) return false;
    return !vim_timer_elapsed32(s_esc_grace, VIM_ESC_GRACE_MS);
}

bool vim_insert_flash_color(uint8_t *r, uint8_t *g, uint8_t *b) {
    if (!s_cfg || s_cfg->insert_flash_color == 0) return false;
    if (!vim_insert_flash()) return false;
    const uint32_t c = s_cfg->insert_flash_color;
    *r = (uint8_t)((c >> 16) & 0xFF);
    *g = (uint8_t)((c >> 8) & 0xFF);
    *b = (uint8_t)(c & 0xFF);
    return true;
}

/* ------------------------------------------------------------------------- */
/* host taps                                                                  */
/* ------------------------------------------------------------------------- */
/* Non-blocking taps.  tap_code16() waits TAP_CODE_DELAY (8 ms) between the
 * press and the release on every QMK build; the vim execution path must never
 * block (README §4.1 / T1 / U-20).  press/release are sent as two reports and
 * the caller keeps running. */
static void vim_tap_now(uint16_t keycode) {
    register_code16(keycode);
    unregister_code16(keycode);
}

void send_plain_tap(uint16_t keycode) {
    const uint8_t saved = get_mods();
    clear_mods();
    vim_tap_now(keycode);
    set_mods(saved);
}

/* Review N-F2: some VIM_* codes are direct host-key bindings that never enter
 * kv_kbd() (Ctrl+F/B, Up/Down+Home, Find, RShift+F-row, MAC_PRTA).  They still
 * complete a vim command, so an unfinished count/prefix must not leak into the
 * next command: `3- i` used to become `3i` and type ABC three times.
 * Outside INSERT this cancels the whole unfinished command (including its
 * repeat recording, matching "command completed").  In INSERT there can be no
 * count (entering INSERT resets the parser) and the running `.` recording must
 * not be split, so leave it alone. */
static void direct_key_consume_count(void) {
    if (kv_get_mode() == KV_MODE_INSERT) return;
    kv_cancel();
}

/* ------------------------------------------------------------------------- */
/* vim master switch                                                          */
/* ------------------------------------------------------------------------- */
static void vim_set_enabled_now(bool on) {
    /* A vim toggle while Esc is held drops the decision; stop freezing keys
     * as well (the pending release is swallowed by s_esc_vim_lost). */
    s_esc_freeze = false;
    /* R69: the toggle always resets the mode to INSERT.  A layer move that was
     * deferred by an Esc release from before the toggle (E2, Fn held) is now
     * stale: applying it after s_toggle_pending would restore NORMAL/16 while
     * vim is disabled.  Drop it before the task can see it. */
    s_defer_layer_valid = false;
    s_mouse_visual_valid = false;
    if (on) {
        /* Review N-11: vim can be enabled while the vim-off passthrough
         * modifier (right Cmd / Alt position) is still held.  That shadow
         * registration was only released by the "vim off" branch, so the host
         * kept RCmd down forever once the physical key was released after the
         * toggle.  Symmetric teardown: release every synthetic state that only
         * the disabled path owns, then start the enabled state clean. */
        if (s_mouse_passthrough) {
            mouse_mod_apply(false);
            s_mouse_passthrough = false;
        }
        if (s_mouse_mod_sent) {
            mouse_mod_apply(false);
            s_mouse_mod_sent = false;
        }
        s_mouse_down = false;
        s_mouse_at   = 0;
        mouse_release_all();
        if (s_cfg && s_cfg->vim_set_enabled) s_cfg->vim_set_enabled(true);
        else kv_enable();
        kv_set_mode(KV_MODE_INSERT);
        kv_cancel();
        s_esc_grace = 0;
        /* TR-1.1-14: a toggle while Esc is held must drop that decision; the
         * release stays swallowed (s_esc_consumed is deliberately kept). */
        if (s_esc_consumed) s_esc_vim_lost = true;
    } else {
        vim_glue_release_all();
        /* Review N-07: turning vim off while the mouse-entry modifier is held
         * left RGUI/RCmd registered forever.  Release everything this module
         * registered (long-press modifier, vim-off passthrough modifier) and
         * every held mouse key. */
        if (s_mouse_mod_sent) {
            mouse_mod_apply(false);
            s_mouse_mod_sent = false;
        }
        if (s_mouse_passthrough) {
            mouse_mod_apply(false);
            s_mouse_passthrough = false;
        }
        s_mouse_down = false;
        mouse_release_all();
        if (s_cfg && s_cfg->vim_set_enabled) s_cfg->vim_set_enabled(false);
        else kv_disable();
        kv_set_mode(KV_MODE_INSERT);
        kv_cancel();
        s_esc_grace = 0;
        if (s_esc_consumed) s_esc_vim_lost = true;
    }
    s_last_mode = KV_MODE_INSERT;
    /* README §1.2: while Fn is held only vim_enabled flips; the layer move is
     * deferred until Fn is released, otherwise the Fn layer is cleared mid-hold
     * and the remaining Fn combinations fall back to BASE. */
    if (vim_fn_active()) {
        s_toggle_pending = true;
    } else {
        layer_move(vim_layer_for_mode(KV_MODE_INSERT));
    }
}

static void toggle_vim(void) { vim_set_enabled_now(!kv_vim_enabled()); }

/* ------------------------------------------------------------------------- */
/* mouse entry                                                                */
/* ------------------------------------------------------------------------- */
static uint16_t mouse_modifier(void) {
    if (!s_cfg) return KC_RGUI;
    if (s_cfg->is_mac && s_cfg->is_mac()) return s_cfg->mod_mac;
    return s_cfg->mod_win ? s_cfg->mod_win : s_cfg->mod_mac;
}

/* register_code()/unregister_code() synthesise a modifier without producing a
 * key event, so vim_glue_mod_update() never sees it.  alt_gui_passthrough()
 * and the CAG gates read the shadow instead of get_mods(); keep the shadow in
 * sync here so the long-press mouse modifier really behaves like a modifier
 * (review R-01 / N-D3). */
static void mouse_mod_apply(bool pressed) {
    const uint16_t mod = mouse_modifier();
    if (pressed) register_code(mod);
    else         unregister_code(mod);
    vim_glue_mod_update(mod, pressed);
}

static void mouse_held_add(uint16_t kc) {
    for (uint8_t i = 0; i < s_mouse_held_n; i++)
        if (s_mouse_held[i] == kc) return;
    if (s_mouse_held_n < MOUSE_HELD_MAX) s_mouse_held[s_mouse_held_n++] = kc;
}

static void mouse_held_remove(uint16_t kc) {
    for (uint8_t i = 0; i < s_mouse_held_n; i++) {
        if (s_mouse_held[i] == kc) {
            s_mouse_held[i] = s_mouse_held[--s_mouse_held_n];
            return;
        }
    }
}

static void mouse_wheel_push(keypos_t pos, uint16_t kc) {
    for (uint8_t i = 0; i < s_mouse_wheel_n; i++)
        if (s_mouse_wheel[i].pos.row == pos.row &&
            s_mouse_wheel[i].pos.col == pos.col) {
            s_mouse_wheel[i].kc = kc;
            return;
        }
    if (s_mouse_wheel_n < MOUSE_HELD_MAX) {
        s_mouse_wheel[s_mouse_wheel_n].pos = pos;
        s_mouse_wheel[s_mouse_wheel_n].kc  = kc;
        s_mouse_wheel_n++;
    }
}

static bool mouse_wheel_take(keypos_t pos, uint16_t *kc) {
    for (uint8_t i = 0; i < s_mouse_wheel_n; i++) {
        if (s_mouse_wheel[i].pos.row == pos.row &&
            s_mouse_wheel[i].pos.col == pos.col) {
            *kc = s_mouse_wheel[i].kc;
            s_mouse_wheel[i] = s_mouse_wheel[--s_mouse_wheel_n];
            return true;
        }
    }
    return false;
}

/* README §三.4: leaving the mouse mode must release every held mouse button /
 * pointer / wheel instead of leaving core mousekey state stuck. */
static void mouse_release_all(void) {
    uint16_t released[MOUSE_HELD_MAX * 2];
    uint8_t  n = 0;
    /* Shift+J/K wheels live in BOTH registries (held for the generic teardown
     * and wheel for the physical-position pairing).  Release every code
     * exactly once: QMK mousekey_off is idempotent, but the host tests (and
     * any future accounting) must see one teardown per held key. */
    for (uint8_t i = 0; i < s_mouse_held_n; i++) {
        const uint16_t kc = s_mouse_held[i];
        bool dup = false;
        for (uint8_t j = 0; j < n; j++) if (released[j] == kc) { dup = true; break; }
        if (!dup) { released[n++] = kc; mousekey_off((uint8_t)kc); }
    }
    s_mouse_held_n = 0;
    for (uint8_t i = 0; i < s_mouse_wheel_n; i++) {
        const uint16_t kc = s_mouse_wheel[i].kc;
        bool dup = false;
        for (uint8_t j = 0; j < n; j++) if (released[j] == kc) { dup = true; break; }
        if (!dup) { released[n++] = kc; mousekey_off((uint8_t)kc); }
    }
    s_mouse_wheel_n = 0;
}

/* NEW-01 / E18: the Esc release is resolved *before* mouse_mode_process(), so
 * when it leaves MOUSE the mouse FSM teardown would never run.  Release every
 * held mouse key/wheel and drop the trigger/long-press state here (README
 * §三.4).  The Esc decision itself is applied by the caller; this helper only
 * tears the mouse state down. */
static void mouse_leave_for_esc(void) {
    if (kv_get_mode() != KV_MODE_MOUSE) return;
    mouse_release_all();
    s_mouse_down = false;
    s_mouse_at   = 0;
    if (s_mouse_mod_sent) {
        mouse_mod_apply(false);
        s_mouse_mod_sent = false;
    }
    /* Esc restores the press-snapshot mode (NORMAL/INSERT/...), never the
     * visual model; a later VISUAL session must start clean. */
    s_mouse_visual_valid = false;
}

static void mouse_enter(void) {
    if (!s_cfg) return;
    /* Wireless-link gate: do not enter MOUSE on a link that cannot carry the
     * mouse report.  The Air75 callback is currently always true, but the
     * call site is real (S-V14) and a future RF/6KRO restriction takes effect
     * here without touching the mouse FSM. */
    if (s_cfg->link_ok && !s_cfg->link_ok()) return;
    s_mouse_ret_mode = kv_get_mode();
    /* E1 regression: keep the VISUAL/VLINE offset model across the temporary
     * MOUSE mode (kv_set_mode(MOUSE) below resets it by contract). */
    s_mouse_visual_valid =
        (s_mouse_ret_mode == KV_MODE_VISUAL || s_mouse_ret_mode == KV_MODE_VISUAL_LINE);
    if (s_mouse_visual_valid) kv_visual_snapshot(&s_mouse_visual);
    /* N-F-05: remember the MODE layer, never a g/operator/indent transient
     * layer.  The pending command is discarded by kv_set_mode(MOUSE) below, so
     * restoring a transient layer would leave an empty operator layer that
     * sync_mode_layers() can never heal (review E5/E6). */
    s_mouse_ret_layer = vim_layer_for_mode(s_mouse_ret_mode);
    /* N-F-04: do NOT call kv_cancel() here.  kv_cancel() commits an INSERT
     * recording (rec_commit_insert -> D26 Left + counted-insert replay), which
     * made a short mouse tap replay `3i abc` twice and move the cursor left.
     * kv_set_mode(MOUSE) already aborts the pending input without committing;
     * entering the mouse mode must be a zero-frame operation (README §三.1). */
    kv_set_mode(KV_MODE_MOUSE);
    s_esc_grace = 0;
    layer_move(cfg_layer(s_cfg->mouse_layer, 31));
}

static void mouse_exit(void) {
    mouse_release_all();
    kv_cancel();
    kv_set_mode(s_mouse_ret_mode);
    layer_move(s_mouse_ret_layer);
    /* E1 regression: returning to the same Visual mode restores the model
     * saved on entry.  Other entry modes carry no visual state. */
    if (s_mouse_visual_valid) {
        kv_visual_restore(&s_mouse_visual);
        s_mouse_visual_valid = false;
    }
}

static bool mouse_trigger_process(uint16_t keycode, keyrecord_t *record) {
    if (!s_cfg || s_cfg->trigger_kc == 0 || keycode != s_cfg->trigger_kc) {
        return false;
    }

    if (!kv_vim_enabled()) {
        /* vim off: the right-Cmd position must behave like a normal modifier
         * key again, not like the mouse entry. */
        if (record->event.pressed) {
            if (!s_mouse_passthrough) {
                mouse_mod_apply(true);
                s_mouse_passthrough = true;
            }
        } else if (s_mouse_passthrough) {
            mouse_mod_apply(false);
            s_mouse_passthrough = false;
        }
        return true;
    }

    if (record->event.pressed) {
        if (s_mouse_down) return true;
        s_mouse_down     = true;
        s_mouse_mod_sent = false;
        s_mouse_at       = timer_read32();
        return true;
    }

    if (!s_mouse_down) return false;
    s_mouse_down = false;
    if (s_mouse_mod_sent) {
        s_mouse_mod_sent = false;
        mouse_mod_apply(false);
        return true;
    }
    if (kv_get_mode() == KV_MODE_MOUSE) mouse_exit();
    else                                mouse_enter();
    return true;
}

static bool is_mouse_key(uint16_t kc) {
    switch (kc) {
        case MS_LEFT: case MS_RGHT: case MS_DOWN: case MS_UP:
        case MS_BTN1: case MS_BTN2: case MS_WHLU: case MS_WHLD:
#if defined(MS_WHLL) && defined(MS_WHLR)
        case MS_WHLL: case MS_WHLR:
#endif
            return true;
        default:
            return false;
    }
}

/* Exit MOUSE and re-identify the physical key in the entry mode (README §三.4 /
 * v3 LAY-17/MSK-07/MSQ-03/MQS-05).  The key never reaches QMK with its BASE
 * resolution: VIM_* codes are executed, KC_NO positions are swallowed, and a
 * genuine BASE pass-through is left to QMK by returning 2. */
static int mouse_exit_redispatch(uint16_t keycode, keyrecord_t *record) {
    const keypos_t key = record->event.key;
    const kv_mode_t ret_mode = s_mouse_ret_mode;
    const uint8_t   ret_layer = s_mouse_ret_layer;

    mouse_release_all();
    kv_cancel();
    kv_set_mode(ret_mode);
    layer_move(ret_layer);
    if (s_mouse_visual_valid) {
        kv_visual_restore(&s_mouse_visual);
        s_mouse_visual_valid = false;
    }

    /* Review N-D2 / N-F1: MOUSE mode does not run update_overlay_layers(), so
     * the Shift overlay is not in layer_state while the key is re-identified.
     * Choose the Shift layer by the *entry mode*, NOT by
     * `ret_layer == mode_layer`: entering MOUSE from a D_OP / G / INDENT
     * transient layer still belongs to the entry mode (a transient layer has
     * no Shift variant of its own), and the old equality test silently lost
     * Shift there (d -> MOUSE -> Shift+C used to run lowercase `c`). */
    uint8_t src_layer = ret_layer;
    if (is_shift_held()) {
        if (ret_mode == KV_MODE_NORMAL) {
            src_layer = (vim_glue_mods() & MOD_BIT(KC_RSFT))
                            ? cfg_layer(s_cfg->normal_shift_r_layer, 18)
                            : cfg_layer(s_cfg->normal_shift_l_layer, 17);
        } else if (ret_mode == KV_MODE_VISUAL) {
            src_layer = cfg_layer(s_cfg->visual_shift_layer, 26);
        } else if (ret_mode == KV_MODE_VISUAL_LINE) {
            src_layer = cfg_layer(s_cfg->visual_line_shift_layer, 29);
        }
    }

    uint16_t kc = keymap_key_to_keycode(src_layer, key);
    if (src_layer != ret_layer && kc == KC_TRNS) {
        kc = keymap_key_to_keycode(ret_layer, key);
    }
    if (kc == KC_TRNS) {
        kc = keymap_key_to_keycode(cfg_base_layer(), key);
    }
    /* Review N-D1: KC_NO is an explicit swallow in the vim layer (NORMAL maps
     * q/r/t/f/z/n/m/, to KC_NO).  Never fall through to BASE: the already
     * resolved keycode would leak a host character.  Pair the press so its
     * release is swallowed too (otherwise QMK emits an empty report). */
    if (kc == KC_NO || kc == KC_TRNS) {
        vim_glue_swallow(key);
        return 1;
    }

    /* Esc follows the Esc rules of the *source* mode (NORMAL idle -> real Esc
     * + Insert + 3 s window; Visual -> one Esc + NORMAL; ...). */
    if (kc == VIM_ESC || kc == KC_ESC) {
        /* Pass the real code: Insert resolves KC_ESC (Shift+Esc shortcut),
         * NORMAL/transient layers resolve VIM_ESC. */
        (void)esc_press_process(kc, record);
        return 1;
    }

    const bool keep = vim_pipeline_process(kc, record, s_cfg);
    if (!keep) {
        vim_glue_swallow(key);
        return 1;
    }
    if (keycode != kc) {
        /* The origin layer resolves differently from BASE (e.g. NORMAL h ->
         * Left).  A layer key (TO/MO/...) must be applied, never tapped:
         * TO(21)=0x5215 has low byte 0x15, and vim_tap_now() would leak an 'r'
         * to the host (review N-01).  mode_entry_process() already fed the
         * operator key inside vim_pipeline_process(), so only the layer switch
         * and the release pairing remain. */
        if (vim_is_layer_key(kc)) {
            apply_layer_key(kc, true);
            fn_push(s_reid_stack, &s_reid_n, REID_STACK, key, kc,
                    FN_KIND_LAYER, ret_layer);
            return 1;
        }
        /* Plain origin-layer key (arrow/list op): deliver it ourselves and
         * consume the BASE one. */
        vim_tap_now(kc);
        vim_glue_swallow(key);
        return 1;
    }
    return 2; /* the outer event already carries the same BASE code */
}

/* final10 / P2-mouse: README §三.2 — in MOUSE mode the physical arrow keys
 * are pointer keys, exactly equivalent to h/j/k/l, and must NOT leave the
 * mode:
 *     ← / ↓ / ↑ / → = MS_LEFT / MS_DOWN / MS_UP / MS_RGHT
 * (h/j/k/l stay pointer left/down/up/right on the MOUSE layer; the wheel is
 *  only Shift+J/K, §三.3.)  The arrow positions fall through layer 31 to
 * BASE, so resolve them by PHYSICAL position: a KC_TRNS/KC_NO/overridden
 * arrow position still works, and codes already resolved to MS_* are covered
 * too. */
static uint16_t mouse_pointer_for(keypos_t key) {
    uint16_t kc = keymap_key_to_keycode(cfg_base_layer(), key);
    if (kc == KC_TRNS) kc = KC_NO;
    switch (kc) {
        case KC_LEFT: return MS_LEFT;
        case KC_DOWN: return MS_DOWN;
        case KC_UP:   return MS_UP;
        case KC_RGHT: return MS_RGHT;
        default:      return 0;
    }
}

/* Returns 0 = not handled, 1 = consumed, 2 = handled and pass to QMK. */
static int mouse_mode_process(uint16_t keycode, keyrecord_t *record) {
    if (kv_get_mode() != KV_MODE_MOUSE) return 0;

    if (!record->event.pressed) {
        /* final10 / P2-mouse: the physical arrow keys are pointer keys, in
         * both directions (press and release), and are resolved by PHYSICAL
         * position.  This must come before is_mouse_key(): the MOUSE layer
         * maps ↑/↓ to MS_WHL* (its h/j/k/l wheel legacy), so the keycode
         * alone cannot tell a physical arrow from a wheel key.  The host must
         * never see the bare KC_LEFT/... arrow. */
        const uint16_t mp = mouse_pointer_for(record->event.key);
        if (mp) {
            mousekey_off((uint8_t)mp);
            mouse_held_remove(mp);
            return 1;
        }
        if (is_mouse_key(keycode)) {
            uint16_t wk;
            if (mouse_wheel_take(record->event.key, &wk)) {
                mousekey_off((uint8_t)wk);
                mouse_held_remove(wk);
                return 1;
            }
            mouse_held_remove(keycode);
            return 2;
        }
        return 2; /* e.g. the release of a modifier */
    }

    if (IS_MODIFIER_KEYCODE(keycode)) {
        if (keycode == KC_LSFT || keycode == KC_RSFT) return 2;
        mouse_exit(); /* Ctrl/Alt/Gui: exit, then let QMK deliver the modifier */
        return 2;
    }

    /* final10 / P2-mouse: physical arrows move the pointer (README §三.2,
     * equivalent to h/j/k/l), never the wheel and never an exit.  Resolved by
     * physical position before is_mouse_key() for the same reason as the
     * release path above. */
    {
        const uint16_t mp = mouse_pointer_for(record->event.key);
        if (mp) {
            mousekey_on((uint8_t)mp);
            mouse_held_add(mp);
            return 1;
        }
    }

    if (is_mouse_key(keycode)) {
        /* Shift+J / Shift+K = wheel (README §三.3).  Execute through QMK's
         * mousekey API; forwarding the code through process_record_quantum
         * would be re-resolved by layer 31 to MS_DOWN/MS_UP and would not run
         * the mousekey action at all.
         *
         * final10 / P3-mouse: Shift pressed in the same scan as J/K is not in
         * the shadow/get_mods() yet (J is row 3, Shift is row 4, DEBOUNCE=2 may
         * not have confirmed it) -> the key fell through to a plain pointer
         * move.  raw_shift_held() closes that race; a sequential (already
         * registered) Shift keeps the old is_shift_held() path. */
        if ((keycode == MS_DOWN || keycode == MS_UP) &&
            (is_shift_held() || raw_shift_held())) {
            const uint16_t wheel = (keycode == MS_DOWN) ? MS_WHLD : MS_WHLU;
            mousekey_on((uint8_t)wheel);
            mouse_held_add(wheel);
            mouse_wheel_push(record->event.key, wheel);
            return 1;
        }
        mouse_held_add(keycode);
        return 2;
    }

    /* Any other key exits and is re-identified in the entry mode. */
    return mouse_exit_redispatch(keycode, record);
}

/* ------------------------------------------------------------------------- */
/* Fn physical-position redispatch                                            */
/* ------------------------------------------------------------------------- */
/* Forward a Fn-layer custom code to QMK's own handler with the layer it was
 * resolved from (Fn layer 1, or the Fn-opened side-light layer 4). */
static void fn_redispatch_key(uint16_t kc, keyrecord_t *record, bool pressed,
                              uint8_t source_layer) {
    dispatch_custom(kc, record, pressed,
                    source_layer != 0xFF ? source_layer
                                         : (s_cfg ? cfg_fn_layer() : 0xFF));
}

static int fn_reparse_process(uint16_t keycode, keyrecord_t *record) {
    (void)keycode;
    if (!s_cfg || cfg_fn_layer() == 0xFF) return 0;
    if (!layer_state_cmp(layer_state, cfg_fn_layer())) return 0;

    const keypos_t key = record->event.key;
    uint16_t kc  = KC_TRNS;
    uint8_t  src = cfg_fn_layer();

    /* A layer the Fn layer itself opened sits above Fn in QMK's top-down
     * resolution, so it must win at that position: Air75 V2 Fn+M enters the
     * factory side-light layer 4, whose SIDE_* keys are shadowed by the Fn
     * layer's RGB_* keys if we read Fn first. 0 means "no such layer". */
    if (s_cfg->side_light_layer != 0 &&
        layer_state_cmp(layer_state, s_cfg->side_light_layer)) {
        const uint16_t side =
            keymap_key_to_keycode(s_cfg->side_light_layer, key);
        if (side != KC_TRNS && side != KC_NO) {
            kc  = side;
            src = s_cfg->side_light_layer;
        }
    }
    /* Generic form of the same rule: a layer the Fn key itself opened sits
     * above Fn and must win at that position.  Only quantum/vendor codes
     * (>= 0x100) are taken, and vim's own mode/transient layers are excluded,
     * so Fn+1 still reaches the Fn layer's LNK_BLE1. */
    if (kc == KC_TRNS && cfg_fn_layer() != 0xFF) {
        for (int l = 31; l > (int)cfg_fn_layer(); l--) {
            if (!layer_state_cmp(layer_state, (uint8_t)l)) continue;
            if (vim_cfg_layer((uint8_t)l)) continue;
            const uint16_t v = keymap_key_to_keycode((uint8_t)l, key);
            if (v != KC_TRNS && v != KC_NO && v >= 0x100) {
                kc  = v;
                src = (uint8_t)l;
                break;
            }
        }
    }

    /* README §2.0.0: Fn is resolved by physical position. */
    if (kc == KC_TRNS) kc = keymap_key_to_keycode(cfg_fn_layer(), key);

    if (kc == KC_TRNS) {
        kc  = keymap_key_to_keycode(cfg_base_layer(), key);
        src = cfg_base_layer();
        if (kc == KC_TRNS || kc == KC_NO) return 2;
        if (IS_MODIFIER_KEYCODE(kc)) return 2;
        if (vim_is_layer_key(kc)) return 2;
        /* README §1.1 / v3 ESC-15: while Fn is held Esc belongs to the
         * keyboard and a short press has no function (zero frames). */
        if (kc == KC_ESC) {
            fn_push(s_fn_stack, &s_fn_n, FN_STACK, key, KC_ESC,
                    FN_KIND_PLAIN, src);
            return 1;
        }
        /* E22 / NEW-02: an Fn layer position that is KC_TRNS falls back to
         * BASE; while an Esc press freezes a Visual selection those BASE keys
         * must stay swallowed.  Explicit Fn function codes were resolved
         * above and keep working. */
        if (s_esc_freeze) {
            vim_glue_swallow(key);
            return 1;
        }
    }

    if (kc == KC_TRNS) return 2;

    if (kc == KC_NO) {
        fn_push(s_fn_stack, &s_fn_n, FN_STACK, key, KC_NO, FN_KIND_PLAIN, src);
        return 1;
    }
    if (kc == VIM_TOGGLE) {
        toggle_vim();
        fn_push(s_fn_stack, &s_fn_n, FN_STACK, key, VIM_TOGGLE, FN_KIND_PLAIN, src);
        return 1;
    }
    if (kc == VIM_ESC) {
        /* Fn+Esc belongs to the keyboard: a short press has no function. */
        fn_push(s_fn_stack, &s_fn_n, FN_STACK, key, VIM_ESC, FN_KIND_PLAIN, src);
        return 1;
    }
    if (vim_is_layer_key(kc)) {
        /* MO/LT/TO (e.g. Fn+M -> MO(4)) is resolved here, from the Fn layer,
         * because QMK already resolved the physical key to the vim layer's
         * KC_NO.  Returning 2 would let QMK process that stale KC_NO and the
         * layer would never open (review #2 P1).  Apply the layer directly and
         * pair it from the Fn consumption stack. */
        (void)mode_entry_process(kc, record);
        apply_layer_key(kc, true);
        fn_push(s_fn_stack, &s_fn_n, FN_STACK, key, kc, FN_KIND_LAYER, src);
        return 1;
    }
    if (is_basic_or_consumer(kc)) {
        vim_tap_now(kc); /* keep the physical modifiers, like QMK's own tap */
        fn_push(s_fn_stack, &s_fn_n, FN_STACK, key, kc, FN_KIND_PLAIN, src);
        return 1;
    }

    /* Custom / quantum / vendor code (BLE, reset, RGB_TEST, SIDE_*, ...). */
    fn_redispatch_key(kc, record, true, src);
    fn_push(s_fn_stack, &s_fn_n, FN_STACK, key, kc, FN_KIND_CUSTOM, src);
    return 1;
}

/* ------------------------------------------------------------------------- */
/* right Shift + number -> F row (any mode)                                   */
/* ------------------------------------------------------------------------- */
static uint16_t rshift_f_key(keypos_t key) {
    if (!s_cfg) return 0;
    const uint16_t base = keymap_key_to_keycode(cfg_base_layer(), key);
    switch (base) {
        case KC_1: return KC_F1;
        case KC_2: return KC_F2;
        case KC_3: return KC_F3;
        case KC_4: return KC_F4;
        case KC_5: return KC_F5;
        case KC_6: return KC_F6;
        case KC_7: return KC_F7;
        case KC_8: return KC_F8;
        case KC_9: return KC_F9;
        case KC_0: return KC_F10;
        case KC_MINS: return KC_F11;
        case KC_EQL: return KC_F12;
        default: return 0;
    }
}

/* ------------------------------------------------------------------------- */
/* Esc                                                                        */
/* ------------------------------------------------------------------------- */
/* Press->release duration with wrap-safe subtraction.  Deliberately not
 * vim_timer_elapsed32(): that helper treats start==0 as "never started", and
 * the press timestamp is legitimately 0 on a cold boot or in a host sim. */
static bool esc_held_at_least(uint32_t ms) {
    return (uint32_t)(timer_read32() - s_esc_press_at) >= ms;
}

static int esc_release_process(uint16_t keycode, keyrecord_t *record) {
    if (!s_esc_consumed) return 0;
    if (keycode != VIM_ESC && keycode != KC_ESC) {
        /* Between press and release a layer/mode change may make QMK hand the
         * release a different code; fall back to the physical position that
         * was consumed (README §4.2 press/release pairing). */
        if (!s_esc_pos_valid || record->event.key.row != s_esc_pos.row ||
            record->event.key.col != s_esc_pos.col) {
            return 0;
        }
    }

    s_esc_consumed  = false;
    s_esc_pos_valid = false;
    s_esc_freeze    = false;
    const esc_kind_t kind = s_esc_kind;
    s_esc_kind = ESC_KIND_NONE;
    const bool press_was_seen = s_esc_pressed;
    s_esc_pressed = false;
    if (!press_was_seen) return 1;

    /* NEW-01 / E18: if the mouse trigger opened MOUSE while Esc was held, the
     * Esc release wins over mouse_mode_process().  That path never runs the
     * mouse FSM teardown, so release held wheels/buttons/pointer here before
     * restoring the snapshot mode. */
    mouse_leave_for_esc();

    /* TR-1.1-14 / ESC-17: vim was toggled while Esc was held.  Drop the
     * decision but still swallow the release (no orphan key-up, zero frames). */
    if (s_esc_vim_lost || !kv_vim_enabled()) {
        s_esc_vim_lost = false;
        return 1;
    }
    s_esc_vim_lost = false;

    switch (kind) {
        case ESC_KIND_SHIFT_ESC_L:
            /* Shift+Esc is an Insert-mode host shortcut (README §1.1).  It
             * keeps INSERT and never touches the grace window (TR-1.1-28).
             * NEW-06: a mouse entry during the hold must not leave MOUSE --
             * the press snapshot (INSERT) wins. */
            if (kv_get_mode() != KV_MODE_INSERT) {
                kv_set_mode(KV_MODE_INSERT);
                vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_INSERT));
            }
            send_plain_tap(LSFT(KC_GRV));
            return 1;
        case ESC_KIND_SHIFT_ESC_R:
            if (kv_get_mode() != KV_MODE_INSERT) {
                kv_set_mode(KV_MODE_INSERT);
                vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_INSERT));
            }
            send_plain_tap(KC_GRV); /* right Shift is stripped by the tap */
            return 1;
        case ESC_KIND_CAG: {
            /* Review X8 / N-F-06: Ctrl/Alt/GUI+Esc is a host chord, but it must
             * not leave an operator/prefix/visual state behind.  INSERT stays
             * INSERT: a host chord must never commit an insert recording
             * (N-F-04: no Left, no counted-insert replay).
             * NEW-06: the mouse trigger may have switched to MOUSE during the
             * hold; restore the press snapshot (INSERT or NORMAL) instead of
             * staying in MOUSE/31. */
            const kv_mode_t target = (s_esc_mode == KV_MODE_INSERT)
                                         ? KV_MODE_INSERT
                                         : KV_MODE_NORMAL;
            if (kv_get_mode() != target) {
                kv_cancel(); /* in MOUSE this cannot commit an insert (mode != INSERT) */
                kv_set_mode(target);
                vim_move_layer_or_defer(vim_layer_for_mode(target));
                s_esc_grace = 0;
            } else if (target == KV_MODE_NORMAL) {
                kv_cancel();
                vim_move_layer_or_defer(vim_layer_for_mode(target));
                s_esc_grace = 0;
            }
            vim_tap_now(KC_ESC); /* physical Ctrl/Alt/GUI stays registered */
            return 1;
        }
        case ESC_KIND_VISUAL:
            /* TR-1.1-10/ESC-10 + E22: the press snapshot froze the Visual
             * selection, so the release must unconditionally produce exactly
             * one host Esc and NORMAL.  Do NOT delegate to kv_kbd(KV_ESC):
             * that is a passthrough if a mouse entry has changed the mode in
             * the meantime (E18), and it also silently emits nothing when the
             * engine was already moved out (old E22).  Abandon anything that
             * slipped through, reset the visual offset model, go home. */
            kv_cancel();
            kv_set_mode(KV_MODE_NORMAL);
            vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_NORMAL));
            s_esc_grace = 0;
            vim_emit_key(KC_ESC); /* one single-report host Esc, no orphan */
            return 1;
        case ESC_KIND_NORMAL_PENDING:
            /* Unfinished operator/prefix/indent/count: abandon it, go home and
             * give the host exactly one real Esc (TR-1.1-31/32/33/34/35).
             * The pending state was already cleared silently on the press
             * (E21), so this is idempotent. */
            kv_cancel();
            kv_set_mode(KV_MODE_NORMAL);
            vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_NORMAL));
            s_esc_grace = 0;
            send_plain_tap(KC_ESC); /* Shift+Esc must not leak Shift (review B) */
            return 1;
        case ESC_KIND_NORMAL_IDLE:
            /* NORMAL idle: one real Esc, enter INSERT, open the 3 s window. */
            kv_cancel();
            kv_set_mode(KV_MODE_INSERT);
            s_esc_grace = vim_timer_start32();
            vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_INSERT));
            send_plain_tap(KC_ESC);
            return 1;
        case ESC_KIND_INSERT:
            if (s_esc_grace_at_press && !esc_held_at_least(VIM_ESC_HOLD_MS)) {
                /* In-window short tap: one real Esc, stay INSERT, restart the
                 * 3 s window (TR-1.1-03 / ESC-02/13).  The press snapshot is
                 * authoritative (TR-1.1-10): if another path moved the mode
                 * while Esc was held, restore the INSERT side of the snapshot
                 * (never touch an ongoing recording when already there). */
                if (kv_get_mode() != KV_MODE_INSERT) {
                    kv_set_mode(KV_MODE_INSERT);
                    vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_INSERT));
                }
                s_esc_grace = vim_timer_start32();
                send_plain_tap(KC_ESC);
            } else {
                /* Outside the window, or held >= 200 ms: NORMAL, zero frames
                 * (TR-1.1-01/02/04/05/20 / ESC-01/03/14). */
                s_esc_grace = 0;
                kv_cancel();
                kv_set_mode(KV_MODE_NORMAL);
                vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_NORMAL));
            }
            return 1;
        default:
            return 1;
    }
}

static int esc_press_process(uint16_t keycode, keyrecord_t *record) {
    if (keycode != VIM_ESC && keycode != KC_ESC) return 0;
    if (!kv_vim_enabled()) return 0;

    /* Press: take the snapshot only.  No host key and no mode change
     * (TR-1.1-09/10/13, ESC-10/23).  Two silent state changes are required so
     * a key pressed during the hold cannot execute the command the user is
     * trying to cancel (E21/E22):
     *   * NORMAL with pending input: abandon it now, move home.  A following
     *     `j` is then a plain motion, not `dj`.
     *   * VISUAL/VLINE: freeze the selection; the keys that could cut/yank it
     *     are swallowed until the release (see the press branch of
     *     vim_pipeline_process()).  Mode/layer stay untouched (H-G25a). */
    s_esc_consumed       = true;
    s_esc_pressed        = true;
    s_esc_vim_lost       = false;
    s_esc_press_at       = timer_read32();
    s_esc_pos            = record->event.key;
    s_esc_pos_valid      = true;
    s_esc_mode           = kv_get_mode();
    s_esc_grace_at_press = false;

    const uint8_t mods = vim_glue_mods();

    if (mods & (MOD_MASK_CTRL | MOD_MASK_ALT | MOD_MASK_GUI)) {
        /* Ctrl/Alt/GUI+Esc is a host shortcut; the state cleanup happens on
         * the release so the press is still zero-frame. */
        s_esc_kind = ESC_KIND_CAG;
        /* Review E: a CAG Esc held over a VISUAL selection must freeze it just
         * like a plain Esc; otherwise `d` typed during the hold cuts it. */
        if (s_esc_mode == KV_MODE_VISUAL || s_esc_mode == KV_MODE_VISUAL_LINE) {
            s_esc_freeze = true;
        }
        /* P3-2 (final5): a CAG Esc held over an unfinished NORMAL command is
         * the same "cancel" gesture as a plain Esc press.  Without this the
         * pending operator stayed alive and a `j` typed during the hold
         * executed `dj` (data loss).  Cancel silently on the press; the
         * release still sends exactly one host Ctrl+Esc chord. */
        if (s_esc_mode == KV_MODE_NORMAL &&
            (vim_transient_active() || kv_pending())) {
            kv_cancel();
            vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_NORMAL));
            s_esc_grace = 0;
        }
        return 1;
    }

    if (keycode == KC_ESC && s_esc_mode == KV_MODE_INSERT && s_cfg &&
        s_cfg->shift_esc_enable &&
        (mods & (MOD_BIT(KC_LSFT) | MOD_BIT(KC_RSFT)))) {
        /* Judged from the PRESS snapshot (TR-1.1-26 / ESC-18): releasing
         * Shift before Esc must not turn '~' into a mode switch. */
        s_esc_kind = (mods & MOD_BIT(KC_LSFT)) ? ESC_KIND_SHIFT_ESC_L
                                               : ESC_KIND_SHIFT_ESC_R;
        return 1;
    }

    switch (s_esc_mode) {
        case KV_MODE_VISUAL:
        case KV_MODE_VISUAL_LINE:
            s_esc_kind = ESC_KIND_VISUAL;
            /* E22: freeze every destructive key until the release. */
            s_esc_freeze = true;
            break;
        case KV_MODE_NORMAL:
            s_esc_kind = (vim_transient_active() || kv_pending())
                             ? ESC_KIND_NORMAL_PENDING
                             : ESC_KIND_NORMAL_IDLE;
            if (s_esc_kind == ESC_KIND_NORMAL_PENDING) {
                /* E21: cancel the unfinished operator/prefix/count NOW,
                 * silently (no host frame), so the next key is parsed in
                 * NORMAL (`j` moves, it does not delete a line).  The release
                 * still emits exactly one Esc from the recorded kind. */
                kv_cancel();
                vim_move_layer_or_defer(vim_layer_for_mode(KV_MODE_NORMAL));
            }
            break;
        case KV_MODE_INSERT:
        default:
            s_esc_kind = ESC_KIND_INSERT;
            s_esc_grace_at_press =
                (s_esc_grace != 0 &&
                 !vim_timer_elapsed32(s_esc_grace, VIM_ESC_GRACE_MS));
            break;
    }
    return 1;
}

/* ------------------------------------------------------------------------- */
/* mode-entry layer keys: TO(g)/TO(d)/TO(c)/TO(y)/TO(g_visual)...             */
/* ------------------------------------------------------------------------- */
static bool is_to(uint16_t keycode, uint8_t layer) {
    return layer != 0xFF && keycode == TO(layer);
}

/* Returns 0 = not ours, 2 = fed to the engine but QMK must still switch. */
static int mode_entry_process(uint16_t keycode, keyrecord_t *record) {
    if (!record->event.pressed || !s_cfg) return 0;
    /* Review R-01 / N-D3: a held Alt/GUI (physical or the synthetic mouse
     * entry modifier) is a host shortcut, never a vim mode-entry key.  NORMAL
     * maps c/d/y/g to TO(op) codes, so this guard must run before the TO()
     * dispatch; alt_gui_passthrough() then sends the BASE key further down the
     * pipeline.  Ctrl is left to its dedicated layer 19 so the TO() feed path
     * is unchanged. */
    if (vim_glue_mods() & (MOD_BIT(KC_LALT) | MOD_BIT(KC_RALT) |
                           MOD_BIT(KC_LGUI) | MOD_BIT(KC_RGUI))) {
        return 0;
    }
    const kv_mode_t m = kv_get_mode();

    if (m == KV_MODE_NORMAL && layer_state_cmp(layer_state, cfg_layer(s_cfg->normal_layer, 16))) {
        if (is_to(keycode, s_cfg->g_normal))        { kv_kbd(KV_G); return 2; }
        if (is_to(keycode, s_cfg->delete_op_layer)) { kv_kbd(KV_D); return 2; }
        if (is_to(keycode, s_cfg->change_op_layer)) { kv_kbd(KV_C); return 2; }
        if (is_to(keycode, s_cfg->yank_op_layer))   { kv_kbd(KV_Y); return 2; }
    }

    if (m == KV_MODE_VISUAL && layer_state_cmp(layer_state, cfg_layer(s_cfg->visual_layer, 25))) {
        if (is_to(keycode, s_cfg->g_visual))          { kv_kbd(KV_G);   return 2; }
        if (is_to(keycode, s_cfg->visual_line_layer)) { kv_kbd(KV_C_V); return 2; }
    }

    if (m == KV_MODE_VISUAL_LINE &&
        layer_state_cmp(layer_state, cfg_layer(s_cfg->visual_line_layer, 28))) {
        if (is_to(keycode, s_cfg->g_vline))      { kv_kbd(KV_G); return 2; }
        if (is_to(keycode, s_cfg->visual_layer)) { kv_kbd(KV_V); return 2; }
    }

    return 0;
}

/* ------------------------------------------------------------------------- */
/* VIM_* layer keycodes                                                       */
/* ------------------------------------------------------------------------- */
static kv_keycode_t visual_op(kv_keycode_t normal, kv_keycode_t visual) {
    const kv_mode_t m = kv_get_mode();
    return (m == KV_MODE_VISUAL || m == KV_MODE_VISUAL_LINE) ? visual : normal;
}

/* Returns true when the keycode is ours (and consumes it). */
static bool custom_process(uint16_t keycode, keyrecord_t *record) {
    (void)record;
    const kv_mode_t before = kv_get_mode();
    kv_keycode_t    eng    = 0;
    bool            have   = true;

    switch (keycode) {
        /* single-key commands */
        case VIM_I: eng = KV_I; break;
        case VIM_A: eng = KV_A; break;
        case VIM_O: eng = KV_O; break;
        case VIM_P: eng = KV_P; break;
        case VIM_U: eng = KV_U; break;
        case VIM_S: eng = KV_S; break;
        case VIM_W: eng = KV_W; break;
        case VIM_B: eng = KV_B; break;
        case VIM_E: eng = KV_E; break;
        case VIM_X: eng = KV_X; break;
        case VIM_D: eng = KV_D; break;
        case VIM_C: eng = KV_C; break;
        case VIM_Y: eng = KV_Y; break;
        case VIM_V: eng = KV_V; break;

        case VIM_1: eng = KV_1; break;
        case VIM_2: eng = KV_2; break;
        case VIM_3: eng = KV_3; break;
        case VIM_4: eng = KV_4; break;
        case VIM_5: eng = KV_5; break;
        case VIM_6: eng = KV_6; break;
        case VIM_7: eng = KV_7; break;
        case VIM_8: eng = KV_8; break;
        case VIM_9: eng = KV_9; break;
        case VIM_0: eng = KV_0; break;

        /* shift-layer uppercase commands (mode decides D vs d-selection) */
        case VIM_D_UPPER: eng = KV_C_D; break;
        case VIM_C_UPPER: eng = KV_C_C; break;
        case VIM_Y_UPPER: eng = visual_op(KV_C_Y, KV_Y); break;
        case VIM_S_UPPER: eng = KV_C_S; break;
        case VIM_W_UPPER: eng = KV_C_W; break;
        case VIM_B_UPPER: eng = KV_C_B; break;
        case VIM_E_UPPER: eng = KV_C_E; break;
        case VIM_J_UPPER: eng = KV_C_J; break;
        case VIM_G_UPPER: eng = KV_C_G; break;
        case VIM_P_UPPER: eng = KV_C_P; break;
        case VIM_I_UPPER: eng = KV_C_I; break;
        case VIM_A_UPPER: eng = KV_C_A; break;
        case VIM_O_UPPER: eng = KV_C_O; break;
        case VIM_X_UPPER: eng = KV_C_X; break;
        case VIM_DOLLAR:  eng = KV_C_DLR; break;
        case VIM_CARET:   eng = KV_C_CARET; break;

        /* prefix layers */
        case VIM_GG: case VIM_VIS_GG: case VIM_VLINE_GG:
            eng = KV_G;
            break;

        /* operators */
        case VIM_OP_DD: eng = KV_D; break;
        case VIM_OP_DW: eng = KV_W; break;
        case VIM_OP_DB: eng = KV_B; break;
        case VIM_OP_DE: eng = KV_E; break;
        case VIM_OP_DJ: eng = KV_J; break;
        case VIM_OP_DK: eng = KV_K; break;
        case VIM_OP_DL: eng = KV_L; break;
        case VIM_OP_D0: eng = KV_0; break;
        case VIM_OP_DDOL:
            if (!is_shift_held()) return true; /* d4 without Shift: swallow */
            eng = KV_C_DLR;
            break;
        case VIM_OP_DG_OR_GG:
            eng = is_shift_held() ? KV_C_G : KV_G;
            break;

        case VIM_OP_CC: eng = KV_C; break;
        case VIM_OP_CW: eng = KV_W; break;
        case VIM_OP_CB: eng = KV_B; break;
        case VIM_OP_CE: eng = KV_E; break;
        case VIM_OP_CJ: eng = KV_J; break;
        case VIM_OP_CK: eng = KV_K; break;
        case VIM_OP_CL: eng = KV_L; break;
        case VIM_OP_C0: eng = KV_0; break;
        case VIM_OP_CDOL:
            if (!is_shift_held()) return true;
            eng = KV_C_DLR;
            break;
        case VIM_OP_CG_OR_GG:
            eng = is_shift_held() ? KV_C_G : KV_G;
            break;

        case VIM_OP_YY: eng = KV_Y; break;
        case VIM_OP_YW: eng = KV_W; break;
        case VIM_OP_YB: eng = KV_B; break;
        case VIM_OP_YE: eng = KV_E; break;
        case VIM_OP_YJ: eng = KV_J; break;
        case VIM_OP_YK: eng = KV_K; break;
        case VIM_OP_YL: eng = KV_L; break;
        case VIM_OP_Y0: eng = KV_0; break;
        case VIM_OP_YDOL:
            if (!is_shift_held()) return true;
            eng = KV_C_DLR;
            break;
        case VIM_OP_YG_OR_GG:
            eng = is_shift_held() ? KV_C_G : KV_G;
            break;

        /* indent */
        case VIM_OP_GT: eng = KV_C_GT; break;
        case VIM_OP_LT: eng = KV_C_LT; break;
        case VIM_OP_IND_W: eng = KV_W; break;
        case VIM_OP_IND_B: eng = KV_B; break;
        case VIM_OP_IND_E: eng = KV_E; break;
        case VIM_OP_IND_J: eng = KV_J; break;
        case VIM_OP_IND_K: eng = KV_K; break;

        /* visual */
        case VIM_VIS_H: eng = KV_H; break;
        case VIM_VIS_J: eng = KV_J; break;
        case VIM_VIS_K: eng = KV_K; break;
        case VIM_VIS_L: eng = KV_L; break;
        case VIM_VIS_W: eng = KV_W; break;
        case VIM_VIS_B: eng = KV_B; break;
        case VIM_VIS_E: eng = KV_E; break;
        case VIM_VIS_0: eng = KV_0; break;
        case VIM_VIS_CARET: eng = KV_C_CARET; break;
        case VIM_VIS_DOL:   eng = KV_C_DLR; break;
        case VIM_VIS_D: eng = KV_D; break;
        case VIM_VIS_X: eng = KV_X; break;
        case VIM_VIS_Y: eng = KV_Y; break;
        case VIM_VIS_C: eng = KV_C; break;
        case VIM_VIS_S: eng = KV_S; break;
        case VIM_VIS_P: eng = KV_P; break;
        case VIM_VIS_G: eng = KV_C_G; break;

        /* Ctrl+F / Ctrl+b: host page keys with the physical Ctrl stripped.
         * Review N-F2: consuming the pending count is required because these
         * bypass kv_kbd(); otherwise `3<C-f>j` moves three times. */
        case VIM_CTRL_F:
            direct_key_consume_count();
            send_plain_tap(KC_PGDN);
            return true;
        case VIM_CTRL_B:
            direct_key_consume_count();
            send_plain_tap(KC_PGUP);
            return true;

        /* entry keys that change the QMK layer themselves */
        case VIM_VLINE:
            kv_kbd(KV_C_V);
            layer_move(vim_layer_for_mode(KV_MODE_VISUAL_LINE));
            return true;
        case VIM_INDENT_GT:
            kv_kbd(KV_C_GT);
            layer_move(cfg_layer(s_cfg->indent_layer, 24));
            return true;
        case VIM_INDENT_LT:
            kv_kbd(KV_C_LT);
            layer_move(cfg_layer(s_cfg->indent_layer, 24));
            return true;

        /* Review N-F2: these are direct host taps, not engine commands; the
         * pending count must be consumed or `3-`/`3/` leaks into the next
         * command (3- i -> 3i). */
        case VIM_DOWN_HOME:
            direct_key_consume_count();
            send_plain_tap(KC_DOWN);
            send_plain_tap(KC_HOME);
            return true;
        case VIMK_UP_HOME:
            direct_key_consume_count();
            send_plain_tap(KC_UP);
            send_plain_tap(KC_HOME);
            return true;
        case VIMK_FIND:
            direct_key_consume_count();
            send_plain_tap(LCTL(KC_F));
            return true;

        default:
            have = false;
            break;
    }

    if (!have) return false;

    kv_kbd(eng);
    const kv_mode_t after = kv_get_mode();
    /* A pending prefix (dgg / ygg / cgg) keeps its operator layer alive until
     * the second g arrives; everything else returns to its mode layer. */
    if (!kv_pending() && (after != before || vim_transient_active())) {
        layer_move(vim_layer_for_mode(after));
    }
    return true;
}

/* ------------------------------------------------------------------------- */
/* Re-identify a VIM_PASSTHRU key in its origin mode                           */
/* ------------------------------------------------------------------------- */
static uint8_t transient_origin_layer(void) {
    if (!s_cfg) return 0;
    if (s_cfg->g_visual != 0xFF && layer_state_cmp(layer_state, s_cfg->g_visual))
        return cfg_layer(s_cfg->visual_layer, 25);
    if (s_cfg->g_vline != 0xFF && layer_state_cmp(layer_state, s_cfg->g_vline))
        return cfg_layer(s_cfg->visual_line_layer, 28);
    return cfg_layer(s_cfg->normal_layer, 16);
}

static void apply_layer_key(uint16_t kc, bool pressed) {
    if (IS_QK_TO(kc)) {
        if (pressed) layer_move((uint8_t)(kc & 0x1F));
        return;
    }
    if (IS_QK_MOMENTARY(kc) || IS_QK_ONE_SHOT_LAYER(kc)) {
        if (pressed) layer_on((uint8_t)(kc & 0x1F));
        else         layer_off((uint8_t)(kc & 0x1F));
        return;
    }
    if (IS_QK_DEF_LAYER(kc)) {
        if (pressed) default_layer_state = (layer_state_t)1u << (kc & 0x1F);
        return;
    }
    if (IS_QK_TOGGLE_LAYER(kc)) {
        if (pressed) layer_state ^= (layer_state_t)1u << (kc & 0x1F);
        return;
    }
    if (IS_QK_LAYER_MOD(kc)) {
        const uint8_t layer = (uint8_t)((kc >> 5) & 0x0F);
        const uint8_t mods  = (uint8_t)(kc & 0x1F);
        if (pressed) { layer_on(layer); register_mods(mods); }
        else         { layer_off(layer); unregister_mods(mods); }
        return;
    }
    if (IS_QK_LAYER_TAP(kc)) {
        const uint8_t layer = (uint8_t)((kc >> 8) & 0x0F);
        if (pressed) layer_on(layer);
        else         layer_off(layer);
        return;
    }
    if (IS_QK_LAYER_TAP_TOGGLE(kc)) {
        if (pressed) layer_on((uint8_t)(kc & 0x1F));
        else         layer_off((uint8_t)(kc & 0x1F));
    }
}

/* True when the top vim layer is one of the operator/indent transient layers
 * whose non-target keys are VIM_PASSTHRU.  A physical arrow there is a command
 * target (`d→` == `dl`), which must be normalized before the pending state is
 * cleared.  The g-prefix layers are deliberately excluded: `g→` is not a
 * motion and keeps the legacy cancel/re-parse behaviour. */
static bool operator_layer_active(void) {
    if (!s_cfg) return false;
    const uint8_t ls[] = {
        s_cfg->delete_op_layer, s_cfg->change_op_layer,
        s_cfg->yank_op_layer, s_cfg->indent_layer,
    };
    for (unsigned i = 0; i < sizeof(ls) / sizeof(ls[0]); i++) {
        if (ls[i] != 0xFF && layer_state_cmp(layer_state, ls[i])) return true;
    }
    return false;
}

static bool is_arrow_kc(uint16_t kc) {
    return kc == KC_LEFT || kc == KC_RGHT || kc == KC_UP || kc == KC_DOWN;
}

/* Re-parse a physical key in `origin` (strict clear, README §2.0.1). */
static bool reidentify_at(uint8_t origin, keyrecord_t *record) {
    const keypos_t key = record->event.key;
    uint16_t kc = keymap_key_to_keycode(origin, key);
    if (kc == KC_TRNS) kc = keymap_key_to_keycode(cfg_base_layer(), key);
    if (kc == KC_TRNS) kc = KC_NO;

    /* README §4.5 / TR-2.10a-14/16 / TR-3.1-08 / TR-3.3.3-07 / TR-4.5-07:
     * in an operator/indent layer a physical arrow acts as the equivalent vim
     * motion (`d→` == `dl`), not as a bare cursor move.  Sample the pending
     * state BEFORE the strict clear: the old order ran kv_cancel() first, so
     * `kv_pending()` was always false and the normalization branch was dead
     * code (review T5 / probe X1). */
    const bool op_pending = operator_layer_active() && kv_pending();

    /* Leave the abandoned transient layer (strict clear, README §2.0.1). */
    layer_move(origin);

    /* TR-4.5-06 / NM-05: a physical arrow with Ctrl is a host chord, not a
     * motion target.  Cancel the operator but pass the arrow through with the
     * physical Ctrl still held (`d + Ctrl+Right` used to emit a bare Right).
     * Alt/GUI never reach this point: alt_gui_passthrough() handles them. */
    if (op_pending && is_ctrl_held() && is_arrow_kc(kc)) {
        kv_cancel();
        vim_tap_now(kc);
        vim_glue_swallow(key);
        return true;
    }

    if (kc == KC_NO) {
        kv_cancel();
        return true;
    }

    if (op_pending) {
        const kv_keycode_t v = kv_normalize(kc);
        if (v == KV_H || v == KV_J || v == KV_K || v == KV_L || v == KV_X) {
            /* Feed the ORIGINAL QMK keycode (KC_DOWN / KC_DEL), not the
             * normalized KV_J / KV_X.  final8 / review-final7-3 P2-A: the
             * physical-Shift decision in vim_glue_engine() runs BEFORE
             * kv_normalize() and is keyed on the raw arrow / KC_DEL code.
             * Passing KV_J / KV_X made a physical Shift+Down look like a
             * shifted letter again, so it re-folded Shift into KV_C_J
             * (T_JOIN -> `J`, silently joining lines) and KV_C_X (T_XUP ->
             * `X`/Backspace) in the operator and indent states.  The engine
             * normalizes at its own entry, so the motion is unchanged; the
             * raw code is exactly what tells the glue "physical direction".
             * `d + Shift+J` / `d + Shift+Right` are unaffected: those are
             * layer-mapped VIM_OP_* codes, not this re-identify path. */
            const kv_mode_t before = kv_get_mode();
            if (!vim_pipeline_process(kc, record, s_cfg)) {
                /* `c→` ends in INSERT: follow the mode layer. */
                if (!kv_pending() && kv_get_mode() != before) {
                    layer_move(vim_layer_for_mode(kv_get_mode()));
                }
                return true;
            }
            /* Not consumed (e.g. a Ctrl/Alt/GUI host chord): fall through to
             * the legacy re-parse; kv_cancel() below is idempotent. */
        }
    }

    kv_cancel();

    if (is_basic_or_consumer(kc)) {
        /* TR-4.5-06: keep a physical Ctrl on a direction arrow; send_plain_tap()
         * masks every physical modifier, which would turn `g + Ctrl+Right`
         * into a bare Right. */
        if (is_arrow_kc(kc) && is_ctrl_held()) vim_tap_now(kc);
        else                                   send_plain_tap(kc);
        vim_glue_swallow(key);
        return true;
    }

    if (vim_is_layer_key(kc)) {
        const int me = mode_entry_process(kc, record);
        if (me == 0 && is_alt_gui_held()) {
            /* Review N-F-01: mode_entry_process() refused the TO()/MO() entry
             * because an Alt/GUI host chord is held.  Applying the layer key
             * anyway would still switch layers and swallow the chord, so send
             * the BASE key instead.  (Layer-move + kv_cancel already ran at
             * the top of this function: strict clear.) */
            const uint16_t base =
                keymap_key_to_keycode(cfg_base_layer(), key);
            if (base != KC_NO && base != KC_TRNS && base < 0x100 &&
                !vim_is_layer_key(base) && !IS_MODIFIER_KEYCODE(base)) {
                vim_tap_now(base);
            }
            return true;
        }
        apply_layer_key(kc, true);
        fn_push(s_reid_stack, &s_reid_n, REID_STACK, key, kc, FN_KIND_LAYER, origin);
        return true;
    }

    const bool keep = vim_pipeline_process(kc, record, s_cfg);
    if (keep) {
        dispatch_custom(kc, record, true, origin);
        fn_push(s_reid_stack, &s_reid_n, REID_STACK, key, kc, FN_KIND_CUSTOM, origin);
    }
    return true;
}

static bool reidentify_process(uint16_t keycode, keyrecord_t *record) {
    if (keycode != VIM_PASSTHRU || !record->event.pressed || !s_cfg) return false;
    return reidentify_at(transient_origin_layer(), record);
}

/* ------------------------------------------------------------------------- */
/* Alt/GUI pass-through in every vim mode                                     */
/* ------------------------------------------------------------------------- */
static bool is_alt_gui_held(void) {
    return (vim_glue_mods() & (MOD_BIT(KC_LALT) | MOD_BIT(KC_RALT) |
                               MOD_BIT(KC_LGUI) | MOD_BIT(KC_RGUI))) != 0;
}

/* final10 / P1: the NORMAL_SHIFT overlay (17/18) is applied by
 * vim_keymap_common_task() after the whole matrix scan.  QMK processes the
 * changed keys row by row, so a Shift press/release in the same scan as a
 * NORMAL key is one event late:
 *   - releasing Shift together with the first `d` leaves the SHIFT layer open
 *     while d is resolved -> VIM_D_UPPER (`D`, delete-to-eol) instead of
 *     TO(21) (`dd` prefix): dd silently stops deleting lines;
 *   - pressing Shift together with a letter resolves through NORMAL and runs
 *     the lowercase command instead of the uppercase one.
 * Resolve the key from the layer selected by the PHYSICAL Shift state while
 * in NORMAL on the mode layer.  In the sequential path the raw state and the
 * overlay agree, so this is a no-op.  Host harnesses that do not model the
 * physical matrix keep the old behaviour (vim_raw_matrix_modeled()).  A
 * Ctrl/Alt/GUI chord is left untouched: its keycode comes from the overlay
 * layer (19) or the Alt/GUI guard and must not be re-parsed as a vim key. */
static uint16_t normal_shift_resolve(uint16_t keycode, keyrecord_t *record) {
    if (!s_cfg || !record->event.pressed) return keycode;
    if (!vim_raw_matrix_modeled()) return keycode;
    if (kv_get_mode() != KV_MODE_NORMAL) return keycode;
    if (vim_fn_active()) return keycode;
    const uint8_t normal = cfg_layer(s_cfg->normal_layer, 16);
    if (!layer_state_cmp(layer_state, normal)) return keycode;
    if (vim_transient_active()) return keycode;

    const uint8_t raw = raw_mod_mask_all();
    if (raw & VIM_HOST_MOD_MASK) return keycode; /* Ctrl/Alt/GUI host chord */
    const bool lsft = (raw & MOD_BIT(KC_LSFT)) != 0;
    const bool rsft = (raw & MOD_BIT(KC_RSFT)) != 0;
    const uint8_t target =
        lsft ? cfg_layer(s_cfg->normal_shift_l_layer, 17)
        : rsft ? cfg_layer(s_cfg->normal_shift_r_layer, 18)
               : normal;
    uint16_t resolved = keymap_key_to_keycode(target, record->event.key);
    if (resolved == KC_TRNS && target != normal)
        resolved = keymap_key_to_keycode(normal, record->event.key);
    /* KC_TRNS = the position falls through to BASE; QMK already resolved the
     * BASE code, so keep it.  KC_NO is a real swallow in the vim layer. */
    if (resolved == KC_TRNS || resolved == keycode) return keycode;
    return resolved;
}

/* README §2.1: a held Alt/GUI turns the next key into a host shortcut.  The
 * guard must run before the VIM_* / TO() dispatch: without it a VISUAL
 * "Cmd+C" becomes the vim change operator (Ctrl+X, selection destroyed) and
 * a NORMAL "3 Cmd+C" enters C_OP instead of sending GUI+C (review N-F-01).
 *
 * Operator/prefix layers keep their motions (H45: d + Alt + w still means
 * dw); only VIM_PASSTHRU -- the key the layer deliberately delegates -- is a
 * host chord there.  VISUAL/VLINE accept every chord, because every letter
 * is destructive there. */
static bool alt_gui_passthrough(uint16_t keycode, keyrecord_t *record) {
    if (!s_cfg || !record->event.pressed) return false;
    if (!kv_vim_enabled()) return false;
    if (!is_alt_gui_held()) return false;

    const kv_mode_t mode = kv_get_mode();
    const bool visual = (mode == KV_MODE_VISUAL || mode == KV_MODE_VISUAL_LINE);
    if (!visual) {
        if (mode != KV_MODE_NORMAL) return false;
        if (vim_transient_active() && keycode != VIM_PASSTHRU) return false;
    }

    const uint16_t base = keymap_key_to_keycode(cfg_base_layer(),
                                                record->event.key);
    if (base == KC_NO || base == KC_TRNS) return false;
    if (vim_is_layer_key(base) || IS_MODIFIER_KEYCODE(base)) return false;
    if (base >= 0x100) return false;

    /* Abandon any incomplete count/operator/prefix and leave its transient
     * layer first; VISUAL/VLINE keep their mode (and selection). */
    if (kv_pending() || kv_visual_count_pending()) kv_visual_cancel();
    if (vim_transient_active()) layer_move(vim_layer_for_mode(mode));

    vim_tap_now(base); /* preserve the physical/synthetic Alt/GUI chord */
    return true;
}

/* ------------------------------------------------------------------------- */
/* lifecycle                                                                  */
/* ------------------------------------------------------------------------- */
/* README §4.5a public API keepalive (review R-06).  The firmware has no
 * callers of these entry points yet, so -ffunction-sections -Wl,--gc-sections
 * would garbage-collect them from the final ELF.  This referenced table (the
 * init function stores its address through a volatile pointer) makes the
 * linker keep every function. */
typedef struct {
    void (*key)(uint16_t);
    void (*key_n)(uint16_t, uint8_t);
    void (*chord)(uint16_t, uint16_t);
    void (*seq)(const uint16_t *, uint8_t);
    void (*mod_on)(uint16_t);
    void (*mod_off)(uint16_t);
    void (*clear_mods)(void);
    void (*restore_mods)(void);
} vim_emit_api_t;

__attribute__((used)) static const vim_emit_api_t g_vim_emit_api = {
    vim_emit_key,  vim_emit_key_n,     vim_emit_chord, vim_emit_seq,
    vim_emit_mod_on, vim_emit_mod_off, vim_emit_clear_mods,
    vim_emit_restore_mods,
};
static const vim_emit_api_t *volatile s_vim_emit_api_ref;

void vim_keymap_common_init(void) {
    s_cfg             = NULL;
    s_last_mode       = KV_MODE_INSERT;
    s_redispatch      = false;
    s_esc_consumed      = false;
    s_esc_pressed       = false;
    s_esc_kind          = ESC_KIND_NONE;
    s_esc_mode          = KV_MODE_INSERT;
    s_esc_grace_at_press = false;
    s_esc_vim_lost      = false;
    s_esc_press_at      = 0;
    s_esc_pos_valid     = false;
    s_esc_grace         = 0;
    s_esc_freeze        = false;
    s_defer_layer_valid = false;
    s_defer_layer       = 0;
    s_fn_n            = 0;
    s_reid_n          = 0;
    s_rs_n            = 0;
    s_mouse_down        = false;
    s_mouse_mod_sent    = false;
    s_mouse_passthrough = false;
    s_mouse_at        = 0;
    s_mouse_ret_layer = 0;
    s_mouse_ret_mode  = KV_MODE_INSERT;
    s_toggle_pending  = false;
    s_mouse_held_n    = 0;
    s_mouse_wheel_n   = 0;
    /* The volatile store is a real relocation: it keeps the §4.5a API table
     * (and thus all eight functions) alive in the linked image.  Do not
     * "optimise" it away (review R-06). */
    s_vim_emit_api_ref = &g_vim_emit_api;
    vim_glue_init();
}

void vim_keymap_common_task(uint32_t now_ms) {
    const uint32_t now = now_ms ? now_ms : timer_read32();

    if (s_cfg) {
        /* Fn+Caps while Fn was held: the layer move is deferred to Fn release
         * (README §1.2 / §2.0.1). */
        if (s_toggle_pending && !vim_fn_active()) {
            s_toggle_pending = false;
            layer_move(vim_layer_for_mode(KV_MODE_INSERT));
        }
        /* E2: an Esc release that happened while Fn was held deferred its
         * layer move; apply it as soon as Fn is released. */
        if (s_defer_layer_valid && !vim_fn_active()) {
            s_defer_layer_valid = false;
            /* R69 defensive guard: a toggle clears the flag above, but never
             * move back to a vim layer while vim is disabled. */
            if (kv_vim_enabled()) layer_move(s_defer_layer);
        }
        if (s_mouse_down && !s_mouse_mod_sent &&
            timer_elapsed32(s_mouse_at) >= (uint32_t)s_cfg->hold_ms) {
            mouse_mod_apply(true);
            s_mouse_mod_sent = true;
        }
        if (s_esc_grace && kv_get_mode() != KV_MODE_INSERT) s_esc_grace = 0;
        update_overlay_layers();
        sync_mode_layers();
    }
    vim_glue_task(now);
}

/* ------------------------------------------------------------------------- */
/* entry point                                                                */
/* ------------------------------------------------------------------------- */
/* U-24: the keymap forces Mac semantics for every original factory shortcut.
 * MAC_PRTA is the only factory key whose behaviour branches on
 * dev_info.sys_sw_state; the keyboard layer overrides this weak hook with a
 * strong definition that always sends the Mac chord (GUI+Shift+4), so a
 * physical Win switch cannot route it to GUI+Shift+S.  The default is a
 * no-op for keyboards/harnesses that do not have that factory key. */
__attribute__((weak)) bool vim_factory_mac_key(uint16_t keycode,
                                               keyrecord_t *record) {
    (void)keycode;
    (void)record;
    return false;
}

bool vim_pipeline_process(uint16_t keycode, keyrecord_t *record,
                          const vim_cfg_t *cfg) {
    if (s_redispatch) return true; /* recursion guard: QMK handles it natively */
    if (!cfg) return true;
    s_cfg = cfg;

    /* Every event updates the physical modifier shadow before any decision. */
    vim_glue_mod_update(keycode, record->event.pressed);

    /* Factory Mac shortcut override (U-24) must run in every mode.  Review
     * N-F2: it is a keyboard-level direct tap (MAC_PRTA), so any pending count
     * belongs to a completed command and must not leak forward. */
    if (vim_factory_mac_key(keycode, record)) {
        if (record->event.pressed) direct_key_consume_count();
        return false;
    }

    const bool pressed = record->event.pressed;

    /* README §4.2 / review T2: a release whose press was swallowed is found
     * by PHYSICAL POSITION before any code path that depends on the current
     * layer/mode.  NORMAL's direct-mapped return-true path used to bypass the
     * old engine-level keycode lookup, leaking an orphan release and keeping
     * the keycode entry alive (the next Insert arrow then stuck).  Doing the
     * lookup here covers every swallow path uniformly. */
    if (!pressed && vim_glue_pair_take(record->event.key)) return false;

    if (!pressed) {
        /* E18 / TR-1.1-11: the swallowed Esc press must be resolved before
         * mouse_mode_process() and every other release path.  While MOUSE is
         * active it returned 2 for non-mouse keys, so the Esc release became
         * an orphan empty report and the press snapshot was lost.  The
         * helper matches by physical position, so it is safe in every mode. */
        if (esc_release_process(keycode, record) == 1) return false;

        /* Fn-dispatched key: swallow / forward its release. */
        fn_entry_t e;
        if (fn_take(s_fn_stack, &s_fn_n, record->event.key, &e)) {
            if (e.kind == FN_KIND_LAYER) {
                apply_layer_key(e.kc, false);
            } else if (e.kind == FN_KIND_CUSTOM) {
                fn_redispatch_key(e.kc, record, false, e.layer);
            }
            return false;
        }
        if (fn_take(s_reid_stack, &s_reid_n, record->event.key, &e)) {
            if (e.kind == FN_KIND_LAYER) {
                apply_layer_key(e.kc, false);
            } else if (e.kind == FN_KIND_CUSTOM) {
                dispatch_custom(e.kc, record, false, e.layer);
            }
            return false;
        }
        for (uint8_t i = 0; i < s_rs_n; i++) {
            if (s_rs_pos[i].row == record->event.key.row &&
                s_rs_pos[i].col == record->event.key.col) {
                s_rs_pos[i] = s_rs_pos[--s_rs_n];
                return false;
            }
        }
        if (mouse_trigger_process(keycode, record)) return false;

        const int mr = mouse_mode_process(keycode, record);
        if (mr == 1) return false;
        if (mr == 2) return true;

        /* Every VIM_* code is consumed on release. */
        if (IS_VIM_KEYCODE(keycode)) return false;

        /* Ordinary key release. */
    } else {
        /* NEW-08: a buffered Ctrl+digit must be disambiguated before any
         * handler can consume this press — either it becomes the vim count
         * (next key is a motion) or the host chord is replayed first (every
         * other key).  Ordering matters: `Ctrl+3` followed by `Ctrl+C` must
         * reach the host as two chords in that order. */
        if (vim_glue_ctrl_count_pre(keycode, record)) return false;

        /* E22: while Esc is held in VISUAL/VLINE, swallow every key that could
         * cut/yank/replace the frozen selection.  Modifiers, layer keys, the
         * mouse trigger and all Fn-layer keys stay live; the swallowed press
         * is paired by physical position so its release is also swallowed
         * (zero frames, no empty report). */
        if (s_esc_freeze && keycode != VIM_ESC && keycode != KC_ESC &&
            !IS_MODIFIER_KEYCODE(keycode) && !vim_is_layer_key(keycode) &&
            (!s_cfg || s_cfg->trigger_kc == 0 || keycode != s_cfg->trigger_kc) &&
            keycode != VIM_TOGGLE && !vim_fn_active()) {
            vim_glue_swallow(record->event.key);
            return false;
        }

        /* Fn has the highest priority: resolve by physical position. */
        const int fn = fn_reparse_process(keycode, record);
        if (fn == 1) return false;
        if (fn == 2) return true;

        /* Right Shift + digit -> F row, in every *vim-enabled* mode.  README
         * §2.9's vim-off contract is explicit: both Shifts are plain
         * modifiers, so RShift+1 must stay a shifted '1' (review N-D4).
         * Review N-F2: this host tap completes a vim command; consume the
         * pending count (`3 RShift+1 j` used to move three times). */
        if (kv_vim_enabled() && (vim_glue_mods() & MOD_BIT(KC_RSFT))) {
            const uint16_t fk = rshift_f_key(record->event.key);
            if (fk) {
                direct_key_consume_count();
                send_plain_tap(fk);
                if (s_rs_n < RS_STACK) s_rs_pos[s_rs_n++] = record->event.key;
                return false;
            }
        }

        if (keycode == VIM_TOGGLE) {
            toggle_vim();
            return false;
        }

        if (mouse_trigger_process(keycode, record)) return false;

        const int mr = mouse_mode_process(keycode, record);
        if (mr == 1) return false;
        if (mr == 2) return true;

        const int er = esc_press_process(keycode, record);
        if (er == 1) return false;
        if (er == 2) return true;

        /* final10 / P1: the SHIFT overlay (17/18) is one matrix scan late.
         * Re-resolve the key from the PHYSICAL Shift state so a Shift press or
         * release in the same scan as `d` cannot turn the `dd` prefix into `D`
         * (see normal_shift_resolve()). */
        keycode = normal_shift_resolve(keycode, record);

        /* Alt/GUI host chords win over every vim command and over TO()/MO()
         * mode-entry keys (review N-F-01).  Must precede mode_entry_process()
         * and reidentify_process(): both can otherwise switch layers. */
        if (alt_gui_passthrough(keycode, record)) return false;

        const int me = mode_entry_process(keycode, record);
        if (me == 1) return false;
        if (me == 2) return true;

        if (reidentify_process(keycode, record)) return false;

        /* P2-R (final7) / P2-B (final8): same-scan race between the modifier
         * overlay and a Shift+<key>.  The overlay is applied by the periodic
         * task after the scan, and QMK processes J's row before the
         * bottom-row Ctrl/Alt/GUI, so in a single scan the key still resolves
         * through NORMAL_SHIFT (17/18) to a VIM_*_UPPER command (or KC_NO)
         * even though the modifier is physically down.  A held Ctrl/Alt/GUI
         * means the host chord (V17 / N-F-01), never the vim command: without
         * this guard `3 + Ctrl/Alt/GUI + Shift + J` (same scan) executed `3J`
         * and silently joined three lines.  Send the key with the physical
         * chord, exactly like the sequential path. */
        if (kv_get_mode() == KV_MODE_NORMAL && !vim_transient_active() &&
            layer_state_cmp(layer_state, cfg_layer(s_cfg->normal_layer, 16)) &&
            (keycode == KC_NO || normal_shift_command(keycode))) {
            const uint8_t mods =
                (uint8_t)((vim_glue_mods() & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL))) |
                          raw_host_mod_mask());
            if (mods) {
                const bool ctrl =
                    (mods & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL))) != 0;
                const bool alt_gui =
                    (mods & (MOD_BIT(KC_LALT) | MOD_BIT(KC_RALT) |
                             MOD_BIT(KC_LGUI) | MOD_BIT(KC_RGUI))) != 0;
                /* P3-A (review-final7-3): the sequential path resolves the
                 * key through the NORMAL_CTRL overlay (19).  That layer is not
                 * just "BASE with Ctrl": F/B map to the vim page commands
                 * VIM_CTRL_F/B (PgDn/PgUp).  Reuse the same mapping here, or
                 * the same-scan timing sends a host Ctrl+Shift+F while the
                 * sequential path pages down.  Alt/GUI keep the host chord
                 * (N-F-01), so the vim page command only applies to a pure
                 * Ctrl chord. */
                const uint16_t ctrl_kc = keymap_key_to_keycode(
                    cfg_layer(s_cfg->normal_ctrl_layer, 19), record->event.key);
                if (ctrl && !alt_gui &&
                    (ctrl_kc == VIM_CTRL_F || ctrl_kc == VIM_CTRL_B)) {
                    if (kv_pending() || kv_visual_count_pending()) {
                        kv_visual_cancel();
                    }
                    (void)custom_process(ctrl_kc, record);
                    vim_glue_swallow(record->event.key);
                    return false;
                }
                const uint16_t base = keymap_key_to_keycode(
                    cfg_base_layer(), record->event.key);
                if (base != KC_NO && base != KC_TRNS && base < 0x100 &&
                    !vim_is_layer_key(base) && !IS_MODIFIER_KEYCODE(base)) {
                    const uint8_t saved = get_mods();
                    const uint8_t add   = (uint8_t)(mods & (uint8_t)~saved);
                    if (kv_pending() || kv_visual_count_pending()) {
                        kv_visual_cancel();
                    }
                    /* The raw modifier event may be later in this same scan,
                     * so QMK has not registered it yet.  Assert the missing
                     * modifier for this chord: the later physical press
                     * re-adds the same MOD_BIT (the modifier state is a
                     * bitmask, so idempotent) and its release still clears
                     * it. */
                    if (add) add_mods(add);
                    vim_tap_now(base);
                    if (add) del_mods(add);
                    vim_glue_swallow(record->event.key);
                    return false;
                }
            }
        }

        if (IS_VIM_KEYCODE(keycode)) {
            if (custom_process(keycode, record)) return false;
            return true;
        }

        /* VISUAL/VLINE layer contract (README §2.0.0 铁律 3 / review N-D6):
         * positions written as KC_TRNS (F-row, media/consumer, factory keys)
         * fall through to BASE and must reach QMK, not be swallowed by the
         * visual state machine.  Every symbol the layer intentionally eats is
         * an explicit KC_NO, so any other non-vim code is a genuine
         * pass-through. */
        if ((kv_get_mode() == KV_MODE_VISUAL ||
             kv_get_mode() == KV_MODE_VISUAL_LINE) &&
            keycode != KC_NO && keycode != KC_TRNS) {
            return true;
        }

        if (vim_is_layer_key(keycode)) {
            const bool layer_mod = IS_QK_LAYER_MOD(keycode);
            if (!layer_mod && (kv_pending() || kv_visual_count_pending())) {
                kv_visual_cancel();
            }
            return true;
        }
    }

    /* NORMAL maps unlisted letters/symbols to KC_NO.  QMK should see a clean
     * no-op, not a leaked BASE character. */
    if (kv_vim_enabled() && kv_get_mode() == KV_MODE_NORMAL && keycode == KC_NO) {
        return false;
    }

    /* Direct-mapped arrows/Home/End/... in NORMAL: QMK owns repeat. */
    if (s_cfg && s_cfg->normal_layer != 0xFF &&
        kv_get_mode() == KV_MODE_NORMAL && !kv_pending() &&
        !kv_visual_count_pending() && vim_is_direct_mapped(keycode)) {
        return true;
    }

    return vim_glue_engine(keycode, record);
}

/* §2.1 shortcuts ABI (keyboards express shortcuts as layer mappings). */
const vim_shortcut_t vim_default_shortcuts[] = {
    {0, 0, 0, NULL},
};
