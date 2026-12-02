// Copyright 2026 qmk-vim-fn
// SPDX-License-Identifier: GPL-2.0-or-later
//
// vim_glue.h — QMK adapter for the QMK-agnostic qmk-vim-fn engine.
// Design authority: qmk-vim-fn/vim/design.md §4.10 (key-up / modifiers) and
// §4.12 (glue layer responsibilities).
//
// All keyboards share this file; implementations must not be copied into a
// keymap.  The header depends on the QMK API on purpose (adapter layer).

#pragma once

#include <stdint.h>
#include <stdbool.h>

#include QMK_KEYBOARD_H

#ifdef __cplusplus
extern "C" {
#endif

/* Reset the engine, install the emit callback and clear the physical modifier
 * shadow / press-release pairing table (design §4.12). */
void vim_glue_init(void);

/* Physical modifier shadow update — pipeline step 0.  Must run before any key
 * may be swallowed (myfn swallows modifiers, so get_mods() is unreliable). */
void vim_glue_mod_update(uint16_t keycode, bool pressed);

/* Read-only shadow query in QMK's 8-bit modifier mask (design §4.10). */
uint8_t vim_glue_mods(void);

/* Engine dispatch tail — pipeline step 10.  Performs the Shift-fold / CAG
 * passthrough decision, feeds kv_kbd(), records consumed presses and services
 * their releases plus the held-motion h/j/k/l exception.
 * Returns true when QMK should keep processing the key (QMK polarity:
 * true = let through, false = consumed). */
bool vim_glue_engine(uint16_t keycode, keyrecord_t *record);

/* NEW-08 (final5, delayed Ctrl-first count): a digit pressed while Ctrl is
 * held in NORMAL is held back as a *candidate* count.  If the next non-modifier
 * key is a normalized motion (arrow or h/j/k/l) the candidate becomes a real
 * vim count (TR-T4.5-06: Ctrl+3+j -> Ctrl+Down x3); on any other key, or when
 * Ctrl is released, the buffered host chord Ctrl+<digit> is replayed first.
 *
 * Call this at the top of EVERY pressed key event (before any handler that
 * might consume the key).  Returns true when the key itself was consumed
 * (another digit replaced the candidate).  When no candidate is pending it is
 * a cheap no-op. */
bool vim_glue_ctrl_count_pre(uint16_t keycode, keyrecord_t *record);

/* Flush a pending Ctrl+digit candidate as the host chord (no-op if none). */
void vim_glue_ctrl_count_flush(void);

/* Register a keyboard-layer consumed press so its release is consumed by the
 * shared pairing table (README §4.2 / design §4.10).
 *
 * The table stores the PHYSICAL position (record->event.key), never the
 * resolved keycode: the same key may resolve to different codes when the
 * layer/mode changes between press and release (review T2).  The release is
 * matched on position only. */
void vim_glue_swallow(keypos_t pos);
void vim_glue_pair_drop(keypos_t pos);

/* Consume the release of a press swallowed earlier at this physical position.
 * Returns true when an entry was found and removed.  Must run on the release
 * path before any lookup that depends on the current layer/mode. */
bool vim_glue_pair_take(keypos_t pos);

/* Compatibility no-op: keys are emitted synchronously inside the key event
 * (README §4.1/§4.4 "没有队列"). */
void vim_glue_task(uint32_t now_ms);

/* Unregister any held-motion host arrows (mode switch / disable / mouse enter,
 * design §4.10). */
void vim_glue_release_all(void);

/* Host tap gap: no longer used (synchronous emitter, README §4.1).  Kept for
 * source compatibility with keyboards/tests that reference the macro. */
#ifndef VIM_TAP_GAP_MS
#    define VIM_TAP_GAP_MS 0
#endif

/* Always 0: no tap is held across ticks. */
uint32_t vim_glue_tap_gap_ms(void);

#ifdef __cplusplus
}
#endif
