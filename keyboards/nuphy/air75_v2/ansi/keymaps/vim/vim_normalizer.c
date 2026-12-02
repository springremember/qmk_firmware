/* Strong Win→Mac default-layer normaliser.
 *
 * quantum/action_layer.h declares default_layer_state_set_user() with
 * __attribute__((weak)); a definition placed in keymap.c would inherit that
 * weak linkage, so the ELF would keep action_layer.c's pass-through version.
 * Keeping the definition in its own translation unit (without including the
 * weak prototype) produces a real strong symbol and the linker resolves the
 * pass-through to it.
 *
 * The layer numbers follow README §2.0.0: Win base/Fn (2/3) normalise to the
 * Mac base/Fn (0/1).
 */
#include <stdint.h>

typedef uint32_t layer_state_t;

layer_state_t default_layer_state_set_user(layer_state_t state) {
    if (state & ((layer_state_t)1u << 2)) {
        state &= ~((layer_state_t)1u << 2);
        state |= (layer_state_t)1u << 0;
    }
    if (state & ((layer_state_t)1u << 3)) {
        state &= ~((layer_state_t)1u << 3);
        state |= (layer_state_t)1u << 1;
    }
    return state;
}
