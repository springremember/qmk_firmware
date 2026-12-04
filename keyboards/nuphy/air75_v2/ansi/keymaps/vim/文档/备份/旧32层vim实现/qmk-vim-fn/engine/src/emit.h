/* emit.h — command -> fixed host key sequence, sent synchronously. */
#ifndef KV_EMIT_H
#define KV_EMIT_H

#include "../include/kv_kc.h"

/* No queue: keys are handed to the callback inside the key event
 * (README §4.1/§4.4 "没有队列").  Kept as a name for legacy callers. */
#define KV_EMIT_GAP_MS 0

void kv_emit_set_fn(void (*fn)(kv_keycode_t kc));

/* API-compatible no-op: nothing is buffered. */
void kv_emit_clear(void);

/* Send a single tap immediately. */
void kv_emit_tap(kv_keycode_t kc);

/* Send n taps of the same keycode immediately. */
void kv_emit_taps(kv_keycode_t kc, int n);

/* Send a sequence of taps immediately. */
void kv_emit_seq(const kv_keycode_t *seq, int n);

/* final5 / review NEW-07: explicit marker for a normalized NORMAL-mode
 * direction motion (h/j/k/l or the equivalent physical arrow).  The QMK
 * adapter keeps the physical Ctrl/Alt/GUI only while this is active; every
 * other emission (operator/indent/Visual selection frames, direct commands)
 * carries exactly the modifiers the engine requested.  The marker is
 * out-of-band so the kv_keycode_t stream is unchanged. */
void kv_emit_phys_motion_begin(void);
void kv_emit_phys_motion_end(void);
bool kv_emit_phys_motion_active(void);

/* No-op (there is no queue to service). */
void kv_emit_service(uint32_t now_ms);

/* Test helper: the stream is already complete (no-op). */
void kv_emit_flush_now(void);

/* Always 0: nothing is ever queued. */
int kv_emit_pending(void);

/* ------------------------------------------------------------------------- */
/* README §4.5a 发键接口（T6）                                                 */
/* ------------------------------------------------------------------------- */
/* The authoritative external interface (README §4.5a).  The kv_emit_* names
 * above remain the engine-internal implementation.  vim_keymap_common.c keeps
 * a referenced function-pointer table so the unreferenced public API survives
 * -Wl,--gc-sections in the final ELF (review R-06).  `mods` uses QMK's
 * MOD_BIT layout (LCTL=0x01, LSFT=0x02, LALT=0x04, LGUI=0x08 and the
 * right-side equivalents 0x10..0x80); it is folded into the engine's
 * high-byte modifier encoding, so the QMK adapter emits one single-report
 * chord.  mod_on()/mod_off() hold a modifier across subsequent vim_emit_key()
 * calls (the definition of "hold" is re-applied per chord, so no physical
 * modifier is ever required).
 *
 * clear_mods()/restore_mods() are weak no-ops in the engine build (the QMK
 * adapter provides the strong versions that save/restore the user's physical
 * modifiers).  Every emitted tap already isolates the physical modifier set,
 * so callers never need to clear anything manually. */
#if defined(__GNUC__)
#    define VIM_EMIT_API __attribute__((used))
#else
#    define VIM_EMIT_API
#endif

VIM_EMIT_API void vim_emit_key(uint16_t kc);
VIM_EMIT_API void vim_emit_key_n(uint16_t kc, uint8_t n);
VIM_EMIT_API void vim_emit_chord(uint16_t mods, uint16_t kc);
VIM_EMIT_API void vim_emit_seq(const uint16_t *seq, uint8_t len);
VIM_EMIT_API void vim_emit_mod_on(uint16_t mod);
VIM_EMIT_API void vim_emit_mod_off(uint16_t mod);
VIM_EMIT_API void vim_emit_clear_mods(void);
VIM_EMIT_API void vim_emit_restore_mods(void);

#endif /* KV_EMIT_H */
