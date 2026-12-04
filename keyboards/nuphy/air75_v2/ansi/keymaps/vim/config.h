#pragma once

/* README §2.0.0：8 层静态键图（0-15），layer_state_t 用 16 位。 */
#define LAYER_STATE_16BIT

/* qmk-vim-fn 兼容层：NuPhy 的 QMK 用旧命名 KC_MS_*，共享层用新版 MS_* */
#ifndef MS_BTN1
#    define MS_BTN1 KC_MS_BTN1
#    define MS_BTN2 KC_MS_BTN2
#    define MS_LEFT KC_MS_LEFT
#    define MS_RGHT KC_MS_RIGHT
#    define MS_UP   KC_MS_UP
#    define MS_DOWN KC_MS_DOWN
#    define MS_WHLU KC_MS_WH_UP
#    define MS_WHLD KC_MS_WH_DOWN
#    define MS_WHLL KC_MS_WH_LEFT
#    define MS_WHLR KC_MS_WH_RIGHT
#endif
