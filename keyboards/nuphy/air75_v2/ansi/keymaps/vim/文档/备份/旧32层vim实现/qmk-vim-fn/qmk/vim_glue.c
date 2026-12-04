// Copyright 2026 qmk-vim-fn
// SPDX-License-Identifier: GPL-2.0-or-later
//
// vim_glue.c — QMK adapter for the keyboard-agnostic vim engine.
//
// REWRITE 3 (2026-12): written from the user's architecture spec, not from the
// previous implementation.  The spec is:
//   * 7 vim layers (BASE / NORMAL / VISUAL / MOUSE / NORMAL_SHIFT /
//     VISUAL_SHIFT / NORMAL_CTRL / FN -- Air75 maps them to 0..11)
//   * single keys are QMK layer mappings; TO()/MO() own the switching
//   * the state machine only owns operator / count / prefix / timing
//   * vim_emit is synchronous: press + release inside the key event
//   * admission is a layer check, never a key-state check
//   * anything QMK can do natively stays in QMK
//
// This file therefore owns exactly four things:
//   1. physical modifier shadow (get_mods() is unreliable: myfn eats mods)
//   2. press/release pairing, keyed by *physical matrix position* (README §4.2)
//   3. non-blocking host emit that saves/restores the physical modifier set
//
// No mode state machine, no operator logic, no keymap policy.

#include "qmk-vim-fn/qmk/vim_glue.h"
#include "qmk-vim-fn/qmk/vim_keymap_common.h"
#include "qmk-vim-fn/engine/src/emit.h"
#include "qmk-vim-fn/engine/include/kv.h"

#ifndef time_after32
#    define time_after32(a, b) ((int32_t)((a) - (b)) >= 0)
#endif

/* ------------------------------------------------------------------------- */
/* Host-stub shims (weak; the real QMK symbols are strong and win)            */
/* ------------------------------------------------------------------------- */
/* Firmware always has process_record_kb (keyboard) and the 16-bit chord
 * helpers.  A few host harnesses model a tap only through tap_code16() or do
 * not model the mousekey subsystem; these weak definitions keep those builds
 * linkable without ever binding in the firmware. */
#if !defined(__arm__)
/* Only host builds: on the embedded target QMK supplies these symbols.  A
 * weak definition in this TU would be chosen over QMK's own weak definitions
 * (both are weak and this object links first), turning the tap back into the
 * blocking tap_code16() path. */
__attribute__((weak)) bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    (void)keycode;
    return process_record_quantum(record);
}
__attribute__((weak)) void register_code16(uint16_t keycode) {
    tap_code16(keycode);
}
__attribute__((weak)) void unregister_code16(uint16_t keycode) {
    (void)keycode;
}
#    ifndef MOUSEKEY_ENABLE
__attribute__((weak)) void mousekey_on(uint8_t code) { (void)code; }
__attribute__((weak)) void mousekey_off(uint8_t code) { (void)code; }
#    endif
#endif

/* ------------------------------------------------------------------------- */
/* 1. Physical modifier shadow                                                 */
/* ------------------------------------------------------------------------- */

static uint8_t s_mods_shadow;

/* P1-8 (user ruling 2026-12-03): `Ctrl+<digit>` in NORMAL is a HOST CHORD and
 * is emitted synchronously on the press itself.  There is no candidate window,
 * no 500 ms timer and no one-deep delayed emit path (README §4.1).  Digit
 * counts come only from the VIM_1..VIM_9 layer codes; a physical Ctrl+digit
 * never starts a count. */

void vim_glue_mod_update(uint16_t keycode, bool pressed) {
    uint8_t bit;

    if (keycode >= KC_LCTL && keycode <= KC_RGUI) {
        bit = (uint8_t)(1u << (keycode - KC_LCTL));
    } else if (keycode >= QK_LAYER_MOD && keycode <= QK_LAYER_MOD_MAX) {
        /* LM(layer, MOD_x): QMK keeps the mod in the low 4 bits, which is
         * exactly the shadow layout for LCTL/LSFT/LALT/LGUI.  Without this the
         * layer-modifier Shift/Ctrl are invisible and every uppercase command
         * degrades to lowercase (audit P0-3). */
        bit = (uint8_t)(keycode & 0x0F);
        if (!bit) return;
    } else {
        return;
    }

    if (pressed) {
        s_mods_shadow |= bit;
    } else {
        s_mods_shadow &= (uint8_t)~bit;
    }
}

uint8_t vim_glue_mods(void) { return s_mods_shadow; }

/* ------------------------------------------------------------------------- */
/* 2. Press / release pairing                                                  */
/* ------------------------------------------------------------------------- */

/* A consumed press must swallow its release.  Entries are PHYSICAL matrix
 * positions (record->event.key), never resolved keycodes (README §4.2,
 * review T2): between press and release the layer/mode may change, so the
 * same physical key can resolve to a different code (or QMK may hand the
 * release a different cached keycode).  Matching on position only makes the
 * pair independent of that resolution.  Adding is idempotent.  A full table
 * does NOT evict an existing press (README §4.2 "清单满时不再压入"): losing a
 * live entry causes a stuck host key, while not recording the 33rd held key
 * only lets one unmatched release through. */
#define PAIR_CAP 32
static keypos_t s_pair[PAIR_CAP];
static uint8_t  s_pair_n;

static bool pos_eq(keypos_t a, keypos_t b) {
    return a.row == b.row && a.col == b.col;
}

static void pair_add(keypos_t pos) {
    for (uint8_t i = 0; i < s_pair_n; i++)
        if (pos_eq(s_pair[i], pos)) return;   /* idempotent */
    if (s_pair_n < PAIR_CAP) s_pair[s_pair_n++] = pos;
}

static bool pair_take(keypos_t pos) {
    for (uint8_t i = 0; i < s_pair_n; i++) {
        if (pos_eq(s_pair[i], pos)) {
            s_pair[i] = s_pair[--s_pair_n];
            return true;
        }
    }
    return false;
}

void    vim_glue_swallow(keypos_t pos) { pair_add(pos); }
void    vim_glue_pair_drop(keypos_t pos) { pair_take(pos); }
bool    vim_glue_pair_take(keypos_t pos) { return pair_take(pos); }

/* ------------------------------------------------------------------------- */
/* 3. Modifiers are never swallowed (README §2.0.0 timing ① / §2.9)            */
/* ------------------------------------------------------------------------- */
/* A physical Shift/Ctrl/Alt/GUI always reaches the host through QMK's normal
 * action path.  The old right-Shift lazy-assert (swallow RSFT, add LSFT on the
 * next key) is gone: the shadow above records the physical press for the
 * overlay layers, while QMK still reports the real RShift. */

/* ------------------------------------------------------------------------- */
/* 4. Synchronous emit (README §4.1/§4.4: no queue, release right after press) */
/* ------------------------------------------------------------------------- */

/* A tap is one single-report chord: save the physical modifier set, send only
 * the modifiers this chord asked for (masking out every physical modifier the
 * engine did not request — Shift/Ctrl/Alt/GUI, README §4.1), then release the
 * key and restore the physical set.  Everything happens inside the key event;
 * there is no pending timer and no queue to drain. */
static uint8_t kv_mods_to_qmk(uint8_t hi) {
    const bool right = (hi & 0x10) != 0;
    uint8_t m = 0;
    if (hi & 0x01) m |= right ? MOD_BIT(KC_RCTL) : MOD_BIT(KC_LCTL);
    if (hi & 0x02) m |= right ? MOD_BIT(KC_RSFT) : MOD_BIT(KC_LSFT);
    if (hi & 0x04) m |= right ? MOD_BIT(KC_RALT) : MOD_BIT(KC_LALT);
    if (hi & 0x08) m |= right ? MOD_BIT(KC_RGUI) : MOD_BIT(KC_LGUI);
    return m;
}

/* The four arrow keycodes.  TR-4.5-06 / TR-4.1-08 / NM-05: when the engine
 * emits a motion arrow it keeps the physical Ctrl/Alt/GUI and masks out only
 * Shift; a count repeats the full chord (3 + Ctrl+h => Ctrl+Left x3). */
static bool is_arrow_keycode(uint16_t kc) {
    return kc == KC_LEFT || kc == KC_RGHT || kc == KC_UP || kc == KC_DOWN;
}

static void vim_emit(kv_keycode_t kc) {
    const uint8_t basic = (uint8_t)(kc & 0xFF);
    const uint8_t hi    = (uint8_t)((kc >> 8) & 0xFF);
    const uint8_t saved = get_mods();

    /* Only the modifiers this chord asked for reach the host.  Every physical
     * modifier the engine did not request is masked out for the duration of
     * the tap (design §4.11: a bare motion must not inherit Shift); all four
     * modifier classes are covered (review N-04/N-05: Alt/GUI used to leak
     * into command frames). */
    uint8_t wanted = kv_mods_to_qmk(hi);

    /* final5 / NEW-07: only a tap explicitly tagged by command.c as a
     * normalized NORMAL-mode direction motion may keep the physical
     * Ctrl/Alt/GUI.  Operator/indent/Visual selection frames (and every direct
     * command) carry exactly the engine-requested modifiers, so a physically
     * held Alt/Ctrl/GUI cannot widen `dl`/`dj`/`>j`/Visual movement.  The
     * tagged motions are exactly the h/j/k/l family, which is what makes
     * `3+Ctrl+Left -> Ctrl+Left x3` (TR-4.5-06 / NM-05 / TR-T4.5-06) work. */
    if (kv_emit_phys_motion_active()) {
        wanted |= (uint8_t)(saved & (MOD_MASK_CTRL | MOD_MASK_ALT | MOD_MASK_GUI));
    }

    const uint8_t add    = (uint8_t)(wanted & (uint8_t)~saved);
    const uint8_t drop   = (uint8_t)(saved & (uint8_t)~wanted &
                                     (MOD_MASK_CTRL | MOD_MASK_SHIFT |
                                      MOD_MASK_ALT | MOD_MASK_GUI));

    if (drop) del_mods(drop);
    if (add) add_mods(add);
    add_key(basic);
    send_keyboard_report();

    del_key(basic);
    if (add || drop) set_mods(saved);
    send_keyboard_report();
}

/* ------------------------------------------------------------------------- */
/* §4.5a clear/restore (strong QMK version)                                    */
/* ------------------------------------------------------------------------- */
/* Every tap above already performs "clear physical modifiers -> send -> restore
 * physical modifiers" internally, so the engine-level implementations can be
 * no-ops.  The exported pair still has real QMK semantics for callers that use
 * the §4.5a API directly: clear removes only the USER's physical modifiers
 * (the emit-held modifiers tracked by emit.c are not in get_mods()), restore
 * puts them back. */
static uint8_t s_emit_phys_saved;
static bool    s_emit_phys_saved_valid;

VIM_EMIT_API void vim_emit_clear_mods(void) {
    const uint8_t mask = (MOD_MASK_CTRL | MOD_MASK_SHIFT | MOD_MASK_ALT | MOD_MASK_GUI);
    if (!s_emit_phys_saved_valid) {
        s_emit_phys_saved       = (uint8_t)(get_mods() & mask);
        s_emit_phys_saved_valid = true;
    }
    del_mods(s_emit_phys_saved);
    send_keyboard_report();
}

VIM_EMIT_API void vim_emit_restore_mods(void) {
    if (!s_emit_phys_saved_valid) return;
    s_emit_phys_saved_valid = false;
    add_mods(s_emit_phys_saved);
    send_keyboard_report();
}

void vim_glue_task(uint32_t now_ms) {
    /* No timer-driven work: the emitter is synchronous and P1-8 removed the
     * Ctrl+digit candidate window (README §4.1).  Kept because the keyboard
     * layer still calls it every scan. */
    (void)now_ms;
}

uint32_t vim_glue_tap_gap_ms(void) { return 0; }

/* ------------------------------------------------------------------------- */
/* Engine dispatch                                                             */
/* ------------------------------------------------------------------------- */

/* VIM_* layer codes are consumed by vim_keymap_common.c (custom_process) and
 * never reach this adapter: by the time a key arrives here it is either a QMK
 * keycode or a plain host key. */

/* BL-03 (final4) / P1-8: the plain digit keycodes that map to a host chord
 * when a pure Ctrl is held in NORMAL (README §4.1).  Counts are started only
 * by the VIM_1..VIM_9 layer codes, which custom_process consumes earlier and
 * whose low byte is not a HID digit (VIM_1 = 0x7F04), so they are
 * deliberately not matched here.  `0` is the Vim `0` motion (Home) and never
 * a count start, so Ctrl+0 stays a host chord (review N2/P3-4). */
static bool is_count_digit_code(uint16_t kc) {
    return kc >= KC_1 && kc <= KC_9;
}

/* Is this key one of the normalized directions whose emitted arrow must keep
 * the physical Ctrl/Alt/GUI (TR-4.5-06 / NM-05 / TR-T4.5-06)?  Both the
 * physical arrows and the h/j/k/l keys reach the adapter as plain QMK codes;
 * kv_normalize() maps the arrows to the same four motions. */
static bool is_motion_keycode(uint16_t kc) {
    if (is_arrow_keycode(kc)) return true;
    switch (kv_normalize((kv_keycode_t)kc)) {
        case KV_H: case KV_J: case KV_K: case KV_L:
            return true;
        default:
            return false;
    }
}

/* P1-8: the candidate window is gone — `Ctrl+<digit>` is emitted by
 * vim_glue_engine() on the press itself, so nothing is ever buffered and there
 * is nothing to disambiguate or flush.  Both hooks stay as inert export stubs
 * because the keyboard layer still calls them (source compatibility, same
 * treatment as vim_glue_task()). */
void vim_glue_ctrl_count_flush(void) {}

bool vim_glue_ctrl_count_pre(uint16_t keycode, keyrecord_t *record) {
    (void)keycode;
    (void)record;
    return false;
}

bool vim_glue_engine(uint16_t keycode, keyrecord_t *record) {
    const bool pressed = record->event.pressed;

    /* Pairing: a press swallowed while vim was enabled must still have its
     * release swallowed even if vim got disabled in between.  Match by the
     * physical position, never by the resolved keycode (README §4.2 / T2). */
    if (!pressed && pair_take(record->event.key)) return false;

    /* README §2.0.0 §五：KC_NO 显式消费。
     * KC_NO 不产生任何宿主报告，吞掉与交给 QMK 在宿主侧等价；但一旦放它走
     * 正常流水线，物理位置重解析（mouse_exit_redispatch / VIM_PASSTHRU 重解析）
     * 会把它"还原"成模式层的键，FUNCTION(15) 的独占位就不再是空位。 */
    if (keycode == KC_NO) {
        if (pressed) pair_add(record->event.key);
        return false;
    }

    /* Pure modifiers belong to QMK (never swallowed, README §2.9). */
    if (keycode >= KC_LCTL && keycode <= KC_RGUI) return true;

    /* vim off: plain QMK behaviour. */
    if (!kv_vim_enabled()) return true;

    /* Ctrl / Alt / GUI chords are host shortcuts, not vim commands.  A pending
     * operator/count/prefix is abandoned first (strict clear, design §4.10).
     * Exception (TR-4.5-06 / TR-4.1-08 / NM-05): a bare count followed by a
     * physical arrow is still a vim count; the engine repeats the arrow and
     * vim_emit keeps the physical Ctrl/Alt/GUI.  `3+Ctrl+Left` must be
     * Ctrl+Left x3, not one host chord.  Alt/GUI still take the host-chord
     * path in alt_gui_passthrough() before this function. */
    if (s_mods_shadow & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL) |
                         MOD_BIT(KC_LALT) | MOD_BIT(KC_RALT) |
                         MOD_BIT(KC_LGUI) | MOD_BIT(KC_RGUI))) {
        /* Ctrl-only chords are routed through the engine so that P1-8 can emit
         * `Ctrl+<digit>` on the press itself, and so that a bare vim count
         * followed by a direction stays a counted motion.  Only the Ctrl-only
         * case is taken here; Alt/GUI chords keep their N-F-01 pass-through
         * priority.  TR-T4.5-06's Ctrl-FIRST form (`Ctrl, 3, j`) is NOT a count
         * after P1-8: Ctrl+3 is the host chord on the press and the later j is
         * host Ctrl+J.  The reverse order (`3, Ctrl, j`) is still Ctrl+Down x3. */
        const bool ctrl_only =
            (s_mods_shadow & (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL))) != 0 &&
            (s_mods_shadow & (MOD_BIT(KC_LALT) | MOD_BIT(KC_RALT) |
                              MOD_BIT(KC_LGUI) | MOD_BIT(KC_RGUI))) == 0;

        /* P1-8 (user ruling 2026-12-03): a Ctrl+digit in an idle NORMAL is a
         * host chord and goes out HERE, on the press: no buffering, no
         * timeout, no "next key decides count vs chord".  Only a pure
         * Ctrl+digit takes this path — Ctrl+Shift+digit keeps its host chord,
         * and a pending operator/prefix/count leaves the digit to the
         * pass-through path below.  Digit counts come only from VIM_1..VIM_9
         * (custom_process), never from a physical Ctrl+digit. */
        if (pressed && ctrl_only &&
            !(s_mods_shadow & (MOD_BIT(KC_LSFT) | MOD_BIT(KC_RSFT))) &&
            kv_get_mode() == KV_MODE_NORMAL &&
            !kv_pending() && !kv_visual_count_pending() &&
            is_count_digit_code(keycode)) {
            vim_emit_chord((uint16_t)(s_mods_shadow &
                                      (MOD_BIT(KC_LCTL) | MOD_BIT(KC_RCTL))),
                           keycode);
            pair_add(record->event.key);
            return false;
        }

        /* Exception: a bare vim count followed by a normalized direction is a
         * counted motion, not a host chord.  It covers the physical arrows
         * (their physical Shift is cleared later, TR-4.1-08: `3+Ctrl+Shift+←`
         * is Ctrl+Left x3) and the *unshifted* h/j/k/l family, so `3+Ctrl+j`
         * is Ctrl+Down x3 (TR-T4.5-06) while `Ctrl+j` without a count keeps
         * QMK's host chord (V17).  final6 / review P2-1: a shifted h/j/k/l
         * must never take this path — Ctrl+Shift+J is the host chord, not
         * `3J`. */
        const bool shift_held =
            (s_mods_shadow & (MOD_BIT(KC_LSFT) | MOD_BIT(KC_RSFT))) != 0;
        const bool count_motion =
            pressed && kv_count_only() && is_motion_keycode(keycode) &&
            (!shift_held || is_arrow_keycode(keycode));
        if (!count_motion) {
            if (kv_pending() || kv_visual_count_pending()) kv_visual_cancel();
            return true;
        }
    }

    /* Layer-mapped single keys arrive as their already-mapped QMK keycode; the
     * engine must see the same vim keycode either way (design §4.19.3). */
    kv_keycode_t kc = kv_normalize((kv_keycode_t)keycode);

    /* Only a press is fed; a consumed press pairs its release.  A pass-through
     * press/release is QMK's own business. */
    if (!pressed) return true;

    /* final7 / review-1 P2-R1 + P3-R1/R2 (TR-4.1-08 / TR-4.5-06): a physical
     * direction must never inherit Shift.  The engine repeats the direction N
     * times and keeps a physical Ctrl/Alt/GUI, but folding Shift into the vim
     * keycode aliased the arrows to the shifted command codes:
     *     KV_J | LSFT == KV_C_J  -> T_JOIN -> `3J` (End,Space,Del,Left x2:
     *                              silently joins 3 lines = data modification)
     *     KV_X | LSFT == KV_C_X  -> T_XUP  -> Del became `X` (Backspace)
     * Physical Del is the fourth direct-mapped key with the same collision.
     * Excluding both keeps `3+Shift+↓` = Down x3, `3+Shift+Del` = Delete x3
     * and `3+Ctrl+Shift+↓` = Ctrl+Down x3.  The shift-layer uppercase commands
     * are unaffected: they arrive as VIM_* keycodes, not as folded letters. */
    if ((s_mods_shadow & (MOD_BIT(KC_LSFT) | MOD_BIT(KC_RSFT))) &&
        !is_arrow_keycode(keycode) && keycode != KC_DEL) {
        kc |= KV_MOD_LSFT;
    }

    if (kv_kbd(kc) == KV_CONSUMED) {
        pair_add(record->event.key);
        return false;
    }
    return true;
}

/* ------------------------------------------------------------------------- */
/* Lifecycle                                                                   */
/* ------------------------------------------------------------------------- */

void vim_glue_release_all(void) {
    /* Synchronous emit means no tap is ever in flight here.  Do NOT clear the
     * pairing table: keys that were swallowed while vim was enabled still need
     * their release consumed after vim is turned off (otherwise the host sees
     * an orphan key-up). */
    kv_emit_clear();
}

void vim_glue_init(void) {
    s_mods_shadow = 0;
    s_pair_n      = 0;

    kv_init();
    kv_set_emit(vim_emit);
    kv_enable();
}
