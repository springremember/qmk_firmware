#include "emit.h"

/* Synchronous emitter (README §4.1/§4.4, TESTING EM-03/EM-11/NQ-01/NQ-08).
 *
 * There is **no queue** and no background drain: every tap is handed to the
 * installed callback immediately, inside the key event that produced it.
 * The only periodic hook in this project is the 200 ms mouse-entry check.
 *
 * The 256-key soft limit is an *action budget* for a single command (see
 * command.c KV_CMD_KEY_BUDGET), never a queue capacity; running out simply
 * stops the geometric expansion, it never drops a queued key. */
static void (*s_fn)(kv_keycode_t);

/* final5 / review NEW-07: out-of-band marker for the four NORMAL-mode
 * normalized direction motions (h/j/k/l and the physical arrows normalized to
 * them).  The QMK adapter must keep the physical Ctrl/Alt/GUI on exactly these
 * taps (TR-4.5-06 / NM-05 / TR-T4.5-06) and strip them from every other frame,
 * including the engine-generated Shift+arrow selection frames of operators,
 * indents and Visual mode.  A separate flag keeps the 16-bit keycode stream
 * unchanged for engine tests and for the §4.5a API.  The callback is
 * synchronous, so the flag is only live for the duration of one tap. */
static uint8_t s_phys_motion_depth;

void kv_emit_phys_motion_begin(void) { s_phys_motion_depth++; }
void kv_emit_phys_motion_end(void) {
    if (s_phys_motion_depth) s_phys_motion_depth--;
}
bool kv_emit_phys_motion_active(void) { return s_phys_motion_depth != 0; }

void kv_emit_set_fn(void (*fn)(kv_keycode_t kc)) {
    s_fn = fn;
}

void kv_emit_clear(void) {
    /* Nothing is buffered; kept for API compatibility with kv_init/disable. */
}

static void send_one(kv_keycode_t kc) {
    if (s_fn) s_fn(kc);
}

void kv_emit_tap(kv_keycode_t kc) {
    send_one(kc);
}

void kv_emit_taps(kv_keycode_t kc, int n) {
    for (int i = 0; i < n; i++) send_one(kc);
}

void kv_emit_seq(const kv_keycode_t *seq, int n) {
    for (int i = 0; i < n; i++) send_one(seq[i]);
}

/* No timer-driven work exists any more.  Kept so the periodic hook compiled
 * from older keyboards stays a no-op instead of reintroducing a queue. */
void kv_emit_service(uint32_t now_ms) {
    (void)now_ms;
}

/* Test helper: with a synchronous emitter the stream is already complete. */
void kv_emit_flush_now(void) {}

/* Nothing can be pending. */
int kv_emit_pending(void) { return 0; }

/* ------------------------------------------------------------------------- */
/* README §4.5a interface (T6)                                                */
/* ------------------------------------------------------------------------- */
/* QMK's MOD_BIT layout: LCTL=0x01 LSFT=0x02 LALT=0x04 LGUI=0x08,
 * RCTL=0x10 RSFT=0x20 RALT=0x40 RGUI=0x80.  The engine's high byte uses a
 * compact nibble (ctrl/shift/alt/gui bits 0..3, right-side bit 4), so fold the
 * QMK mask into that shape.  The QMK adapter (vim_glue.c) turns the nibble
 * back into one single-report chord. */
static uint16_t s_emit_held; /* held modifiers, engine high-byte encoding */

static uint16_t qmk_mods_to_engine(uint16_t mods) {
    uint16_t hi = 0;
    if (mods & 0x11) hi |= 0x01; /* LCTL | RCTL */
    if (mods & 0x22) hi |= 0x02; /* LSFT | RSFT */
    if (mods & 0x44) hi |= 0x04; /* LALT | RALT */
    if (mods & 0x88) hi |= 0x08; /* LGUI | RGUI */
    if (mods & 0xF0) hi |= 0x10; /* any right-side modifier */
    return hi;
}

static kv_keycode_t emit_keycode(uint16_t kc) {
    return (kv_keycode_t)((kc & 0xFF) | (uint16_t)(s_emit_held << 8));
}

VIM_EMIT_API void vim_emit_key(uint16_t kc) { kv_emit_tap(emit_keycode(kc)); }

VIM_EMIT_API void vim_emit_key_n(uint16_t kc, uint8_t n) {
    for (uint8_t i = 0; i < n; i++) kv_emit_tap(emit_keycode(kc));
}

VIM_EMIT_API void vim_emit_chord(uint16_t mods, uint16_t kc) {
    const uint16_t hi = (uint16_t)(qmk_mods_to_engine(mods) | s_emit_held);
    kv_emit_tap((kv_keycode_t)((kc & 0xFF) | (uint16_t)(hi << 8)));
}

VIM_EMIT_API void vim_emit_seq(const uint16_t *seq, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) kv_emit_tap(emit_keycode(seq[i]));
}

VIM_EMIT_API void vim_emit_mod_on(uint16_t mod) { s_emit_held |= qmk_mods_to_engine(mod); }
VIM_EMIT_API void vim_emit_mod_off(uint16_t mod) { s_emit_held &= (uint16_t)~qmk_mods_to_engine(mod); }

/* Engine-only build: the physical modifier set belongs to the QMK adapter.
 * The strong versions live in qmk/vim_glue.c and are linked into firmware and
 * the glue host suite. */
__attribute__((weak)) VIM_EMIT_API void vim_emit_clear_mods(void) {}
__attribute__((weak)) VIM_EMIT_API void vim_emit_restore_mods(void) {}
