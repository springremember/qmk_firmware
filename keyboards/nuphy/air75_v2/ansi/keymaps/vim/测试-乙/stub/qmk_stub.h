/*
 * B 版测试代码 —— QMK 宿主替身头文件（纯 C，无 gtest）
 * =====================================================================
 * 目的：在宿主（x86 Linux + gcc）上编译「被测试的 keymap 实现」，
 *       用帧级模型观测固件向宿主发出的 HID 报告，从而逐帧断言规格。
 *
 * 设计原则（对应 测试规则-合并 §1.5 夹具契约）：
 *   1. 只提供 QMK 的“语义面”：层解析、按下缓存、修饰、报告去重、
 *      鼠标/消费键、定时器、RGB 写入、弱钩子。
 *   2. 与真机一致的语义：层 = 最高置位位；TRNS 逐层下钻；KC_NO 命中即吞；
 *      键盘报告变化才发；鼠标报告不去重；修饰 API 本身不发报告。
 *   3. 宿主时钟完全虚拟（u32，可注入回绕），禁止真实 sleep。
 *   4. 所有帧先落到 host_api.h 的帧日志，再由测试断言键码/修饰/帧数/层/灯。
 *
 * 注意：本文件不是 QMK 源码的拷贝，只重写测试需要的行为；实现若依赖
 *       本文件未提供的 QMK API，编译会报未声明（这正是“可编译”门禁的一部分）。
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* 键盘几何（keyboard.json：6 行 × 17 列，84 键使用）                    */
/* ------------------------------------------------------------------ */
#define MATRIX_ROWS 6
#define MATRIX_COLS 17
#define MATRIX_ROW_SHIFTER 1
typedef uint32_t matrix_row_t;

/* ------------------------------------------------------------------ */
/* 基础类型                                                            */
/* ------------------------------------------------------------------ */
typedef struct {
    uint8_t row;
    uint8_t col;
} keypos_t;

typedef struct {
    keypos_t key;
    bool     pressed;
    uint16_t time; /* 真机为 uint16；宿主测试用 32 位时钟，读取时截断，见 host_time16() */
} keyevent_t;

typedef struct {
    bool    interrupted : 1;
    bool    reserved2 : 1;
    bool    reserved1 : 1;
    bool    reserved0 : 1;
    uint8_t count : 4;
} tap_t;

typedef struct {
    keyevent_t event;
    tap_t      tap;
} keyrecord_t;

typedef struct {
    uint16_t code;
} action_t;

/* 修饰位（HID 报告字节，bit0=LCTL … bit7=RGUI） */
#define MOD_LCTL 0x01
#define MOD_LSFT 0x02
#define MOD_LALT 0x04
#define MOD_LGUI 0x08
#define MOD_RCTL 0x10
#define MOD_RSFT 0x20
#define MOD_RALT 0x40
#define MOD_RGUI 0x80
#define MOD_HYPR 0xF0
#define MOD_MEH 0x07
#define MOD_BIT(code) (1 << ((code) & 0x07))
/* QMK quantum/modifiers.h 里的具名位（实现会直接用） */
#define MOD_BIT_LCTRL 0x01
#define MOD_BIT_LSHIFT 0x02
#define MOD_BIT_LALT 0x04
#define MOD_BIT_LGUI 0x08
#define MOD_BIT_RCTRL 0x10
#define MOD_BIT_RSHIFT 0x20
#define MOD_BIT_RALT 0x40
#define MOD_BIT_RGUI 0x80
#define MOD_LCTRL MOD_LCTL
#define MOD_LSHIFT MOD_LSFT
#define MOD_RSHIFT MOD_RSFT
#define MOD_RCTRL MOD_RCTL
#define MOD_MASK_CTRL (MOD_LCTL | MOD_RCTL)
#define MOD_MASK_SHIFT (MOD_LSFT | MOD_RSFT)
#define MOD_MASK_ALT (MOD_LALT | MOD_RALT)
#define MOD_MASK_GUI (MOD_LGUI | MOD_RGUI)
#define MOD_MASK_CS (MOD_MASK_CTRL | MOD_MASK_SHIFT)
#define MOD_MASK_CA (MOD_MASK_CTRL | MOD_MASK_ALT)
#define MOD_MASK_SA (MOD_MASK_SHIFT | MOD_MASK_ALT)
#define MOD_MASK_CG (MOD_MASK_CTRL | MOD_MASK_GUI)

/* ------------------------------------------------------------------ */
/* 键码（HID 基础码，与 QMK 数值一致；仅列测试/实现需要的集合）          */
/* ------------------------------------------------------------------ */
#define KC_NO 0x0000
#define KC_TRNS 0x0001
#define KC_______ KC_TRNS
#define _______ KC_TRNS
#define XXXXXXX KC_NO
#define KC_TRANSPARENT KC_TRNS

#define KC_A 0x04
#define KC_B 0x05
#define KC_C 0x06
#define KC_D 0x07
#define KC_E 0x08
#define KC_F 0x09
#define KC_G 0x0A
#define KC_H 0x0B
#define KC_I 0x0C
#define KC_J 0x0D
#define KC_K 0x0E
#define KC_L 0x0F
#define KC_M 0x10
#define KC_N 0x11
#define KC_O 0x12
#define KC_P 0x13
#define KC_Q 0x14
#define KC_R 0x15
#define KC_S 0x16
#define KC_T 0x17
#define KC_U 0x18
#define KC_V 0x19
#define KC_W 0x1A
#define KC_X 0x1B
#define KC_Y 0x1C
#define KC_Z 0x1D
#define KC_1 0x1E
#define KC_2 0x1F
#define KC_3 0x20
#define KC_4 0x21
#define KC_5 0x22
#define KC_6 0x23
#define KC_7 0x24
#define KC_8 0x25
#define KC_9 0x26
#define KC_0 0x27
#define KC_ENT 0x28
#define KC_ENTER 0x28
#define KC_ESC 0x29
#define KC_ESCAPE 0x29
#define KC_BSPC 0x2A
#define KC_BACKSPACE 0x2A
#define KC_TAB 0x2B
#define KC_SPC 0x2C
#define KC_SPACE 0x2C
#define KC_MINS 0x2D
#define KC_EQL 0x2E
#define KC_LBRC 0x2F
#define KC_RBRC 0x30
#define KC_BSLS 0x31
#define KC_NUHS 0x32
#define KC_SCLN 0x33
#define KC_QUOT 0x34
#define KC_GRV 0x35
#define KC_COMM 0x36
#define KC_DOT 0x37
#define KC_SLSH 0x38
#define KC_CAPS 0x39

#define KC_F1 0x3A
#define KC_F2 0x3B
#define KC_F3 0x3C
#define KC_F4 0x3D
#define KC_F5 0x3E
#define KC_F6 0x3F
#define KC_F7 0x40
#define KC_F8 0x41
#define KC_F9 0x42
#define KC_F10 0x43
#define KC_F11 0x44
#define KC_F12 0x45
#define KC_F13 0x68
#define KC_F14 0x69
#define KC_F15 0x6A
#define KC_F16 0x6B
#define KC_F17 0x6C
#define KC_F18 0x6D
#define KC_F19 0x6E
#define KC_F20 0x6F
#define KC_F21 0x70
#define KC_F22 0x71
#define KC_F23 0x72
#define KC_F24 0x73
#define KC_PSCR 0x46
#define KC_SCRL 0x47
#define KC_PAUS 0x48
#define KC_INS 0x49
#define KC_HOME 0x4A
#define KC_PGUP 0x4B
#define KC_DEL 0x4C
#define KC_END 0x4D
#define KC_PGDN 0x4E
#define KC_RGHT 0x4F
#define KC_LEFT 0x50
#define KC_DOWN 0x51
#define KC_UP 0x52

/* 系统/消费键（QMK 0xA5..0xDF 段） */
#define KC_SYSTEM_POWER 0xA5
#define KC_SYSTEM_SLEEP 0xA6
#define KC_SYSTEM_WAKE 0xA7
#define KC_MUTE 0xA8
#define KC_VOLU 0xA9
#define KC_VOLD 0xAA
#define KC_MNXT 0xAB
#define KC_MPRV 0xAC
#define KC_MPLY 0xAD
#define KC_MSTP 0xAE
#define KC_MPRV_ALT 0xAF
#define KC_MFFD 0xBB
#define KC_MRWD 0xBC
#define KC_BRIU 0xBD
#define KC_BRID 0xBE

/* 鼠标键码（与 QMK 一致：0xCD..0xDF） */
#define QK_MOUSE_CURSOR_UP 0x00CD
#define QK_MOUSE_CURSOR_DOWN 0x00CE
#define QK_MOUSE_CURSOR_LEFT 0x00CF
#define QK_MOUSE_CURSOR_RIGHT 0x00D0
#define QK_MOUSE_BUTTON_1 0x00D1
#define QK_MOUSE_BUTTON_2 0x00D2
#define QK_MOUSE_BUTTON_3 0x00D3
#define QK_MOUSE_BUTTON_4 0x00D4
#define QK_MOUSE_BUTTON_5 0x00D5
#define QK_MOUSE_WHEEL_UP 0x00D9
#define QK_MOUSE_WHEEL_DOWN 0x00DA
#define QK_MOUSE_WHEEL_LEFT 0x00DB
#define QK_MOUSE_WHEEL_RIGHT 0x00DC
#define MS_UP QK_MOUSE_CURSOR_UP
#define MS_DOWN QK_MOUSE_CURSOR_DOWN
#define MS_LEFT QK_MOUSE_CURSOR_LEFT
#define MS_RGHT QK_MOUSE_CURSOR_RIGHT
#define MS_BTN1 QK_MOUSE_BUTTON_1
#define MS_BTN2 QK_MOUSE_BUTTON_2
#define MS_BTN3 QK_MOUSE_BUTTON_3
#define MS_WHLU QK_MOUSE_WHEEL_UP
#define MS_WHLD QK_MOUSE_WHEEL_DOWN
#define MS_WHLL QK_MOUSE_WHEEL_LEFT
#define MS_WHLR QK_MOUSE_WHEEL_RIGHT

/* 修饰键基础码 */
#define KC_LCTL 0xE0
#define KC_LSFT 0xE1
#define KC_LALT 0xE2
#define KC_LGUI 0xE3
#define KC_RCTL 0xE4
#define KC_RSFT 0xE5
#define KC_RALT 0xE6
#define KC_RGUI 0xE7
#define KC_LEFT_CTRL KC_LCTL
#define KC_LEFT_SHIFT KC_LSFT
#define KC_LEFT_ALT KC_LALT
#define KC_LEFT_GUI KC_LGUI
#define KC_RIGHT_CTRL KC_RCTL
#define KC_RIGHT_SHIFT KC_RSFT
#define KC_RIGHT_ALT KC_RALT
#define KC_RIGHT_GUI KC_RGUI

/* 层相关量子码（数值与 QMK 一致） */
#define QK_LAYER_MOD 0x5000
#define QK_TO 0x5200
#define QK_TO_MAX 0x521F
#define QK_MOMENTARY 0x5220
#define QK_MOMENTARY_MAX 0x523F
#define QK_DEF_LAYER 0x5240
#define QK_TOGGLE_LAYER 0x5260
#define QK_ONE_SHOT_LAYER 0x5280
#define QK_LAYER_TAP 0x4000
#define QK_LT_MAX 0x4FFF
#define QK_MOD_TAP 0x2000
#define QK_MT_MAX 0x3FFF

#define MO(layer) (QK_MOMENTARY | ((layer) & 0x1F))
#define TO(layer) (QK_TO | ((layer) & 0x1F))
#define DF(layer) (QK_DEF_LAYER | ((layer) & 0x1F))
#define TG(layer) (QK_TOGGLE_LAYER | ((layer) & 0x1F))
#define OSL(layer) (QK_ONE_SHOT_LAYER | ((layer) & 0x1F))
#define LM(layer, mod) (QK_LAYER_MOD | (((layer) & 0x1F) << 5) | ((mod) & 0x1F))
#define LT(layer, kc) (QK_LAYER_TAP | (((layer) & 0x0F) << 8) | ((kc) & 0xFF))
#define MT(mod, kc) (QK_MOD_TAP | (((mod) & 0x1F) << 8) | ((kc) & 0xFF))

/* 带修饰的键码（QMK 0x0100..0x1F00 段） */
#define QK_MODS 0x0100
#define QK_LCTL 0x0100
#define QK_LSFT 0x0200
#define QK_LALT 0x0400
#define QK_LGUI 0x0800
#define QK_RCTL 0x1100
#define QK_RSFT 0x1200
#define QK_RALT 0x1400
#define QK_RGUI 0x1800
#define LCTL(kc) (QK_LCTL | ((kc) & 0xFF))
#define LSFT(kc) (QK_LSFT | ((kc) & 0xFF))
#define LALT(kc) (QK_LALT | ((kc) & 0xFF))
#define LGUI(kc) (QK_LGUI | ((kc) & 0xFF))
#define RCTL(kc) (QK_RCTL | ((kc) & 0xFF))
#define RSFT(kc) (QK_RSFT | ((kc) & 0xFF))
#define RALT(kc) (QK_RALT | ((kc) & 0xFF))
#define RGUI(kc) (QK_RGUI | ((kc) & 0xFF))
#define S(kc) LSFT(kc)
#define C(kc) LCTL(kc)
#define A(kc) LALT(kc)
#define G(kc) LGUI(kc)

/* RGB / 其它量子码（数值与 QMK 相邻段一致即可，范围必须 < QK_KB_0） */
#define RGB_TOG 0x7820
#define RGB_MOD 0x7821
#define RGB_RMOD 0x7822
#define RGB_HUI 0x7823
#define RGB_HUD 0x7824
#define RGB_SAI 0x7825
#define RGB_SAD 0x7826
#define RGB_VAI 0x7827
#define RGB_VAD 0x7828
#define RGB_SPI 0x7829
#define RGB_SPD 0x782A

/* 自定义码区间 */
#define QK_KB_0 0x7E00
#define QK_KB_31 0x7E1F
#define QK_USER_0 0x7E40
#define QK_USER_31 0x7E5F
#define SAFE_RANGE QK_USER_0

#define IS_QK_MOMENTARY(code) ((code) >= QK_MOMENTARY && (code) <= QK_MOMENTARY_MAX)
#define IS_QK_TO(code) ((code) >= QK_TO && (code) <= QK_TO_MAX)
#define IS_QK_LAYER_MOD(code) ((code) >= QK_LAYER_MOD && (code) < QK_TO)
#define IS_MOUSE_KEYCODE(code) ((code) >= QK_MOUSE_CURSOR_UP && (code) <= QK_MOUSE_WHEEL_RIGHT)
#define IS_KB_KEYCODE(code) ((code) >= QK_KB_0 && (code) <= QK_KB_31)
#define IS_USER_KEYCODE(code) ((code) >= QK_USER_0 && (code) <= QK_USER_31)
#define IS_MODIFIER_KEYCODE(code) ((code) >= KC_LCTL && (code) <= KC_RGUI)
#define IS_BASIC_KEYCODE(code) ((code) > 0x0002 && (code) < 0xA5)
#define IS_CONSUMER_KEYCODE(code) ((code) >= 0xA5 && (code) < 0xCD)
#define IS_SYSTEM_KEYCODE(code) ((code) >= KC_SYSTEM_POWER && (code) <= KC_SYSTEM_WAKE)
#define IS_PROGMEM_KEYCODE(code) ((code) >= 0x0100 && (code) < 0x2000)
#define IS_QK_MODS(code) ((code) >= QK_MODS && (code) <= 0x1FFF)

/* NuPhy 原厂 24 个自定义码（ansi.h 的 enum，数值 QK_KB_0 起） */
enum nuphy_custom_keycodes {
    RF_DFU = QK_KB_0,
    LNK_USB,
    LNK_RF,
    LNK_BLE1,
    LNK_BLE2,
    LNK_BLE3,
    MAC_TASK,
    MAC_SEARCH,
    MAC_VOICE,
    MAC_CONSOLE,
    MAC_PRT,
    MAC_PRTA,
    SIDE_VAI,
    SIDE_VAD,
    SIDE_MOD,
    SIDE_HUI,
    SIDE_SPI,
    SIDE_SPD,
    DEV_RESET,
    SLEEP_MODE,
    BAT_SHOW,
    MAC_DND,
    BAT_NUM,
    RGB_TEST,
    NUPHY_CUSTOM_END
};

/* ------------------------------------------------------------------ */
/* 报告结构（6KRO 键盘报告 + 鼠标 + 消费键）                            */
/* ------------------------------------------------------------------ */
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

extern report_keyboard_t keyboard_report;
extern report_keyboard_t *keyboard_report_ptr;
extern report_mouse_t     mouse_report;

/* ------------------------------------------------------------------ */
/* 层状态                                                              */
/* ------------------------------------------------------------------ */
typedef uint32_t layer_state_t;
#if defined(LAYER_STATE_32BIT)
typedef uint32_t layer_state_internal_t;
#else
typedef uint32_t layer_state_internal_t;
#endif

extern layer_state_t layer_state;
extern layer_state_t default_layer_state;
extern uint8_t       default_layer;

uint8_t get_highest_layer(layer_state_t state);
layer_state_t layer_state_set(layer_state_t state);
layer_state_t layer_state_set_kb(layer_state_t state);
void          layer_on(uint8_t layer);
void          layer_off(uint8_t layer);
void          layer_move(uint8_t layer);
void          layer_clear(void);
void          default_layer_set(layer_state_t state);
bool          layer_is_on(uint8_t layer);

#define biton(bit) ((bit) ? 1 : 0)
static inline layer_state_t biton32(layer_state_t s) { return s; }
static inline layer_state_t bitoff(layer_state_t s, uint8_t bit) { return s & ~(layer_state_t)(1UL << bit); }
static inline bool bitisset(layer_state_t s, uint8_t bit) { return (s & (1UL << bit)) != 0; }

/* ------------------------------------------------------------------ */
/* 修饰 API（强/弱修饰；本身不发报告，与 QMK 一致）                      */
/* ------------------------------------------------------------------ */
uint8_t get_mods(void);
uint8_t get_weak_mods(void);
uint8_t get_oneshot_mods(void);
void    add_mods(uint8_t mods);
void    del_mods(uint8_t mods);
void    set_mods(uint8_t mods);
void    clear_mods(void);
void    add_weak_mods(uint8_t mods);
void    del_weak_mods(uint8_t mods);
void    set_weak_mods(uint8_t mods);
void    clear_weak_mods(void);
void    register_mods(uint8_t mods);
void    unregister_mods(uint8_t mods);

/* ------------------------------------------------------------------ */
/* 发键 API                                                            */
/* ------------------------------------------------------------------ */
void add_key(uint16_t keycode);
void del_key(uint16_t keycode);
void clear_keys(void);
void send_keyboard_report(void);
void register_code(uint16_t keycode);
void unregister_code(uint16_t keycode);
void register_code16(uint16_t keycode);
void unregister_code16(uint16_t keycode);
void tap_code(uint16_t keycode);
void tap_code16(uint16_t keycode);
void tap_code_delay(uint16_t keycode, uint16_t delay);
void send_string(const char *str);
void send_char(char c);
void wait_ms(uint16_t ms);
void wait_us(uint32_t us);
void wait_us_ms(uint32_t us);

/* 宿主发送回调（真机是 host.c；这里落到帧日志） */
void host_keyboard_send_report(report_keyboard_t *report);
void host_mouse_send(report_mouse_t *report);
void host_consumer_send(uint16_t usage);
void host_system_send(uint16_t usage);

/* ------------------------------------------------------------------ */
/* 鼠标（mousekey 兼容层）                                              */
/* ------------------------------------------------------------------ */
void mousekey_on(uint16_t kc);
void mousekey_off(uint16_t kc);
void mousekey_send(void);
void mousekey_clear(void);

/* ------------------------------------------------------------------ */
/* 定时器（32 位虚拟时钟，可注入回绕）                                  */
/* ------------------------------------------------------------------ */
uint32_t timer_read32(void);
uint16_t timer_read(void);
uint32_t timer_elapsed32(uint32_t last);
uint16_t timer_elapsed(uint16_t last);
void     timer_init(void);

/* ------------------------------------------------------------------ */
/* 矩阵（去抖前 raw_matrix 可读；真机是 quantum/matrix_common.c:22 全局） */
/* ------------------------------------------------------------------ */
extern bool g_raw_available;
extern matrix_row_t raw_matrix[MATRIX_ROWS];
extern matrix_row_t matrix[MATRIX_ROWS];
matrix_row_t       matrix_get_row(uint8_t row);
bool               matrix_is_on(uint8_t row, uint8_t col);

/* ------------------------------------------------------------------ */
/* 键图内省（对应 quantum/keymap_introspection.h）                      */
/* ------------------------------------------------------------------ */
uint8_t  keymap_layer_count_raw(void);
uint8_t  keymap_layer_count(void);
uint16_t keycode_at_keymap_location_raw(uint8_t layer, uint8_t row, uint8_t col);
uint16_t keycode_at_keymap_location(uint8_t layer, uint8_t row, uint8_t col);
uint16_t keymap_key_to_keycode(uint8_t layer, keypos_t key);

/* ------------------------------------------------------------------ */
/* RGB 矩阵（只保留状态灯需要的最小面）                                 */
/* ------------------------------------------------------------------ */
#define RGB_MATRIX_LED_COUNT 85
void    rgb_matrix_set_color(int index, uint8_t r, uint8_t g, uint8_t b);
void    rgb_matrix_set_color_all(uint8_t r, uint8_t g, uint8_t b);
uint8_t rgb_matrix_get_val(void);
uint8_t rgb_matrix_get_hue(void);
uint8_t rgb_matrix_get_sat(void);
void    rgb_matrix_sethsv(uint8_t h, uint8_t s, uint8_t v);
void    rgb_matrix_sethsv_noeeprom(uint8_t h, uint8_t s, uint8_t v);
bool    rgb_matrix_is_enabled(void);
void    rgb_matrix_toggle(void);
void    rgb_matrix_enable(void);
void    rgb_matrix_disable(void);
uint8_t rgb_matrix_get_mode(void);

/* 驱动程序钩子：主循环按帧调用（测试可主动调用） */
bool rgb_matrix_indicators_kb(void);
bool rgb_matrix_indicators_user(void);
void rgb_matrix_indicators_advanced_kb(uint8_t led_min, uint8_t led_max);

/* ------------------------------------------------------------------ */
/* EEPROM / VIA 最小面（运行期状态不落 EEPROM，这里只保证可编译）        */
/* ------------------------------------------------------------------ */
typedef struct {
    uint32_t magic;
    uint32_t layer_state;
    uint32_t default_layer;
    uint8_t  rgb_mode;
    uint8_t  rgb_val;
    uint8_t  retain0;
    uint8_t  retain1;
    uint32_t reserved;
} eeprom_core_t;

#define EECONFIG_USER_DATA_SIZE 8
void    eeconfig_init(void);
uint8_t eeconfig_read_user_byte_eeprom(void);
void    eeconfig_update_user_datablock(void *data, uint32_t size);
void    eeconfig_read_user_datablock(void *data, uint32_t size);

/* ------------------------------------------------------------------ */
/* 宿主/键盘状态查询                                                    */
/* ------------------------------------------------------------------ */
bool is_keyboard_master(void);
bool is_keyboard_left(void);
bool keyboard_is_nkro(void);
void clear_keyboard(void);
void clear_mods_and_keys(void);

/* ------------------------------------------------------------------ */
/* 弱钩子（实现提供强符号覆盖；测试据此判断“实现是否真的存在”）          */
/* ------------------------------------------------------------------ */
bool process_record_user(uint16_t keycode, keyrecord_t *record);
void matrix_scan_user(void);
void keyboard_post_init_user(void);
layer_state_t layer_state_set_user(layer_state_t state);
bool rgb_matrix_indicators_user(void);
void housekeeping_task_user(void);
void suspend_wakeup_init_user(void);

bool process_record_kb(uint16_t keycode, keyrecord_t *record);

/* 弱钩子命中标志（见 stub/weak.c） */
extern bool g_weak_user_hook_used;      /* process_record_user 未实现 */
extern bool g_weak_scan_hook_used;      /* matrix_scan_user 未实现（正常应为 true：实现不应有周期钩子） */
extern bool g_weak_init_hook_used;
extern bool g_weak_layer_hook_used;
extern bool g_weak_rgb_hook_used;

/* ------------------------------------------------------------------ */
/* 编译器/片段辅助                                                     */
/* ------------------------------------------------------------------ */
#ifndef PROGMEM
#    define PROGMEM
#endif
#ifndef PGM_P
#    define PGM_P const char *
#endif
#define pgm_read_byte(addr) (*(const uint8_t *)(addr))
#define pgm_read_word(addr) (*(const uint16_t *)(addr))
#define pgm_read_dword(addr) (*(const uint32_t *)(addr))
#define pgm_read_ptr(addr) (*(void *const *)(addr))
#define noinline __attribute__((noinline))
#define packed __attribute__((packed))
#define unused __attribute__((unused))

#include "layout_ansi_84.h"
