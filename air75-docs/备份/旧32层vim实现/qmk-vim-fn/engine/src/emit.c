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

/* ------------------------------------------------------------------------- */
/* Held modifiers (README §4.5a vim_emit_mod_on / vim_emit_mod_off)           */
/* ------------------------------------------------------------------------- */
/* fix P2-16: this set used to be stored as the already-folded 5-bit nibble,
 * with `|=` on and `&= ~` off.  Two consequences:
 *   - the left and right side of a class shared one bit, so
 *     mod_on(MOD_LSFT) + mod_on(MOD_RSFT) + mod_off(MOD_RSFT) cleared Shift
 *     completely even though the left Shift was still held;
 *   - mod_off(MOD_RSFT) also cleared the single shared "right side" bit, so
 *     there was no way to know which side was still down.
 * The authoritative state is now a per-side reference count in QMK MOD_BIT
 * order (0=LCTL 1=LSFT 2=LALT 3=LGUI 4=RCTL 5=RSFT 6=RALT 7=RGUI).  Nested
 * mod_on()/mod_off() pairs are balanced by count, one side never disturbs the
 * other, and the compact nibble the QMK adapter consumes is *derived* from the
 * counts (fold_mods) on every change instead of being the storage itself.
 *
 * Wire-format limit (see impl-audit/fix-P2-16.md): the 8-bit high byte holds
 * one bit per Ctrl/Shift/Alt/GUI class plus ONE right-side bit, so holding both
 * sides of the same class at once cannot be expressed.  fold_mods() therefore
 * sets the right bit only when every held modifier really is on the right; for
 * a mixed set it falls back to the left encoding, which keeps every modifier
 * class (only a side can shift, never a modifier itself). */
#define VIM_MOD_SLOTS 8
static uint8_t  s_mod_ref[VIM_MOD_SLOTS]; /* refcount per QMK MOD_BIT slot */
static uint16_t s_emit_held;              /* derived fold, engine high byte */

void kv_emit_clear(void) {
    /* fix P2-16: the held-modifier set is real state, not a buffer.  kv_init()
     * (engine.c:12) and kv_disable() (engine.c:109) call this, so reset it
     * here; otherwise a mod_on() left held across a disable would survive into
     * the next session and every later tap would carry Shift.  This does NOT
     * contradict README §4.5a's "clear_mods 不动 emit 按住的修饰": that rule is
     * about vim_emit_clear_mods() (the user's physical modifiers), not about
     * this internal reset. */
    for (int i = 0; i < VIM_MOD_SLOTS; i++) s_mod_ref[i] = 0;
    s_emit_held = 0;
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
 * back into one single-report chord.  fold_mods() is the single folding point
 * for the per-side held counts and for vim_emit_chord()'s `mods`; the compact
 * bits already embedded in a keycode (emit_keycode/KV_MOD_MASK) are in wire
 * layout and are OR-ed on top of that fold. */
static uint16_t fold_mods(uint16_t mods) {
    uint16_t hi    = 0;
    bool     any   = false;
    bool     any_l = false;
    for (int slot = 0; slot < VIM_MOD_SLOTS; slot++) {
        if (!(mods & (uint16_t)(1u << slot))) continue;
        hi |= (uint16_t)(1u << (slot & 3)); /* ctrl/shift/alt/gui */
        any = true;
        if (slot < 4) any_l = true;         /* left-side slot 0..3 */
    }
    if (any && !any_l) hi |= 0x10; /* right bit only when truthful for all */
    return hi;
}

/* Which per-side slots are currently held (QMK MOD_BIT mask). */
static uint16_t held_mask(void) {
    uint16_t m = 0;
    for (int slot = 0; slot < VIM_MOD_SLOTS; slot++)
        if (s_mod_ref[slot]) m |= (uint16_t)(1u << slot);
    return m;
}

static void refold_held(void) { s_emit_held = fold_mods(held_mask()); }

/* P2-15: keep the caller's own high-byte modifier bits.  The public
 * interface (emit.h, README §4.5a) takes QMK-style modified keycodes such as
 * KV_LSFT_KC(KV_LEFT) / LSFT(KC_LEFT); kv_kc.h stores the modifiers in the
 * same compact layout as s_emit_held (bits 0..3 = Ctrl/Shift/Alt/GUI, bit 4 =
 * right side), so OR-ing the two merges "carried by the keycode" with "held
 * via mod_on()" exactly like vim_emit_chord() merges its `mods` argument.
 * Before this fix only kc & 0xFF survived, so LSFT(Left) degraded to a bare
 * Left. */
static kv_keycode_t emit_keycode(uint16_t kc) {
    const uint16_t hi = (uint16_t)(((kc & KV_MOD_MASK) >> 8) | s_emit_held);
    return (kv_keycode_t)((kc & 0xFF) | (uint16_t)(hi << 8));
}

VIM_EMIT_API void vim_emit_key(uint16_t kc) { kv_emit_tap(emit_keycode(kc)); }

VIM_EMIT_API void vim_emit_key_n(uint16_t kc, uint8_t n) {
    for (uint8_t i = 0; i < n; i++) kv_emit_tap(emit_keycode(kc));
}

VIM_EMIT_API void vim_emit_chord(uint16_t mods, uint16_t kc) {
    /* Merge the one-shot chord with the per-side held set *before* folding, so
     * a mixed left/right chord obeys the same side rule as mod_on/mod_off. */
    const uint16_t hi = fold_mods((uint16_t)(held_mask() | (mods & 0xFF)));
    kv_emit_tap((kv_keycode_t)((kc & 0xFF) | (uint16_t)(hi << 8)));
}

VIM_EMIT_API void vim_emit_seq(const uint16_t *seq, uint8_t len) {
    for (uint8_t i = 0; i < len; i++) kv_emit_tap(emit_keycode(seq[i]));
}

/* Reference-counted per side: a second mod_on() of the same side needs a
 * matching second mod_off() (nested pairs stay balanced), and releasing one
 * side never releases the other.  Unknown bits are ignored; counts saturate. */
VIM_EMIT_API void vim_emit_mod_on(uint16_t mod) {
    for (int slot = 0; slot < VIM_MOD_SLOTS; slot++)
        if (mod & (uint16_t)(1u << slot)) {
            if (s_mod_ref[slot] < 0xFF) s_mod_ref[slot]++;
        }
    refold_held();
}

VIM_EMIT_API void vim_emit_mod_off(uint16_t mod) {
    for (int slot = 0; slot < VIM_MOD_SLOTS; slot++)
        if (mod & (uint16_t)(1u << slot)) {
            if (s_mod_ref[slot]) s_mod_ref[slot]--;
        }
    refold_held();
}

/* Engine-only build: the physical modifier set belongs to the QMK adapter.
 * The strong versions live in qmk/vim_glue.c and are linked into firmware and
 * the glue host suite. */
__attribute__((weak)) VIM_EMIT_API void vim_emit_clear_mods(void) {}
__attribute__((weak)) VIM_EMIT_API void vim_emit_restore_mods(void) {}
