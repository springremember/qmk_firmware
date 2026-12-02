/* kv.h — public API of the vim engine (QMK-agnostic core).
 *
 * Design authority: ../vim/design.md (v4.7 关键接口).
 * The engine turns vim commands into host key sequences.  Emission is
 * synchronous (README §4.1/§4.4): there is no queue and no timer drain;
 * kv_task() stays as a no-op compatibility hook.
 */
#ifndef KV_ENGINE_H
#define KV_ENGINE_H

#include <stdint.h>
#include <stdbool.h>
#include "kv_kc.h"

typedef enum {
    KV_MODE_INSERT = 0,
    KV_MODE_NORMAL,
    KV_MODE_VISUAL,
    KV_MODE_VISUAL_LINE,
    KV_MODE_MOUSE, /* keyboard-layer mode (and any future mode >= this):
                    * the engine never parses it; kv_kbd() returns
                    * KV_PASSTHROUGH for the whole keyboard-layer range. */
} kv_mode_t;

/* Result of feeding a key-down. */
typedef enum {
    KV_CONSUMED = 0, /* the engine handled it (a vim command or a swallow) */
    KV_PASSTHROUGH,  /* not a vim keycode: the caller must emit it itself */
} kv_result_t;

/* Output callback: the engine hands each host keycode to it. */
typedef void (*kv_emit_fn)(kv_keycode_t kc);

/* Reset all state, start in INSERT with vim disabled. */
void kv_init(void);

/* Parser entry: feed a key-down.  Returns CONSUMED or PASSTHROUGH.
 * MOUSE and any keyboard-layer mode (kv_mode_t >= KV_MODE_MOUSE) always
 * returns KV_PASSTHROUGH: those modes belong to the keyboard layer. */
kv_result_t kv_kbd(kv_keycode_t kc);

/* Design §4.19.3: normalize a host keycode to its vim equivalent (KC_LEFT ->
 * KV_H, KC_DEL -> KV_X, ...).  Public because the QMK glue layer needs it at
 * the engine entry, while the engine itself must stay QMK-agnostic. */
kv_keycode_t kv_normalize(kv_keycode_t kc);

/* True if kc is a vim keycode.  Esc is not a vim keycode but the engine owns
 * it (pending cancel / Visual exit), so callers must feed it explicitly. */
bool kv_is_vim_key(kv_keycode_t kc);

/* Install the emit callback (a recorder in host tests). */
void kv_set_emit(kv_emit_fn fn);

/* Compatibility hook: emission is synchronous, so this is a no-op. */
void kv_task(uint32_t now_ms);

/* ---- query / set (added for the keyboard layer) ---- */
kv_mode_t kv_get_mode(void);        /* current mode */
bool      kv_vim_enabled(void);     /* vim master switch */
bool      kv_pending(void);         /* any pending (count/op/prefix/indent) */
bool      kv_count_only(void);      /* pending is a bare count (ST_CNT) */
void      kv_visual_reset_state(void); /* reset the VISUAL/VLINE offset model */

/* E1 regression: MOUSE is a temporary mode, but entering it must reset the
 * Visual offset model (E1 contract).  The keyboard layer snapshots the model
 * before a mouse entry and restores it when the round-trip returns to the
 * same VISUAL/VLINE mode, so `V j <mouse tap> k` emits the same frames as a
 * fresh session. */
typedef struct {
    int  vl_off;
    bool vl_up;
    bool vl_abs;
    int  v_lo;
    int  v_hi;
    bool v_end_r;
    bool v_abs;
    bool v_word_ok;
    bool v_rt1;
} kv_visual_snapshot_t;
void      kv_visual_snapshot(kv_visual_snapshot_t *out);
void      kv_visual_restore(const kv_visual_snapshot_t *in);
bool      kv_visual_count_pending(void); /* visual-mode count digits collected */
void      kv_visual_cancel(void);        /* 作废可视模式内已累积的输入（计数 + g 前缀） */
void      kv_set_mode(kv_mode_t m); /* set mode directly */
void      kv_enable(void);          /* enable vim */
void      kv_disable(void);         /* disable vim（不含 held-motion 反注册；键盘须经 set_vim_enabled 包装调 vim_glue_release_all） */
void      kv_cancel(void);          /* clear pending without emitting */

#endif /* KV_ENGINE_H */
