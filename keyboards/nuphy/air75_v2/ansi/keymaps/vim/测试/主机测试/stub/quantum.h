/*
 * 主机测试用 QMK stub 主头（纯 C，宿主 gcc 编译）
 *
 * 目的：把 QMK 的 API 面裁剪成「按键事件 + 层 + 发键 + 矩阵 + 灯光」这一层，
 * 让真实实现代码（keymap.c / vim_*.c）不经过 QMK 构建系统也能在宿主编译运行。
 * 所有行为语义（层最高位、按下缓存、6KRO 报告、消费键去重、raw matrix 等）
 * 由 harness/harness.c 实现；本头只提供类型、宏与声明。
 *
 * 严禁在此引入 QMK 真实核心头文件：它们依赖 ChibiOS/ARM，宿主编译不过。
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "qmk_keycodes_generated.h"

/* ------------------------------------------------------------------------- */
/* 基础宏                                                                     */
/* ------------------------------------------------------------------------- */
#ifndef PROGMEM
#    define PROGMEM
#endif
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))
#define pgm_read_dword(p) (*(const uint32_t *)(p))
#define PSTR(s) (s)
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

#ifndef __weak
#    define __weak __attribute__((weak))
#endif

#ifndef MIN
#    define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef MAX
#    define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif

/* 键图写法别名（与 QMK 完全一致） */
#define _______ KC_TRNS
#define XXXXXXX KC_NO

/* 本键盘矩阵几何（keyboard.json matrix_size） */
#define MATRIX_ROWS 6
#define MATRIX_COLS 17
#define MATRIX_ROW_SHIFTER ((matrix_row_t)1)

/* 本键盘键灯数量（keyboard.json rgb_matrix.layout 共 85 条，索引 84 无矩阵位） */
#ifndef RGB_MATRIX_LED_COUNT
#    define RGB_MATRIX_LED_COUNT 85
#endif

/* ------------------------------------------------------------------------- */
/* 基础类型                                                                   */
/* ------------------------------------------------------------------------- */
typedef uint16_t keycode_t;
typedef uint16_t matrix_row_t;
typedef uint32_t layer_state_t;

typedef struct {
    uint8_t row;
    uint8_t col;
} keypos_t;

typedef struct {
    keypos_t key;
    bool     pressed;
    uint16_t time;
} keyevent_t;

typedef struct {
    uint8_t count;
    bool    interrupted;
    bool    reserved;
} tap_t;

typedef struct {
    keyevent_t event;
    tap_t      tap;
} keyrecord_t;

typedef struct {
    uint8_t mods;
    uint8_t reserved;
    uint8_t keys[6];
} report_keyboard_t;

typedef struct {
    uint8_t buttons;
    int8_t  x;
    int8_t  y;
    int8_t  v;
    int8_t  h;
} report_mouse_t;

typedef struct {
    bool num_lock;
    bool caps_lock;
    bool scroll_lock;
    bool compose;
    bool kana;
} led_t;

/* ------------------------------------------------------------------------- */
/* 位操作                                                                     */
/* ------------------------------------------------------------------------- */
#define biton(var, bit) ((var) |= ((__typeof__(var))1 << (bit)))
#define bitoff(var, bit) ((var) &= ~((__typeof__(var))1 << (bit)))
#define bitflip(var, bit) ((var) ^= ((__typeof__(var))1 << (bit)))
#define bitisset(var, bit) (((var) & ((__typeof__(var))1 << (bit))) != 0)

/* ------------------------------------------------------------------------- */
/* 键码分类（与 QMK quantum/keycodes.h / keycode.h 的判定一致）               */
/* ------------------------------------------------------------------------- */
#define IS_BASIC_KEYCODE(code) ((code) >= KC_A && (code) <= KC_EXSEL)
#define IS_MODIFIER_KEYCODE(code) ((code) >= KC_LEFT_CTRL && (code) <= KC_RIGHT_GUI)
#define IS_SYSTEM_KEYCODE(code) ((code) >= KC_SYSTEM_POWER && (code) <= KC_SYSTEM_WAKE)
#define IS_CONSUMER_KEYCODE(code) ((code) >= KC_AUDIO_MUTE && (code) <= KC_LAUNCHPAD)
#define IS_MOUSE_KEYCODE(code) (QK_MOUSE_CURSOR_UP <= (code) && (code) <= QK_MOUSE_ACCELERATION_2)
#define IS_MOUSEKEY(code) IS_MOUSE_KEYCODE(code)
#define IS_MOUSEKEY_MOVE(code) (QK_MOUSE_CURSOR_UP <= (code) && (code) <= QK_MOUSE_CURSOR_RIGHT)
#define IS_MOUSEKEY_BUTTON(code) (QK_MOUSE_BUTTON_1 <= (code) && (code) <= QK_MOUSE_BUTTON_8)
#define IS_MOUSEKEY_WHEEL(code) (QK_MOUSE_WHEEL_UP <= (code) && (code) <= QK_MOUSE_WHEEL_RIGHT)
#define IS_MOUSEKEY_ACCEL(code) (QK_MOUSE_ACCELERATION_0 <= (code) && (code) <= QK_MOUSE_ACCELERATION_2)
#define IS_QK_KB(code) ((code) >= QK_KB && (code) <= QK_KB_MAX)
#define IS_KB_KEYCODE(code) ((code) >= QK_KB_0 && (code) <= QK_KB_31)
#define IS_QK_USER(code) ((code) >= QK_USER_0 && (code) <= QK_USER_31)
#define IS_QK_MOMENTARY(code) ((code) >= QK_MOMENTARY && (code) <= QK_MOMENTARY_MAX)
#define IS_QK_TO(code) ((code) >= QK_TO && (code) <= QK_TO_MAX)
#define IS_QK_DEF_LAYER(code) ((code) >= QK_DEF_LAYER && (code) <= QK_DEF_LAYER_MAX)
#define IS_QK_TOGGLE_LAYER(code) ((code) >= QK_TOGGLE_LAYER && (code) <= QK_TOGGLE_LAYER_MAX)
#define IS_QK_ONE_SHOT_LAYER(code) ((code) >= QK_ONE_SHOT_LAYER && (code) <= QK_ONE_SHOT_LAYER_MAX)
#define IS_QK_LAYER_MOD(code) ((code) >= QK_LAYER_MOD && (code) <= QK_LAYER_MOD_MAX)
#define IS_QK_LAYER_TAP(code) ((code) >= QK_LAYER_TAP && (code) <= QK_LAYER_TAP_MAX)
#define IS_QK_MOD_TAP(code) ((code) >= QK_MOD_TAP && (code) <= QK_MOD_TAP_MAX)
#define KEYCODE2CONSUMER(code) ((code) & 0xFF)
#define KEYCODE2SYSTEM(code) ((code) & 0xFF)

/* 修饰位（QMK MOD_BIT 语义：1 << (code & 7)） */
#define MOD_LCTL 0x01
#define MOD_LSFT 0x02
#define MOD_LALT 0x04
#define MOD_LGUI 0x08
#define MOD_RCTL 0x10
#define MOD_RSFT 0x20
#define MOD_RALT 0x40
#define MOD_RGUI 0x80

#define MOD_BIT(code) (1 << ((code) & 0x07))
#define MOD_BIT_LCTRL 0x01
#define MOD_BIT_LSHIFT 0x02
#define MOD_BIT_LALT 0x04
#define MOD_BIT_LGUI 0x08
#define MOD_BIT_RCTRL 0x10
#define MOD_BIT_RSHIFT 0x20
#define MOD_BIT_RALT 0x40
#define MOD_BIT_RGUI 0x80

#define MOD_MASK_CTRL (MOD_BIT(KC_LEFT_CTRL) | MOD_BIT(KC_RIGHT_CTRL))
#define MOD_MASK_SHIFT (MOD_BIT(KC_LEFT_SHIFT) | MOD_BIT(KC_RIGHT_SHIFT))
#define MOD_MASK_ALT (MOD_BIT(KC_LEFT_ALT) | MOD_BIT(KC_RIGHT_ALT))
#define MOD_MASK_GUI (MOD_BIT(KC_LEFT_GUI) | MOD_BIT(KC_RIGHT_GUI))
#define MOD_MASK_CS (MOD_MASK_CTRL | MOD_MASK_SHIFT)
#define MOD_MASK_CA (MOD_MASK_CTRL | MOD_MASK_ALT)
#define MOD_MASK_CG (MOD_MASK_CTRL | MOD_MASK_GUI)
#define MOD_MASK_SA (MOD_MASK_SHIFT | MOD_MASK_ALT)
#define MOD_MASK_SG (MOD_MASK_SHIFT | MOD_MASK_GUI)
#define MOD_MASK_AG (MOD_MASK_ALT | MOD_MASK_GUI)
#define MOD_MASK_CSAG (MOD_MASK_CTRL | MOD_MASK_SHIFT | MOD_MASK_ALT | MOD_MASK_GUI)
#define MOD_MASK_MEH (MOD_MASK_CTRL | MOD_MASK_SHIFT | MOD_MASK_ALT)


/* QMK 旧别名（quantum_keycodes_legacy.h）：RGB 灯效键与鼠标 KC_MS_* */
#ifndef RGB_TOG
#define RGB_TOG QK_RGB_MATRIX_TOGGLE
#endif
#ifndef RGB_MOD
#define RGB_MOD QK_RGB_MATRIX_MODE_NEXT
#endif
#ifndef RGB_MODE_FORWARD
#define RGB_MODE_FORWARD QK_RGB_MATRIX_MODE_NEXT
#endif
#ifndef RGB_RMOD
#define RGB_RMOD QK_RGB_MATRIX_MODE_PREVIOUS
#endif
#ifndef RGB_MODE_REVERSE
#define RGB_MODE_REVERSE QK_RGB_MATRIX_MODE_PREVIOUS
#endif
#ifndef RGB_HUI
#define RGB_HUI QK_RGB_MATRIX_HUE_UP
#endif
#ifndef RGB_HUD
#define RGB_HUD QK_RGB_MATRIX_HUE_DOWN
#endif
#ifndef RGB_SAI
#define RGB_SAI QK_RGB_MATRIX_SATURATION_UP
#endif
#ifndef RGB_SAD
#define RGB_SAD QK_RGB_MATRIX_SATURATION_DOWN
#endif
#ifndef RGB_VAI
#define RGB_VAI QK_RGB_MATRIX_VALUE_UP
#endif
#ifndef RGB_VAD
#define RGB_VAD QK_RGB_MATRIX_VALUE_DOWN
#endif
#ifndef RGB_SPI
#define RGB_SPI QK_RGB_MATRIX_SPEED_UP
#endif
#ifndef RGB_SPD
#define RGB_SPD QK_RGB_MATRIX_SPEED_DOWN
#endif
#ifndef RGB_M_P
#define RGB_M_P RGB_MODE_PLAIN
#endif
#ifndef RGB_M_B
#define RGB_M_B RGB_MODE_BREATHE
#endif
#ifndef RGB_M_R
#define RGB_M_R RGB_MODE_RAINBOW
#endif
#ifndef RGB_M_SW
#define RGB_M_SW RGB_MODE_SWIRL
#endif
#ifndef RGB_M_SN
#define RGB_M_SN RGB_MODE_SNAKE
#endif
#ifndef RGB_M_K
#define RGB_M_K RGB_MODE_KNIGHT
#endif
#ifndef RGB_M_X
#define RGB_M_X RGB_MODE_XMAS
#endif
#ifndef RGB_M_G
#define RGB_M_G RGB_MODE_GRADIENT
#endif
#ifndef RGB_M_T
#define RGB_M_T RGB_MODE_RGBTEST
#endif

#ifndef KC_MS_UP
#define KC_MS_UP QK_MOUSE_CURSOR_UP
#endif
#ifndef KC_MS_U
#define KC_MS_U QK_MOUSE_CURSOR_UP
#endif
#ifndef KC_MS_DOWN
#define KC_MS_DOWN QK_MOUSE_CURSOR_DOWN
#endif
#ifndef KC_MS_D
#define KC_MS_D QK_MOUSE_CURSOR_DOWN
#endif
#ifndef KC_MS_LEFT
#define KC_MS_LEFT QK_MOUSE_CURSOR_LEFT
#endif
#ifndef KC_MS_L
#define KC_MS_L QK_MOUSE_CURSOR_LEFT
#endif
#ifndef KC_MS_RIGHT
#define KC_MS_RIGHT QK_MOUSE_CURSOR_RIGHT
#endif
#ifndef KC_MS_R
#define KC_MS_R QK_MOUSE_CURSOR_RIGHT
#endif
#ifndef KC_MS_BTN1
#define KC_MS_BTN1 QK_MOUSE_BUTTON_1
#endif
#ifndef KC_BTN1
#define KC_BTN1 QK_MOUSE_BUTTON_1
#endif
#ifndef KC_MS_BTN2
#define KC_MS_BTN2 QK_MOUSE_BUTTON_2
#endif
#ifndef KC_BTN2
#define KC_BTN2 QK_MOUSE_BUTTON_2
#endif
#ifndef KC_MS_BTN3
#define KC_MS_BTN3 QK_MOUSE_BUTTON_3
#endif
#ifndef KC_BTN3
#define KC_BTN3 QK_MOUSE_BUTTON_3
#endif

/* 修饰组合宏（与 QMK quantum_keycodes.h 一致：高字节为修饰位） */
#define LCTL(kc) ((kc) | 0x0100)
#define LSFT(kc) ((kc) | 0x0200)
#define LALT(kc) ((kc) | 0x0400)
#define LGUI(kc) ((kc) | 0x0800)
#define RCTL(kc) ((kc) | 0x1100)
#define RSFT(kc) ((kc) | 0x1200)
#define RALT(kc) ((kc) | 0x1400)
#define RGUI(kc) ((kc) | 0x1800)
#define LCS(kc) ((kc) | 0x0300)
#define LCA(kc) ((kc) | 0x0500)
#define LCG(kc) ((kc) | 0x0900)
#define LSA(kc) ((kc) | 0x0600)
#define LSG(kc) ((kc) | 0x0A00)
#define LAG(kc) ((kc) | 0x0C00)
#define LCAG(kc) ((kc) | 0x0F00)
#define MEH(kc) ((kc) | 0x0700)
#define HYPR(kc) ((kc) | 0x0F00)
#define C(kc) LCTL(kc)
#define S(kc) LSFT(kc)
#define A(kc) LALT(kc)
#define G(kc) LGUI(kc)
#define SCMD(kc) LGUI(kc)

/* 层键码宏（与 QMK quantum_keycodes.h 一致） */
#define TO(layer) (QK_TO | ((layer) & 0x1F))
#define MO(layer) (QK_MOMENTARY | ((layer) & 0x1F))
#define DF(layer) (QK_DEF_LAYER | ((layer) & 0x1F))
#define TG(layer) (QK_TOGGLE_LAYER | ((layer) & 0x1F))
#define OSL(layer) (QK_ONE_SHOT_LAYER | ((layer) & 0x1F))
#define LM(layer, mod) (QK_LAYER_MOD | (((layer) & 0xF) << 5) | ((mod) & 0x1F))
#define LT(layer, kc) (QK_LAYER_TAP | (((layer) & 0xF) << 8) | ((kc) & 0xFF))
#define MT(mod, kc) (QK_MOD_TAP | (((mod) & 0x1F) << 8) | ((kc) & 0xFF))

/* ------------------------------------------------------------------------- */
/* 层状态                                                                     */
/* ------------------------------------------------------------------------- */
extern layer_state_t layer_state;
extern layer_state_t default_layer_state;

uint8_t  get_highest_layer(layer_state_t state);
bool     layer_state_cmp(layer_state_t state, uint8_t layer);
void     layer_on(uint8_t layer);
void     layer_off(uint8_t layer);
void     layer_clear(void);
void     layer_move(uint8_t layer);
void     layer_invert(uint8_t layer);
void     layer_state_set(layer_state_t state);
void     default_layer_set(layer_state_t state);
void     default_layer_or(layer_state_t state);
void     default_layer_and(layer_state_t state);
void     default_layer_xor(layer_state_t state);
layer_state_t layer_state_set_kb(layer_state_t state);
layer_state_t layer_state_set_user(layer_state_t state);
layer_state_t default_layer_state_set_kb(layer_state_t state);
layer_state_t default_layer_state_set_user(layer_state_t state);
uint8_t  get_layer_state_count(void);

/* ------------------------------------------------------------------------- */
/* 报告 / 主机发送                                                            */
/* ------------------------------------------------------------------------- */
extern report_keyboard_t *keyboard_report;
extern report_mouse_t     mouse_report;

void host_keyboard_send(report_keyboard_t *report);
void host_consumer_send(uint16_t usage);
void host_system_send(uint16_t usage);
void host_mouse_send(report_mouse_t *report);
led_t host_keyboard_led_state(void);
void  send_keyboard_report(void);

void add_key(uint8_t key);
void del_key(uint8_t key);
void clear_keys(void);
bool is_key_pressed(uint8_t key);
void add_mods(uint8_t mods);
void del_mods(uint8_t mods);
void set_mods(uint8_t mods);
void clear_mods(void);
uint8_t get_mods(void);
uint8_t get_weak_mods(void);
void add_weak_mods(uint8_t mods);
void del_weak_mods(uint8_t mods);
void set_weak_mods(uint8_t mods);
void clear_weak_mods(void);
uint8_t get_oneshot_mods(void);
void add_oneshot_mods(uint8_t mods);
void del_oneshot_mods(uint8_t mods);
void set_oneshot_mods(uint8_t mods);
void clear_oneshot_mods(void);

void register_mods(uint8_t mods);
void unregister_mods(uint8_t mods);
void register_weak_mods(uint8_t mods);
void unregister_weak_mods(uint8_t mods);
void register_code(uint8_t code);
void unregister_code(uint8_t code);
void register_code16(uint16_t code);
void unregister_code16(uint16_t code);
void tap_code(uint8_t code);
void tap_code16(uint16_t code);
void tap_code_delay(uint8_t code, uint16_t delay);
void tap_code16_delay(uint16_t code, uint16_t delay);
void register_mouse(uint8_t mouse_keycode, bool pressed);
void clear_keyboard(void);
void clear_keyboard_but_mods(void);
void clear_keyboard_but_mods_and_keys(void);

/* ------------------------------------------------------------------------- */
/* 矩阵                                                                       */
/* ------------------------------------------------------------------------- */
extern matrix_row_t matrix[MATRIX_ROWS];
extern matrix_row_t raw_matrix[MATRIX_ROWS];

matrix_row_t matrix_get_row(uint8_t row);
bool         matrix_is_on(uint8_t row, uint8_t col);
void         matrix_read(void);
void         matrix_scan(void);
void         matrix_init(void);

/* ------------------------------------------------------------------------- */
/* 定时器（32 位可注入；测试用虚拟时钟，禁止真实 sleep）                        */
/* ------------------------------------------------------------------------- */
uint16_t timer_read(void);
uint32_t timer_read32(void);
uint16_t timer_elapsed(uint16_t last);
uint32_t timer_elapsed32(uint32_t last);
void     wait_ms(uint16_t ms);
void     wait_us(uint32_t us);

/* ------------------------------------------------------------------------- */
/* 鼠标                                                                       */
/* ------------------------------------------------------------------------- */
void mousekey_on(uint8_t code);
void mousekey_off(uint8_t code);
void mousekey_clear(void);
void mousekey_send(void);
bool mousekey_has_activity(void);

/* ------------------------------------------------------------------------- */
/* RGB 灯光                                                                   */
/* ------------------------------------------------------------------------- */
void    rgb_matrix_set_color(int index, uint8_t red, uint8_t green, uint8_t blue);
void    rgb_matrix_set_color_all(uint8_t red, uint8_t green, uint8_t blue);
uint8_t rgb_matrix_get_val(void);
void    rgb_matrix_set_val(uint8_t val);
bool    rgb_matrix_is_enabled(void);

/* ------------------------------------------------------------------------- */
/* 键图内省（实现用它读取层表；主机测试直接读 keymaps）                        */
/* ------------------------------------------------------------------------- */
/* 与 quantum/keymap_introspection.h 语义一致。本键盘固定 16 层静态层表。 */
uint8_t  keymap_layer_count_raw(void);
uint8_t  keymap_layer_count(void);
uint16_t keycode_at_keymap_location_raw(uint8_t layer_num, uint8_t row, uint8_t column);
uint16_t keycode_at_keymap_location(uint8_t layer_num, uint8_t row, uint8_t column);
uint16_t keymap_key_to_keycode(uint8_t layer, keypos_t key);

/* ------------------------------------------------------------------------- */
/* 调试输出（宿主测试里静默；需要时打开宏）                                    */
/* ------------------------------------------------------------------------- */
#ifdef HOST_DEBUG_PRINT
#    include <stdio.h>
#    define dprint(s) fputs((s), stdout)
#    define dprintf(fmt, ...) printf((fmt), ##__VA_ARGS__)
#    define dprintln(s) puts(s)
#else
#    define dprint(s) ((void)0)
#    define dprintf(...) ((void)0)
#    define dprintln(s) ((void)0)
#endif
#define print(s) dprint(s)
#define println(s) dprintln(s)

/* ------------------------------------------------------------------------- */
/* QMK 弱钩子（实现可覆盖；harness 负责调用）                                  */
/* ------------------------------------------------------------------------- */
bool process_record_user(uint16_t keycode, keyrecord_t *record);
bool process_record_kb(uint16_t keycode, keyrecord_t *record);
void keyboard_post_init_user(void);
void keyboard_post_init_kb(void);
void matrix_init_user(void);
void matrix_init_kb(void);
void keyboard_init(void);
void keyboard_task(void);
void matrix_scan_user(void);
void matrix_scan_kb(void);
void housekeeping_task_user(void);
void housekeeping_task_kb(void);

/* 强弱声明：实现若未定义，符号地址为 0，harness 以「函数指针非空」判断是否存在。
 * 注意：这里用显式 extern + weak 属性，避免实现重复定义时冲突。 */
extern bool process_record_user(uint16_t keycode, keyrecord_t *record) __attribute__((weak));
extern bool process_record_kb(uint16_t keycode, keyrecord_t *record) __attribute__((weak));
extern void keyboard_post_init_user(void) __attribute__((weak));
extern void matrix_scan_user(void) __attribute__((weak));
extern void housekeeping_task_user(void) __attribute__((weak));

bool     rgb_matrix_indicators_user(void);
bool     rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max);
extern bool rgb_matrix_indicators_user(void) __attribute__((weak));
extern bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) __attribute__((weak));

extern layer_state_t layer_state_set_user(layer_state_t state) __attribute__((weak));
extern layer_state_t default_layer_state_set_user(layer_state_t state) __attribute__((weak));

/* 键盘层表（由 keymap.c 定义） */
extern const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS];

/* 本键盘原厂头（LAYOUT_ansi_84 + 24 个原厂自定义码） */
#include "layout_generated.h"
#include "ansi.h"

/* 便捷别名：QMK 的 KC_LCTL 等已在生成头里；这里补几个实现常用但生成头可能缺的。 */
#ifndef KC_TILD
#    define KC_TILD KC_GRAVE
#endif
