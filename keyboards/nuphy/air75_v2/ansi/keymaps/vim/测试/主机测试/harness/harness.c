/*
 * 主机测试夹具实现：QMK 运行时 stub + 帧记录 + 帧级断言
 *
 * 语义对照（与 QMK 核心一致）：
 *   - 层 = (layer_state | default_layer_state) 的最高置位位；自上而下找第一个非 KC_TRNS。
 *   - 按下时解析并缓存键码，抬起用缓存（不能重查层）。
 *   - process_record_user 返回 false = 已消费，短路默认处理。
 *   - 6KRO 键盘报告仅在内容变化时发送；消费/系统键 usage 变化才发；鼠标不去重。
 *   - raw_matrix（去抖前）与 matrix（去抖后）可独立注入，用于同 scan 竞态。
 *
 * 时间：虚拟时钟，32 位；wait_ms/us 会推进时钟并记录（用于发现实现里的真实延时）。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"

/* ------------------------------------------------------------------------- */
/* 全局状态                                                                   */
/* ------------------------------------------------------------------------- */
layer_state_t layer_state;
layer_state_t default_layer_state;

static report_keyboard_t h_report;
report_keyboard_t       *keyboard_report = &h_report;

static uint8_t weak_mods;
static uint8_t oneshot_mods;

report_mouse_t mouse_report;
static uint8_t mouse_buttons;
static int8_t  mouse_x, mouse_y, mouse_v, mouse_h;

matrix_row_t matrix[MATRIX_ROWS];
matrix_row_t raw_matrix[MATRIX_ROWS];

static uint32_t g_now_ms;
static uint32_t g_wait_ms_total;
static uint32_t g_wait_us_total;

#define H_MAX_FRAMES 8192
static frame_t g_frames[H_MAX_FRAMES];
static int     g_frame_count;

static uint16_t g_pressed_kc[MATRIX_ROWS][MATRIX_COLS];
static bool     g_pressed[MATRIX_ROWS][MATRIX_COLS];
static uint16_t g_last_keycode;
static bool     g_last_consumed;
static bool     g_has_impl;

/* 灯光 */
static uint8_t g_led_last[RGB_MATRIX_LED_COUNT][3];
static bool    g_led_written[RGB_MATRIX_LED_COUNT];
static uint8_t g_led_val = 128;
static bool    g_led_user_ok;
static bool    g_led_user_defined;

/* 断言失败计数 */
static int g_fail_count;
static int g_expect_cursor;

const char *h_case_id;

/* ------------------------------------------------------------------------- */
/* 失败记录                                                                   */
/* ------------------------------------------------------------------------- */
void h_fail(const char *fmt, ...) {
    va_list ap;
    g_fail_count++;
    printf("    [FAIL] ");
    if (h_case_id) printf("%s: ", h_case_id);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

int h_fail_count(void) { return g_fail_count; }

/* ------------------------------------------------------------------------- */
/* 主机报告                                                                   */
/* ------------------------------------------------------------------------- */
static bool report_equal(const report_keyboard_t *a, const report_keyboard_t *b) {
    return a->mods == b->mods && memcmp(a->keys, b->keys, sizeof(a->keys)) == 0;
}

static report_keyboard_t g_last_sent;
static bool              g_last_sent_valid;

static void frame_push_kbd(const report_keyboard_t *r) {
    if (g_frame_count >= H_MAX_FRAMES) return;
    frame_t *f = &g_frames[g_frame_count++];
    memset(f, 0, sizeof(*f));
    f->type = FRAME_KBD;
    f->mods = r->mods;
    memcpy(f->keys, r->keys, sizeof(f->keys));
}

void host_keyboard_send(report_keyboard_t *report) {
    if (g_last_sent_valid && report_equal(report, &g_last_sent)) return;
    g_last_sent     = *report;
    g_last_sent_valid = true;
    frame_push_kbd(report);
}

static uint16_t g_last_consumer;
static uint16_t g_last_system;

void host_consumer_send(uint16_t usage) {
    if (usage == g_last_consumer) return;
    g_last_consumer = usage;
    if (g_frame_count >= H_MAX_FRAMES) return;
    frame_t *f = &g_frames[g_frame_count++];
    memset(f, 0, sizeof(*f));
    f->type  = FRAME_CONSUMER;
    f->usage = usage;
}

void host_system_send(uint16_t usage) {
    if (usage == g_last_system) return;
    g_last_system = usage;
    if (g_frame_count >= H_MAX_FRAMES) return;
    frame_t *f = &g_frames[g_frame_count++];
    memset(f, 0, sizeof(*f));
    f->type  = FRAME_SYSTEM;
    f->usage = usage;
}

void send_keyboard_report(void) {
    report_keyboard_t tmp = *keyboard_report;
    tmp.mods |= (uint8_t)(weak_mods | oneshot_mods);
    host_keyboard_send(&tmp);
}

void host_mouse_send(report_mouse_t *report) {
    if (g_frame_count >= H_MAX_FRAMES) return;
    frame_t *f = &g_frames[g_frame_count++];
    memset(f, 0, sizeof(*f));
    f->type    = FRAME_MOUSE;
    f->buttons = report->buttons;
    f->x       = report->x;
    f->y       = report->y;
    f->v       = report->v;
    f->h       = report->h;
}

led_t host_keyboard_led_state(void) {
    led_t l = {0};
    return l;
}

/* ------------------------------------------------------------------------- */
/* 6KRO 键表操作                                                              */
/* ------------------------------------------------------------------------- */
static int key_index(uint8_t key) {
    for (int i = 0; i < 6; i++)
        if (keyboard_report->keys[i] == key) return i;
    return -1;
}

bool is_key_pressed(uint8_t key) { return key_index(key) >= 0; }

void add_key(uint8_t key) {
    if (key == 0) return;
    if (is_key_pressed(key)) return;
    for (int i = 0; i < 6; i++) {
        if (keyboard_report->keys[i] == 0) {
            keyboard_report->keys[i] = key;
            /* 排序（QMK 报告按键有序，便于比较） */
            for (int j = i; j > 0 && keyboard_report->keys[j - 1] > keyboard_report->keys[j]; j--) {
                uint8_t t = keyboard_report->keys[j];
                keyboard_report->keys[j] = keyboard_report->keys[j - 1];
                keyboard_report->keys[j - 1] = t;
            }
            return;
        }
    }
}

void del_key(uint8_t key) {
    int i = key_index(key);
    if (i < 0) return;
    for (; i < 5; i++) keyboard_report->keys[i] = keyboard_report->keys[i + 1];
    keyboard_report->keys[5] = 0;
}

void clear_keys(void) { memset(keyboard_report->keys, 0, sizeof(keyboard_report->keys)); }

/* ------------------------------------------------------------------------- */
/* 修饰                                                                       */
/* ------------------------------------------------------------------------- */
uint8_t get_mods(void) { return keyboard_report->mods; }
void    add_mods(uint8_t mods) { keyboard_report->mods |= mods; }
void    del_mods(uint8_t mods) { keyboard_report->mods &= (uint8_t)~mods; }
void    set_mods(uint8_t mods) { keyboard_report->mods = mods; }
void    clear_mods(void) { keyboard_report->mods = 0; }

uint8_t get_weak_mods(void) { return weak_mods; }
void    add_weak_mods(uint8_t mods) { weak_mods |= mods; }
void    del_weak_mods(uint8_t mods) { weak_mods &= (uint8_t)~mods; }
void    set_weak_mods(uint8_t mods) { weak_mods = mods; }
void    clear_weak_mods(void) { weak_mods = 0; }

uint8_t get_oneshot_mods(void) { return oneshot_mods; }
void    add_oneshot_mods(uint8_t mods) { oneshot_mods |= mods; }
void    del_oneshot_mods(uint8_t mods) { oneshot_mods &= (uint8_t)~mods; }
void    set_oneshot_mods(uint8_t mods) { oneshot_mods = mods; }
void    clear_oneshot_mods(void) { oneshot_mods = 0; }

/* ------------------------------------------------------------------------- */
/* 鼠标                                                                       */
/* ------------------------------------------------------------------------- */
void mousekey_on(uint8_t code) {
    switch (code) {
        case MS_UP: mouse_y += 1; break;
        case MS_DOWN: mouse_y -= 1; break;
        case MS_LEFT: mouse_x -= 1; break;
        case MS_RGHT: mouse_x += 1; break;
        case MS_BTN1: mouse_buttons |= 0x01; break;
        case MS_BTN2: mouse_buttons |= 0x02; break;
        case MS_BTN3: mouse_buttons |= 0x04; break;
        case MS_BTN4: mouse_buttons |= 0x08; break;
        case MS_BTN5: mouse_buttons |= 0x10; break;
        case MS_BTN6: mouse_buttons |= 0x20; break;
        case MS_BTN7: mouse_buttons |= 0x40; break;
        case MS_BTN8: mouse_buttons |= 0x80; break;
        case MS_WHLU: mouse_v += 1; break;
        case MS_WHLD: mouse_v -= 1; break;
        case MS_WHLL: mouse_h -= 1; break;
        case MS_WHLR: mouse_h += 1; break;
        default: break;
    }
}

void mousekey_off(uint8_t code) {
    switch (code) {
        case MS_UP: if (mouse_y > 0) mouse_y = 0; break;
        case MS_DOWN: if (mouse_y < 0) mouse_y = 0; break;
        case MS_LEFT: if (mouse_x > 0) mouse_x = 0; break;
        case MS_RGHT: if (mouse_x < 0) mouse_x = 0; break;
        case MS_BTN1: mouse_buttons &= (uint8_t)~0x01; break;
        case MS_BTN2: mouse_buttons &= (uint8_t)~0x02; break;
        case MS_BTN3: mouse_buttons &= (uint8_t)~0x04; break;
        case MS_BTN4: mouse_buttons &= (uint8_t)~0x08; break;
        case MS_BTN5: mouse_buttons &= (uint8_t)~0x10; break;
        case MS_BTN6: mouse_buttons &= (uint8_t)~0x20; break;
        case MS_BTN7: mouse_buttons &= (uint8_t)~0x40; break;
        case MS_BTN8: mouse_buttons &= (uint8_t)~0x80; break;
        case MS_WHLU: if (mouse_v > 0) mouse_v = 0; break;
        case MS_WHLD: if (mouse_v < 0) mouse_v = 0; break;
        case MS_WHLL: mouse_h += 1; break;
        case MS_WHLR: mouse_h -= 1; break;
        default: break;
    }
}

void mousekey_clear(void) {
    mouse_buttons = 0;
    mouse_x = mouse_y = mouse_v = mouse_h = 0;
    mouse_report.buttons = 0;
    mouse_report.x = mouse_report.y = mouse_report.v = mouse_report.h = 0;
}

void mousekey_send(void) {
    mouse_report.buttons = mouse_buttons;
    mouse_report.x       = mouse_x;
    mouse_report.y       = mouse_y;
    mouse_report.v       = mouse_v;
    mouse_report.h       = mouse_h;
    host_mouse_send(&mouse_report);
    mouse_x = mouse_y = mouse_v = mouse_h = 0;
}

bool mousekey_has_activity(void) { return mouse_buttons || mouse_x || mouse_y || mouse_v || mouse_h; }

void register_mouse(uint8_t mouse_keycode, bool pressed) {
    if (pressed) mousekey_on(mouse_keycode);
    else mousekey_off(mouse_keycode);
    mousekey_send();
}

/* ------------------------------------------------------------------------- */
/* 发键原语（与 QMK action.c / quantum.c 对齐）                                */
/* ------------------------------------------------------------------------- */
void register_mods(uint8_t mods) {
    add_mods(mods);
    send_keyboard_report();
}
void unregister_mods(uint8_t mods) {
    del_mods(mods);
    send_keyboard_report();
}
void register_weak_mods(uint8_t mods) {
    add_weak_mods(mods);
    send_keyboard_report();
}
void unregister_weak_mods(uint8_t mods) {
    del_weak_mods(mods);
    send_keyboard_report();
}

void register_code(uint8_t code) {
    if (code == KC_NO) return;
    if (IS_BASIC_KEYCODE(code)) {
        if (is_key_pressed(code)) { /* QMK：同键码不同修饰时强制重发按下 */
            del_key(code);
            send_keyboard_report();
        }
        add_key(code);
        send_keyboard_report();
    } else if (IS_MODIFIER_KEYCODE(code)) {
        add_mods(MOD_BIT(code));
        send_keyboard_report();
    } else if (IS_SYSTEM_KEYCODE(code)) {
        host_system_send(KEYCODE2SYSTEM(code));
    } else if (IS_CONSUMER_KEYCODE(code)) {
        host_consumer_send(KEYCODE2CONSUMER(code));
    } else if (IS_MOUSE_KEYCODE(code)) {
        register_mouse(code, true);
    }
}

void unregister_code(uint8_t code) {
    if (code == KC_NO) return;
    if (IS_BASIC_KEYCODE(code)) {
        del_key(code);
        send_keyboard_report();
    } else if (IS_MODIFIER_KEYCODE(code)) {
        del_mods(MOD_BIT(code));
        send_keyboard_report();
    } else if (IS_SYSTEM_KEYCODE(code)) {
        host_system_send(0);
    } else if (IS_CONSUMER_KEYCODE(code)) {
        host_consumer_send(0);
    } else if (IS_MOUSE_KEYCODE(code)) {
        register_mouse(code, false);
    }
}

static void do_code16(uint16_t code, void (*fn)(uint8_t)) {
    uint8_t mods = (uint8_t)(code >> 8);
    if (mods) fn(mods);
}

void register_code16(uint16_t code) {
    if (IS_MODIFIER_KEYCODE(code) || code == KC_NO) {
        do_code16(code, add_mods);
    } else {
        do_code16(code, add_weak_mods);
    }
    register_code((uint8_t)code);
}

void unregister_code16(uint16_t code) {
    if (IS_MODIFIER_KEYCODE(code) || code == KC_NO) {
        do_code16(code, del_mods);
    } else {
        do_code16(code, del_weak_mods);
    }
    unregister_code((uint8_t)code);
}

void wait_ms(uint16_t ms) {
    g_wait_ms_total += ms;
    g_now_ms += ms;
}

void wait_us(uint32_t us) {
    g_wait_us_total += us;
    g_now_ms += us / 1000;
}

void tap_code(uint8_t code) {
    register_code(code);
    wait_ms(8); /* TAP_CODE_DELAY=8（本键盘 config.h） */
    unregister_code(code);
}

void tap_code16(uint16_t code) {
    register_code16(code);
    wait_ms(8);
    unregister_code16(code);
}

void tap_code_delay(uint8_t code, uint16_t delay) {
    register_code(code);
    wait_ms(delay);
    unregister_code(code);
}

void tap_code16_delay(uint16_t code, uint16_t delay) {
    register_code16(code);
    wait_ms(delay);
    unregister_code16(code);
}

void clear_keyboard(void) {
    clear_keys();
    clear_mods();
    clear_weak_mods();
    clear_oneshot_mods();
    send_keyboard_report();
    mousekey_clear();
    mousekey_send();
}

void clear_keyboard_but_mods(void) {
    clear_keys();
    send_keyboard_report();
}

void clear_keyboard_but_mods_and_keys(void) {
    clear_weak_mods();
    clear_oneshot_mods();
    send_keyboard_report();
}

/* ------------------------------------------------------------------------- */
/* 层                                                                         */
/* ------------------------------------------------------------------------- */
uint8_t get_highest_layer(layer_state_t state) {
    for (int i = (int)(sizeof(layer_state_t) * 8) - 1; i >= 0; i--) {
        if (state & ((layer_state_t)1 << i)) return (uint8_t)i;
    }
    return 0;
}

bool layer_state_cmp(layer_state_t state, uint8_t layer) { return (state & ((layer_state_t)1 << layer)) != 0; }

__attribute__((weak)) layer_state_t layer_state_set_kb(layer_state_t state) { return state; }
__attribute__((weak)) layer_state_t layer_state_set_user(layer_state_t state) { return state; }
__attribute__((weak)) layer_state_t default_layer_state_set_kb(layer_state_t state) { return state; }
__attribute__((weak)) layer_state_t default_layer_state_set_user(layer_state_t state) { return state; }

void layer_state_set(layer_state_t state) {
    state = layer_state_set_kb(state);
    state = layer_state_set_user(state);
    layer_state = state;
}

void default_layer_set(layer_state_t state) {
    state = default_layer_state_set_kb(state);
    state = default_layer_state_set_user(state);
    default_layer_state = state;
}

void default_layer_or(layer_state_t state) { default_layer_set(default_layer_state | state); }
void default_layer_and(layer_state_t state) { default_layer_set(default_layer_state & state); }
void default_layer_xor(layer_state_t state) { default_layer_set(default_layer_state ^ state); }

void layer_on(uint8_t layer) { layer_state_set(layer_state | ((layer_state_t)1 << layer)); }
void layer_off(uint8_t layer) { layer_state_set(layer_state & ~((layer_state_t)1 << layer)); }
void layer_clear(void) { layer_state_set(0); }
void layer_move(uint8_t layer) { layer_state_set((layer_state_t)1 << layer); }
void layer_invert(uint8_t layer) { layer_state_set(layer_state ^ ((layer_state_t)1 << layer)); }

uint8_t get_layer_state_count(void) {
    uint8_t n = 0;
    for (int i = 0; i < (int)(sizeof(layer_state_t) * 8); i++)
        if (layer_state & ((layer_state_t)1 << i)) n++;
    return n;
}

/* ------------------------------------------------------------------------- */
/* 键图内省                                                                   */
/* ------------------------------------------------------------------------- */
uint8_t  keymap_layer_count_raw(void) { return 16; }
uint8_t  keymap_layer_count(void) { return 16; }

uint16_t keycode_at_keymap_location_raw(uint8_t layer_num, uint8_t row, uint8_t column) {
    if (layer_num >= 16 || row >= MATRIX_ROWS || column >= MATRIX_COLS) return KC_NO;
    return keymaps[layer_num][row][column];
}

uint16_t keycode_at_keymap_location(uint8_t layer_num, uint8_t row, uint8_t column) {
    return keycode_at_keymap_location_raw(layer_num, row, column);
}

uint16_t keymap_key_to_keycode(uint8_t layer, keypos_t key) {
    return keycode_at_keymap_location_raw(layer, key.row, key.col);
}

/* ------------------------------------------------------------------------- */
/* 定时器                                                                     */
/* ------------------------------------------------------------------------- */
uint32_t timer_read32(void) { return g_now_ms; }
uint16_t timer_read(void) { return (uint16_t)(g_now_ms & 0xFFFF); }
uint32_t timer_elapsed32(uint32_t last) { return g_now_ms - last; }
uint16_t timer_elapsed(uint16_t last) { return (uint16_t)((uint16_t)g_now_ms - last); }

/* ------------------------------------------------------------------------- */
/* 矩阵                                                                       */
/* ------------------------------------------------------------------------- */
matrix_row_t matrix_get_row(uint8_t row) { return (row < MATRIX_ROWS) ? matrix[row] : 0; }
bool         matrix_is_on(uint8_t row, uint8_t col) {
    return (row < MATRIX_ROWS && col < MATRIX_COLS) && ((raw_matrix[row] >> col) & 1);
}
void matrix_read(void) {}
void matrix_scan(void) {
    if (matrix_scan_user) matrix_scan_user();
}
void matrix_init(void) {}

/* ------------------------------------------------------------------------- */
/* RGB                                                                        */
/* ------------------------------------------------------------------------- */
void rgb_matrix_set_color(int index, uint8_t red, uint8_t green, uint8_t blue) {
    if (index < 0 || index >= RGB_MATRIX_LED_COUNT) return;
    g_led_last[index][0] = red;
    g_led_last[index][1] = green;
    g_led_last[index][2] = blue;
    g_led_written[index] = true;
}

void rgb_matrix_set_color_all(uint8_t red, uint8_t green, uint8_t blue) {
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) rgb_matrix_set_color(i, red, green, blue);
}

uint8_t rgb_matrix_get_val(void) { return g_led_val; }
void    rgb_matrix_set_val(uint8_t val) { g_led_val = val; }
bool    rgb_matrix_is_enabled(void) { return true; }

/* ------------------------------------------------------------------------- */
/* 默认动作（等价 QMK process_action 的 switch）                                */
/* ------------------------------------------------------------------------- */
static void default_action(uint16_t keycode, bool pressed) {
    if (keycode > 0xFF) {
        if (IS_QK_MOMENTARY(keycode)) {
            uint8_t layer = keycode & 0x1F;
            if (pressed) layer_on(layer);
            else layer_off(layer);
        } else if (IS_QK_TO(keycode)) {
            if (pressed) layer_move(keycode & 0x1F);
        } else if (IS_QK_DEF_LAYER(keycode)) {
            if (pressed) default_layer_set((layer_state_t)1 << (keycode & 0x1F));
        } else if (IS_QK_TOGGLE_LAYER(keycode)) {
            if (pressed) layer_invert(keycode & 0x1F);
        } else if (IS_QK_ONE_SHOT_LAYER(keycode)) {
            uint8_t layer = keycode & 0x1F;
            if (pressed) layer_on(layer);
            else layer_off(layer);
        } else if (IS_QK_LAYER_TAP(keycode)) {
            uint8_t kc = keycode & 0xFF;
            if (pressed) register_code(kc);
            else unregister_code(kc);
        } else if (IS_QK_MOD_TAP(keycode)) {
            uint8_t mods = (keycode >> 8) & 0x1F;
            if (pressed) add_mods(mods);
            else del_mods(mods);
        }
        return;
    }
    if (pressed) register_code((uint8_t)keycode);
    else unregister_code((uint8_t)keycode);
}

/* ------------------------------------------------------------------------- */
/* 原厂处理链（process_record_kb 桩）                                           */
/* ------------------------------------------------------------------------- */
/* QMK 真实顺序：process_record_kb → process_record_user（false 短路）→ 原厂处理。
 * 夹具用本桩模拟 ansi.c 的「先 user、再 RF/侧灯/电量/自定义码」结构：
 * QK_KB_0..31 由原厂消费（记观测值并返回 false），不产生宿主字符帧。 */
static uint16_t g_kb_last;
static int      g_kb_count;
static bool     g_kb_last_pressed;

uint16_t h_kb_last_keycode(void) { return g_kb_last; }
int      h_kb_handled_count(void) { return g_kb_count; }
bool     h_kb_last_pressed(void) { return g_kb_last_pressed; }

bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    bool pass = true;
    if (process_record_user) pass = process_record_user(keycode, record);
    if (!pass) return false;
    if (keycode >= QK_KB_0 && keycode <= QK_KB_31) {
        g_kb_last         = keycode;
        g_kb_last_pressed = record->event.pressed;
        g_kb_count++;
        return false; /* 原厂消费：LNK / MAC / BAT / SIDE 等前缀码不出宿主 */
    }
    return true;
}

/* ------------------------------------------------------------------------- */
/* 注入                                                                       */
/* ------------------------------------------------------------------------- */
static uint16_t resolve_keycode(uint8_t row, uint8_t col) {
    layer_state_t state = layer_state | default_layer_state;
    for (int l = (int)(sizeof(layer_state_t) * 8) - 1; l >= 0; l--) {
        if (!(state & ((layer_state_t)1 << l))) continue;
        if (l >= 16) continue;
        uint16_t kc = keymaps[l][row][col];
        if (kc != KC_TRNS) return kc;
    }
    return keymaps[0][row][col];
}

static void dispatch(uint8_t row, uint8_t col, bool pressed, uint16_t keycode) {
    keyrecord_t rec;
    memset(&rec, 0, sizeof(rec));
    rec.event.key.row = row;
    rec.event.key.col = col;
    rec.event.pressed = pressed;
    rec.event.time    = (uint16_t)g_now_ms;

    bool consumed = !process_record_kb(keycode, &rec);
    if (!consumed) default_action(keycode, pressed);
    g_last_consumed = consumed;
    g_last_keycode  = keycode;
    if (getenv("H_TRACE"))
        printf("    [trace] (%u,%u) %s kc=0x%04X consumed=%d layer=0x%08X default=0x%08X\n", row, col,
               pressed ? "↓" : "↑", keycode, consumed, (unsigned)layer_state, (unsigned)default_layer_state);
}

void h_press(uint8_t row, uint8_t col) {
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) {
        h_fail("矩阵位置越界 (%u,%u)", row, col);
        return;
    }
    matrix[row] |= (matrix_row_t)1 << col;
    raw_matrix[row] |= (matrix_row_t)1 << col;
    uint16_t kc = resolve_keycode(row, col);
    g_pressed_kc[row][col] = kc;
    g_pressed[row][col]    = true;
    dispatch(row, col, true, kc);
}

void h_release(uint8_t row, uint8_t col) {
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) {
        h_fail("矩阵位置越界 (%u,%u)", row, col);
        return;
    }
    matrix[row] &= (matrix_row_t)~((matrix_row_t)1 << col);
    raw_matrix[row] &= (matrix_row_t)~((matrix_row_t)1 << col);
    uint16_t kc = g_pressed[row][col] ? g_pressed_kc[row][col] : resolve_keycode(row, col);
    g_pressed[row][col] = false;
    dispatch(row, col, false, kc);
}

void h_tap(uint8_t row, uint8_t col) {
    h_press(row, col);
    h_release(row, col);
}

void h_tap_n(uint8_t row, uint8_t col, int n) {
    for (int i = 0; i < n; i++) h_tap(row, col);
}

void h_raw_set(uint8_t row, uint8_t col, bool on) {
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) return;
    if (on) raw_matrix[row] |= (matrix_row_t)1 << col;
    else raw_matrix[row] &= (matrix_row_t)~((matrix_row_t)1 << col);
}

void h_matrix_set(uint8_t row, uint8_t col, bool on) {
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) return;
    if (on) matrix[row] |= (matrix_row_t)1 << col;
    else matrix[row] &= (matrix_row_t)~((matrix_row_t)1 << col);
}

void h_clear_matrix(void) {
    memset(matrix, 0, sizeof(matrix));
    memset(raw_matrix, 0, sizeof(raw_matrix));
    memset(g_pressed, 0, sizeof(g_pressed));
}

bool h_pressed(uint8_t row, uint8_t col) {
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) return false;
    return (raw_matrix[row] >> col) & 1;
}

uint16_t h_last_keycode(void) { return g_last_keycode; }
bool     h_last_consumed(void) { return g_last_consumed; }
bool     h_impl_present(void) { return g_has_impl; }

void h_probe_keycode(uint16_t keycode, bool pressed) { default_action(keycode, pressed); }

void h_dispatch_keycode(uint8_t row, uint8_t col, uint16_t keycode, bool pressed) {
    dispatch(row, col, pressed, keycode);
}

/* ------------------------------------------------------------------------- */
/* 帧访问与格式化                                                             */
/* ------------------------------------------------------------------------- */
int            h_mark(void) { return g_frame_count; }
int            h_frame_count(void) { return g_frame_count; }
const frame_t *h_frame(int index) {
    if (index < 0 || index >= g_frame_count) return NULL;
    return &g_frames[index];
}
void h_frames_clear(void) { g_frame_count = 0; }

uint8_t h_host_mods(void) { return g_last_sent.mods; }

bool h_key_down(uint8_t kc) { return is_key_pressed(kc); }

int h_mouse_v(void) { return mouse_v; }

uint8_t h_mouse_buttons(void) { return mouse_buttons; }

const char *h_frame_str(const frame_t *f, char *buf, int bufsz) {
    if (!f) {
        snprintf(buf, bufsz, "<null>");
        return buf;
    }
    switch (f->type) {
        case FRAME_KBD: {
            int n = 0;
            n += snprintf(buf + n, bufsz - n, "KBD mods=0x%02X keys=[", f->mods);
            for (int i = 0; i < 6 && f->keys[i]; i++) n += snprintf(buf + n, bufsz - n, "%s0x%02X", i ? "," : "", f->keys[i]);
            snprintf(buf + n, bufsz - n, "]");
            break;
        }
        case FRAME_CONSUMER: snprintf(buf, bufsz, "CONSUMER 0x%02X", f->usage); break;
        case FRAME_SYSTEM: snprintf(buf, bufsz, "SYSTEM 0x%02X", f->usage); break;
        case FRAME_MOUSE:
            snprintf(buf, bufsz, "MOUSE btn=0x%02X x=%d y=%d v=%d h=%d", f->buttons, f->x, f->y, f->v, f->h);
            break;
        default: snprintf(buf, bufsz, "?"); break;
    }
    return buf;
}

/* ------------------------------------------------------------------------- */
/* 期望解析                                                                   */
/* ------------------------------------------------------------------------- */
typedef struct {
    const char *name;
    uint16_t    kc;
} kc_name_t;

static const kc_name_t KC_NAMES[] = {
    {"ESC", KC_ESC}, {"ESCAPE", KC_ESC}, {"ENTER", KC_ENTER}, {"ENT", KC_ENTER},
    {"TAB", KC_TAB}, {"SPC", KC_SPC}, {"SPACE", KC_SPC}, {"BSPC", KC_BSPC},
    {"DELETE", KC_DELETE}, {"DEL", KC_DELETE}, {"INS", KC_INS}, {"INSERT", KC_INS},
    {"HOME", KC_HOME}, {"END", KC_END}, {"PGUP", KC_PGUP}, {"PGDN", KC_PGDN},
    {"LEFT", KC_LEFT}, {"RIGHT", KC_RGHT}, {"UP", KC_UP}, {"DOWN", KC_DOWN},
    {"GRAVE", KC_GRAVE}, {"GRV", KC_GRAVE}, {"CAPS", KC_CAPS},
    {"MINS", KC_MINS}, {"EQL", KC_EQL}, {"COMM", KC_COMM}, {"DOT", KC_DOT},
    {"SLSH", KC_SLSH}, {"SCLN", KC_SCLN}, {"QUOT", KC_QUOT},
    {"LBRC", KC_LBRC}, {"RBRC", KC_RBRC}, {"BSLS", KC_BSLS},
    {"F1", KC_F1}, {"F2", KC_F2}, {"F3", KC_F3}, {"F4", KC_F4},
    {"F5", KC_F5}, {"F6", KC_F6}, {"F7", KC_F7}, {"F8", KC_F8},
    {"F9", KC_F9}, {"F10", KC_F10}, {"F11", KC_F11}, {"F12", KC_F12},
    {"PSCR", KC_PSCR}, {"MUTE", KC_MUTE}, {"VOLD", KC_VOLD}, {"VOLU", KC_VOLU},
    {"BRIU", KC_BRIU}, {"BRID", KC_BRID}, {"MPRV", KC_MPRV}, {"MPLY", KC_MPLY},
    {"MNXT", KC_MNXT},
    {"A", KC_A}, {"B", KC_B}, {"C", KC_C}, {"D", KC_D}, {"E", KC_E}, {"F", KC_F},
    {"G", KC_G}, {"H", KC_H}, {"I", KC_I}, {"J", KC_J}, {"K", KC_K}, {"L", KC_L},
    {"M", KC_M}, {"N", KC_N}, {"O", KC_O}, {"P", KC_P}, {"Q", KC_Q}, {"R", KC_R},
    {"S", KC_S}, {"T", KC_T}, {"U", KC_U}, {"V", KC_V}, {"W", KC_W}, {"X", KC_X},
    {"Y", KC_Y}, {"Z", KC_Z},
    {"1", KC_1}, {"2", KC_2}, {"3", KC_3}, {"4", KC_4}, {"5", KC_5},
    {"6", KC_6}, {"7", KC_7}, {"8", KC_8}, {"9", KC_9}, {"0", KC_0},
    {NULL, 0},
};

static int name_to_kc(const char *name) {
    for (int i = 0; KC_NAMES[i].name; i++) {
        if (strcmp(KC_NAMES[i].name, name) == 0) return KC_NAMES[i].kc;
    }
    return -1;
}

static uint8_t mod_name_to_bit(const char *name) {
    if (!strcmp(name, "LCTL")) return MOD_BIT_LCTRL;
    if (!strcmp(name, "LSFT")) return MOD_BIT_LSHIFT;
    if (!strcmp(name, "LALT")) return MOD_BIT_LALT;
    if (!strcmp(name, "LGUI")) return MOD_BIT_LGUI;
    if (!strcmp(name, "RCTL")) return MOD_BIT_RCTRL;
    if (!strcmp(name, "RSFT")) return MOD_BIT_RSHIFT;
    if (!strcmp(name, "RALT")) return MOD_BIT_RALT;
    if (!strcmp(name, "RGUI")) return MOD_BIT_RGUI;
    return 0;
}

static bool frame_is_key_press(const frame_t *f) {
    if (f->type == FRAME_KBD) return f->keys[0] != 0;
    if (f->type == FRAME_CONSUMER) return f->usage != 0;
    if (f->type == FRAME_SYSTEM) return f->usage != 0;
    if (f->type == FRAME_MOUSE) return f->buttons || f->x || f->y || f->v || f->h;
    return false;
}

/* 鼠标 token 判定 */
static bool mouse_token_match(const char *tok, const frame_t *f) {
    if (f->type != FRAME_MOUSE) return false;
    if (!strcmp(tok, "MS_LEFT")) return f->x < 0;
    if (!strcmp(tok, "MS_RGHT")) return f->x > 0;
    if (!strcmp(tok, "MS_UP")) return f->y > 0;
    if (!strcmp(tok, "MS_DOWN")) return f->y < 0;
    if (!strcmp(tok, "MS_WHLU")) return f->v > 0;
    if (!strcmp(tok, "MS_WHLD")) return f->v < 0;
    if (!strcmp(tok, "MS_BTN1")) return (f->buttons & 0x01) != 0;
    if (!strcmp(tok, "MS_BTN2")) return (f->buttons & 0x02) != 0;
    if (!strcmp(tok, "MS_BTN3")) return (f->buttons & 0x04) != 0;
    if (!strcmp(tok, "MS_BTN1_UP")) return (f->buttons & 0x01) == 0 && f->type == FRAME_MOUSE;
    if (!strcmp(tok, "MS_BTN2_UP")) return (f->buttons & 0x02) == 0;
    return false;
}

/* 解析一个 token，返回：0=键盘和弦/单键，1=纯修饰，2=鼠标，-1=错误 */
typedef struct {
    int      kind;
    uint8_t  mods;
    uint16_t kc;
} token_t;

static int parse_token(const char *tok_in, token_t *out, char *err, int errsz) {
    char buf[128];
    snprintf(buf, sizeof(buf), "%s", tok_in);
    memset(out, 0, sizeof(*out));

    /* 鼠标 token 先处理 */
    const char *mouse_names[] = {"MS_LEFT", "MS_RGHT", "MS_UP", "MS_DOWN", "MS_WHLU", "MS_WHLD",
                                 "MS_BTN1", "MS_BTN2", "MS_BTN3", "MS_BTN1_UP", "MS_BTN2_UP", NULL};
    for (int i = 0; mouse_names[i]; i++) {
        if (!strcmp(buf, mouse_names[i])) {
            out->kind = 2;
            return 0;
        }
    }

    char *plus = strrchr(buf, '+');
    if (plus) {
        *plus = 0;
        uint8_t mods = 0;
        char   *msave = NULL;
        for (char *mn = strtok_r(buf, "+", &msave); mn; mn = strtok_r(NULL, "+", &msave)) {
            uint8_t bit = mod_name_to_bit(mn);
            if (!bit) {
                snprintf(err, errsz, "未知修饰名 %s", mn);
                return -1;
            }
            mods |= bit;
        }
        int kc = name_to_kc(plus + 1);
        if (kc < 0) {
            snprintf(err, errsz, "未知键名 %s", plus + 1);
            return -1;
        }
        out->mods = mods;
        out->kc   = (uint16_t)kc;
        out->kind = 0;
        return 0;
    }

    uint8_t mod_only = mod_name_to_bit(buf);
    if (mod_only) {
        out->kind = 1;
        out->mods = mod_only;
        return 0;
    }

    int kc = name_to_kc(buf);
    if (kc < 0) {
        snprintf(err, errsz, "未知记号 %s", buf);
        return -1;
    }
    out->kind = 0;
    out->kc   = (uint16_t)kc;
    return 0;
}

/* 在 [start,end) 中找 token 的匹配帧；返回匹配帧下标，失败返回 -1 并填 reason */
static int find_token_frame(const token_t *t, int start, int end, const char *tok, char *err, int errsz) {
    for (int i = start; i < end; i++) {
        const frame_t *f = &g_frames[i];
        if (t->kind == 1) {
            if (f->type == FRAME_KBD && f->keys[0] == 0 && f->mods == t->mods) return i;
            if (frame_is_key_press(f)) {
                char b[128];
                snprintf(err, errsz, "期望纯修饰帧 %s，先遇到 %s", tok, h_frame_str(f, b, sizeof(b)));
                return -1;
            }
            continue;
        }
        if (t->kind == 2) {
            if (mouse_token_match(tok, f)) return i;
            continue;
        }
        /* 键盘 / 消费 / 系统 */
        if (f->type == FRAME_KBD) {
            if (f->keys[0] == 0) continue; /* 松开帧 / 纯修饰帧 */
            if (f->keys[1] != 0) {
                char b[128];
                snprintf(err, errsz, "期望 %s（单键和弦），遇到多键帧 %s", tok, h_frame_str(f, b, sizeof(b)));
                return -1;
            }
            if (f->keys[0] == t->kc && f->mods == t->mods) return i;
            char b[128];
            snprintf(err, errsz, "期望 %s，遇到 %s", tok, h_frame_str(f, b, sizeof(b)));
            return -1;
        }
        if (f->type == FRAME_CONSUMER || f->type == FRAME_SYSTEM) {
            if (t->kc && IS_CONSUMER_KEYCODE(t->kc) && f->type == FRAME_CONSUMER && f->usage == KEYCODE2CONSUMER(t->kc)) return i;
            if (t->kc && IS_SYSTEM_KEYCODE(t->kc) && f->type == FRAME_SYSTEM && f->usage == KEYCODE2SYSTEM(t->kc)) return i;
            continue; /* 允许消费键释放帧（usage=0） */
        }
        if (f->type == FRAME_MOUSE) continue;
    }
    snprintf(err, errsz, "未找到期望帧 %s（共 %d 帧）", tok, end);
    return -1;
}

void h_expect_since(int mark, const char *spec) {
    char work[2048];
    snprintf(work, sizeof(work), "%s", spec);
    int cursor = mark;
    int end    = g_frame_count;
    char *save = NULL;

    if (mark < 0) mark = 0;
    if (mark > end) mark = end;

    for (char *tok = strtok_r(work, " ", &save); tok; tok = strtok_r(NULL, " ", &save)) {
        if (!strcmp(tok, "|")) continue;
        token_t t;
        char    err[256] = {0};
        if (parse_token(tok, &t, err, sizeof(err)) != 0) {
            h_fail("期望串解析失败：%s", err);
            return;
        }
        int idx = find_token_frame(&t, cursor, end, tok, err, sizeof(err));
        if (idx < 0) {
            h_fail("帧序列不符：%s", err);
            /* 打印实际帧，便于定位 */
            char b[128];
            int  shown = 0;
            for (int i = cursor; i < end && shown < 24; i++, shown++)
                printf("        实际[%d] %s\n", i, h_frame_str(&g_frames[i], b, sizeof(b)));
            return;
        }
        cursor = idx + 1;
    }

    /* 尾部：不允许还有未匹配的「按键动作帧」 */
    for (int i = cursor; i < end; i++) {
        if (frame_is_key_press(&g_frames[i])) {
            char b[128];
            h_fail("帧序列多出未期望的动作帧：%s", h_frame_str(&g_frames[i], b, sizeof(b)));
            return;
        }
    }
}

void h_expect_zero(int mark) {
    if (mark < 0) mark = 0;
    for (int i = mark; i < g_frame_count; i++) {
        if (frame_is_key_press(&g_frames[i])) {
            char b[128];
            h_fail("期望零帧，实际出现 %s", h_frame_str(&g_frames[i], b, sizeof(b)));
            return;
        }
    }
}

void h_expect_total_zero(int mark) {
    if (mark < 0) mark = 0;
    if (g_frame_count != mark) {
        char b[128];
        h_fail("期望字面零帧，实际 %d 帧（首个：%s）", g_frame_count - mark,
               h_frame_str(&g_frames[mark], b, sizeof(b)));
    }
}

void h_expect_layer(layer_state_t mask) {
    if (layer_state != mask) h_fail("层状态不符：期望 0x%08X，实际 0x%08X", (unsigned)mask, (unsigned)layer_state);
}

void h_expect_default(uint8_t layer) {
    layer_state_t mask = (layer_state_t)1 << layer;
    if (default_layer_state != mask)
        h_fail("默认层不符：期望 0x%08X，实际 0x%08X", (unsigned)mask, (unsigned)default_layer_state);
}

void h_expect_highest(uint8_t layer) {
    uint8_t got = get_highest_layer(layer_state | default_layer_state);
    if (got != layer) h_fail("最高层不符：期望 %u，实际 %u", layer, got);
}

void h_expect_consumed(bool expect_consumed) {
    if (g_last_consumed != expect_consumed)
        h_fail("消费判定不符：期望 %s，实际 %s（键码 0x%04X）", expect_consumed ? "已消费" : "未消费",
               g_last_consumed ? "已消费" : "未消费", g_last_keycode);
}

void h_expect_insert_mode(void) {
    uint8_t base = h_base_layer();
    uint8_t got  = get_highest_layer(layer_state | default_layer_state);
    if (got != base) h_fail("期望 Insert（BASE 层 %u），实际最高层 %u（layer=0x%08X default=0x%08X）", base, got,
                            (unsigned)layer_state, (unsigned)default_layer_state);
    if (layer_state & ~((layer_state_t)1 << base) & 0xFFFFFFFFu) {
        /* 允许 layer_state=0 或仅 BASE 位；出现模式层位即不符 */
        if (layer_state & ~(layer_state_t)0x1F & ~((layer_state_t)1 << base))
            h_fail("Insert 模式下层状态残留模式层位：0x%08X", (unsigned)layer_state);
    }
}

void h_expect_last_key(uint16_t kc) {
    if (g_last_keycode != kc) h_fail("最近事件键码不符：期望 0x%04X，实际 0x%04X", kc, g_last_keycode);
}

void h_expect_mouse_since(int mark, const char *spec) {
    char work[1024];
    snprintf(work, sizeof(work), "%s", spec);
    int cursor = mark, end = g_frame_count;
    char *save = NULL;
    for (char *tok = strtok_r(work, " ", &save); tok; tok = strtok_r(NULL, " ", &save)) {
        int found = -1;
        for (int i = cursor; i < end; i++) {
            if (mouse_token_match(tok, &g_frames[i])) {
                found = i;
                break;
            }
        }
        if (found < 0) {
            h_fail("未找到期望鼠标帧 %s", tok);
            return;
        }
        cursor = found + 1;
    }
}

bool h_has_chord_since(int mark, uint8_t mods, uint16_t kc) {
    for (int i = (mark < 0 ? 0 : mark); i < g_frame_count; i++) {
        const frame_t *f = &g_frames[i];
        if (f->type == FRAME_KBD && f->mods == mods && f->keys[0] == kc && f->keys[1] == 0) return true;
    }
    return false;
}

int h_count_key_press_since(int mark, uint16_t kc) {
    int n = 0;
    for (int i = (mark < 0 ? 0 : mark); i < g_frame_count; i++) {
        const frame_t *f = &g_frames[i];
        if (f->type == FRAME_KBD && f->keys[0] == kc && f->keys[1] == 0) n++;
    }
    return n;
}

int h_find_chord_index(int mark, uint8_t mods, uint16_t kc) {
    for (int i = (mark < 0 ? 0 : mark); i < g_frame_count; i++) {
        const frame_t *f = &g_frames[i];
        if (f->type == FRAME_KBD && f->mods == mods && f->keys[0] == kc && f->keys[1] == 0) return i;
    }
    return -1;
}

int h_count_consumer_since(int mark, uint16_t usage) {
    int n = 0;
    for (int i = (mark < 0 ? 0 : mark); i < g_frame_count; i++) {
        const frame_t *f = &g_frames[i];
        if (f->type == FRAME_CONSUMER && f->usage == usage) n++;
    }
    return n;
}

uint32_t h_wait_ms_total(void) { return g_wait_ms_total; }

void h_expect_auto(const char *spec) {
    if (g_expect_cursor > g_frame_count) g_expect_cursor = g_frame_count;
    h_expect_since(g_expect_cursor, spec);
    g_expect_cursor = g_frame_count;
}

void h_expect_zero_auto(void) {
    if (g_expect_cursor > g_frame_count) g_expect_cursor = g_frame_count;
    h_expect_zero(g_expect_cursor);
    g_expect_cursor = g_frame_count;
}

void h_expect_total_zero_auto(void) {
    if (g_expect_cursor > g_frame_count) g_expect_cursor = g_frame_count;
    h_expect_total_zero(g_expect_cursor);
    g_expect_cursor = g_frame_count;
}

void h_expect_mouse_auto(const char *spec) {
    if (g_expect_cursor > g_frame_count) g_expect_cursor = g_frame_count;
    h_expect_mouse_since(g_expect_cursor, spec);
    g_expect_cursor = g_frame_count;
}

void h_sync_cursor(void) { g_expect_cursor = g_frame_count; }

/* ------------------------------------------------------------------------- */
/* 灯光                                                                      */
/* ------------------------------------------------------------------------- */
extern void housekeeping_task_user(void);
void h_render(void) {
    housekeeping_task_user();
    memset(g_led_written, 0, sizeof(g_led_written));
    g_led_user_ok      = false;
    g_led_user_defined = false;
    if (rgb_matrix_indicators_user) {
        g_led_user_defined = true;
        g_led_user_ok      = rgb_matrix_indicators_user();
    }
    if (g_led_user_ok && rgb_matrix_indicators_advanced_user) {
        rgb_matrix_indicators_advanced_user(0, RGB_MATRIX_LED_COUNT);
    }
}

bool h_led_user_ok(void) { return g_led_user_defined && g_led_user_ok; }

bool h_led_last(int index, int *r, int *g, int *b) {
    if (index < 0 || index >= RGB_MATRIX_LED_COUNT) return false;
    if (r) *r = g_led_last[index][0];
    if (g) *g = g_led_last[index][1];
    if (b) *b = g_led_last[index][2];
    return g_led_written[index];
}

static int abs_i(int v) { return v < 0 ? -v : v; }

static bool color_close(int got, int want) { return abs_i(got - want) <= 12; }

/* 兼容两种亮度策略：固定基色；或 基色 x get_val()/255（下限 24） */
void h_expect_led(int index, int r, int g, int b) {
    if (!g_led_written[index]) {
        h_fail("LED %d 未被写入（期望颜色 %d,%d,%d）", index, r, g, b);
        return;
    }
    int ar = g_led_last[index][0], ag = g_led_last[index][1], ab = g_led_last[index][2];
    bool fixed = color_close(ar, r) && color_close(ag, g) && color_close(ab, b);
    int  sr = r * g_led_val / 255, sg = g * g_led_val / 255, sb = b * g_led_val / 255;
    if (r && sr < 24) sr = 24;
    if (g && sg < 24) sg = 24;
    if (b && sb < 24) sb = 24;
    bool scaled = color_close(ar, sr) && color_close(ag, sg) && color_close(ab, sb);
    if (!fixed && !scaled)
        h_fail("LED %d 颜色不符：期望 %d,%d,%d（或缩放 %d,%d,%d），实际 %d,%d,%d", index, r, g, b, sr, sg, sb,
               ar, ag, ab);
}

void h_expect_led_written(int index, bool written) {
    if (index < 0 || index >= RGB_MATRIX_LED_COUNT) return;
    if (g_led_written[index] != written)
        h_fail("LED %d 写入状态不符：期望 %s，实际 %s", index, written ? "已写" : "未写",
               g_led_written[index] ? "已写" : "未写");
}

void h_expect_led_written_only(uint32_t mask) {
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        if (g_led_written[i] && i < 32 && !((mask >> i) & 1u))
            h_fail("LED %d 不应被写入（允许集合 0x%08X）", i, mask);
    }
}

void h_expect_led_only_anchors(void) {
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        if (g_led_written[i] && i != 0 && i != 80)
            h_fail("LED %d 不应被写入（只允许状态锚点 0 与 80）", i);
    }
}

/* ------------------------------------------------------------------------- */
/* 生命周期                                                                   */
/* ------------------------------------------------------------------------- */
void h_reset(void) {
    g_frame_count = 0;
    memset(&g_last_sent, 0, sizeof(g_last_sent));
    g_last_sent_valid = false;
    memset(&h_report, 0, sizeof(h_report));
    memset(&mouse_report, 0, sizeof(mouse_report));
    mouse_buttons = 0;
    mouse_x = mouse_y = mouse_v = mouse_h = 0;
    weak_mods = oneshot_mods = 0;
    layer_state = 0;
    default_layer_state = 0;
    memset(matrix, 0, sizeof(matrix));
    memset(raw_matrix, 0, sizeof(raw_matrix));
    memset(g_pressed_kc, 0, sizeof(g_pressed_kc));
    memset(g_pressed, 0, sizeof(g_pressed));
    g_last_keycode  = KC_NO;
    g_last_consumed = false;
    g_now_ms        = 0;
    g_wait_ms_total = 0;
    g_wait_us_total = 0;
    g_last_consumer = 0;
    g_last_system   = 0;
    memset(g_led_last, 0, sizeof(g_led_last));
    memset(g_led_written, 0, sizeof(g_led_written));
    g_led_val          = 128;
    g_led_user_ok      = false;
    g_led_user_defined = false;
    g_fail_count       = 0;
    g_expect_cursor    = 0;
    g_has_impl         = (process_record_user != NULL);
}

void h_global_init(void) {
    h_reset();
    if (keyboard_post_init_user) keyboard_post_init_user();
}

void h_boot(int mac_mode) {
    h_reset();
    default_layer_state = (layer_state_t)1 << (mac_mode ? L_BASE_MAC : L_BASE_WIN);
    layer_state         = 0;
    if (keyboard_post_init_user) keyboard_post_init_user();
}

void h_set_default_layer(uint8_t layer) { default_layer_set((layer_state_t)1 << layer); }

layer_state_t h_layer_state(void) { return layer_state; }
layer_state_t h_default_layer(void) { return default_layer_state; }
layer_state_t h_effective(void) { return layer_state | default_layer_state; }
uint8_t       h_highest(void) { return get_highest_layer(layer_state | default_layer_state); }

uint8_t h_base_layer(void) { return (default_layer_state & ((layer_state_t)1 << L_BASE_WIN)) ? L_BASE_WIN : L_BASE_MAC; }
uint8_t h_fn_layer(void) { return (default_layer_state & ((layer_state_t)1 << L_BASE_WIN)) ? L_FN_WIN : L_FN_MAC; }

void     h_set_time(uint32_t ms) { g_now_ms = ms; }
void     h_advance(uint32_t ms) { g_now_ms += ms; }
uint32_t h_now(void) { return g_now_ms; }


/* ------------------------------------------------------------------------- */
/* 原厂键盘环境桩（供 vim_lights.c 的链路判断/侧灯写入链接）                    */
/* 默认 USB 已连接；侧灯写入仅记录（需要断言的用例可在此加记录）               */
/* ------------------------------------------------------------------------- */
DEV_INFO_STRUCT dev_info = { .link_mode = LINK_USB, .rf_state = RF_CONNECT };

void set_left_rgb(uint8_t r, uint8_t g, uint8_t b) { (void)r; (void)g; (void)b; }
void set_right_rgb(uint8_t r, uint8_t g, uint8_t b) { (void)r; (void)g; (void)b; }


/* 原厂 RGB API 桩：主机测试不跑真实 RGB，仅需链接（keymap 开机默认关背光调用） */
void rgb_matrix_disable_noeeprom(void) {}


/* ------------------------------------------------------------------------- */
/* Vim 状态灯平台桩：记录左侧灯写入（2026-12-05 裁决：只写左侧，主灯不写）      */
/* ------------------------------------------------------------------------- */
static int s_side_r = -1, s_side_g = -1, s_side_b = -1;
void vim_platform_side_set(uint8_t r, uint8_t g, uint8_t b) {
    s_side_r = r; s_side_g = g; s_side_b = b;
}
bool h_side_last(int *r, int *g, int *b) {
    if (s_side_r < 0) return false;
    *r = s_side_r; *g = s_side_g; *b = s_side_b;
    return true;
}

/* 原厂 RGB 启用 API 桩（keymap 的 §11.2 逻辑使用） */
void rgb_matrix_enable_noeeprom(void) {}
