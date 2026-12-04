/* Strong Win/Mac default-layer normaliser.
 *
 * quantum/action_layer.h declares default_layer_state_set_user() with
 * __attribute__((weak)); a definition placed in keymap.c would inherit that
 * weak linkage, so the ELF would keep action_layer.c's pass-through version.
 * Keeping the definition in its own translation unit (without including the
 * weak prototype) produces a real strong symbol and the linker resolves the
 * pass-through to it.
 *
 * final9: the Win default layers (2/3) must stay active so that the Win bottom
 * row (Ctrl/Win/Alt) reaches the host.  Do NOT map 2/3 back to the Mac layers
 * 0/1; the shared layer selects the Win base/Fn layers from
 * vim_cfg.win_base_layer / win_fn_layer instead.
 */
#include <stdint.h>

typedef uint16_t layer_state_t; /* LAYER_STATE_16BIT（8 层方案 0-15） */

layer_state_t default_layer_state_set_user(layer_state_t state) {
    return state;
}
