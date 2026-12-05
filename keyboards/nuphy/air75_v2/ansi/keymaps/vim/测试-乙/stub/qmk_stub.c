/*
 * B 版测试代码 —— QMK 语义替身实现
 * =====================================================================
 * 只实现测试需要的 QMK 行为，语义与真机对齐（尽量照 quantum/ 的实现）：
 *
 *   层：layer_state | default_layer_state 的最高置位位；TRNS 逐层下钻；
 *       KC_NO 命中即吞；按下缓存键码，抬起用缓存（无 STRICT_LAYER_RELEASE）。
 *   报告：6KRO；键盘/消费键“变化才发”；鼠标“不去重”。
 *   修饰：register_mods 等只改状态不发报告；弱修饰/单次修饰在发送时合并。
 *   定时：32 位虚拟时钟，可由测试推进（禁真实 sleep）。
 *   灯光：记录最后一次写入的 RGB 与被写索引；kb 钩子模拟 ansi.c 的短路与 84 号置黑。
 *   自定义码：process_record_kb 先委托 process_record_user（ansi.c:445-448），
 *       放行 24 个 QK_KB_*（D-11）。
 */
#include "host_api.h"

/* ------------------------------------------------------------------ */
/* 外部：由 keymap_probe.c（目标构建）或 selftest_keymap.c 提供         */
/* ------------------------------------------------------------------ */
extern const uint8_t test_keymap_layer_count;
extern const uint16_t keymaps[][MATRIX_ROWS][MATRIX_COLS];

/* ------------------------------------------------------------------ */
/* 状态                                                               */
/* ------------------------------------------------------------------ */
layer_state_t layer_state = 0;
layer_state_t default_layer_state = 1;
uint8_t       default_layer = 0;

report_keyboard_t  keyboard_report;
report_keyboard_t *keyboard_report_ptr = &keyboard_report;
report_mouse_t     mouse_report;

bool         g_raw_available = true;
matrix_row_t raw_matrix[MATRIX_ROWS];
matrix_row_t matrix[MATRIX_ROWS];

static uint8_t  s_weak_mods;
static uint8_t  s_oneshot_mods;
static uint32_t s_clock;

static report_keyboard_t s_last_kbd;
static bool              s_have_last_kbd;
static uint16_t          s_last_consumer;
static bool              s_have_last_consumer;

/* 按下缓存：keypos → 解析后的键码 + 是否有效 */
static uint16_t s_cache_kc[MATRIX_ROWS][MATRIX_COLS];
static uint8_t  s_cache_layer[MATRIX_ROWS][MATRIX_COLS];
static bool     s_cache_valid[MATRIX_ROWS][MATRIX_COLS];

/* 灯光记录 */
static uint8_t s_led_rgb[RGB_MATRIX_LED_COUNT][3];
static bool    s_led_user_written[RGB_MATRIX_LED_COUNT];
static bool    s_led_any_written[RGB_MATRIX_LED_COUNT];
static unsigned s_led_user_write_count;
static bool    s_rgb_user_return = true;
static bool    s_rgb_user_false;
static bool    s_rgb_in_kb;
static uint8_t s_rgb_val = 128;
static uint8_t s_rgb_mode = 1;

/* 原厂自定义码观测 */
static unsigned s_custom_hits;
static uint16_t s_last_custom;

/* 弱钩子标志 */
bool g_weak_user_hook_used;
bool g_weak_scan_hook_used;
bool g_weak_init_hook_used;
bool g_weak_layer_hook_used;
bool g_weak_rgb_hook_used;

/* ------------------------------------------------------------------ */
/* 小工具                                                             */
/* ------------------------------------------------------------------ */
static uint8_t effective_mods(void) { return keyboard_report.mods | s_weak_mods | s_oneshot_mods; }

static bool kbd_equal(const report_keyboard_t *a, const report_keyboard_t *b) {
    if (a->mods != b->mods || a->reserved != b->reserved) return false;
    for (int i = 0; i < 6; i++)
        if (a->keys[i] != b->keys[i]) return false;
    return true;
}

/* ------------------------------------------------------------------ */
/* 层                                                                 */
/* ------------------------------------------------------------------ */
uint8_t get_highest_layer(layer_state_t state) {
    if (!state) return 0;
    for (int i = 31; i >= 0; i--)
        if (state & (1UL << i)) return (uint8_t)i;
    return 0;
}

layer_state_t layer_state_set_kb(layer_state_t state) { return state; }

layer_state_t layer_state_set(layer_state_t state) {
    layer_state = layer_state_set_kb(layer_state_set_user(state));
    return layer_state;
}

void layer_on(uint8_t layer) {
    layer_state_t next = layer_state | (1UL << layer);
    if (next != layer_state) layer_state_set(next);
}

void layer_off(uint8_t layer) {
    layer_state_t next = layer_state & ~(1UL << layer);
    if (next != layer_state) layer_state_set(next);
}

void layer_move(uint8_t layer) {
    layer_state_set(1UL << layer);
}

void layer_clear(void) { layer_state_set(0); }

bool layer_is_on(uint8_t layer) { return (layer_state & (1UL << layer)) != 0; }

void default_layer_set(layer_state_t state) {
    default_layer_state = state;
    default_layer        = get_highest_layer(state);
}

/* 取物理位置在“当前有效层”的键码（QMK layer_switch_get_layer 语义） */
static uint16_t switch_get_kc(keypos_t key, uint8_t *out_layer) {
    layer_state_t state = layer_state | default_layer_state;
    for (int l = 31; l >= 0; l--) {
        if (!(state & (1UL << l))) continue;
        uint16_t kc = keycode_at_keymap_location_raw((uint8_t)l, key.row, key.col);
        if (kc != KC_TRNS) {
            if (out_layer) *out_layer = (uint8_t)l;
            return kc;
        }
    }
    if (out_layer) *out_layer = get_highest_layer(default_layer_state);
    return keycode_at_keymap_location_raw(get_highest_layer(default_layer_state), key.row, key.col);
}

uint16_t keymap_key_to_keycode(uint8_t layer, keypos_t key) {
    if (layer >= test_keymap_layer_count) return KC_NO;
    if (key.row >= MATRIX_ROWS || key.col >= MATRIX_COLS) return KC_NO;
    return keymaps[layer][key.row][key.col];
}

uint8_t keymap_layer_count_raw(void) { return test_keymap_layer_count; }
uint8_t keymap_layer_count(void) { return test_keymap_layer_count; }

uint16_t keycode_at_keymap_location_raw(uint8_t layer, uint8_t row, uint8_t col) {
    if (layer >= test_keymap_layer_count) return KC_NO;
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) return KC_NO;
    return keymaps[layer][row][col];
}

uint16_t keycode_at_keymap_location(uint8_t layer, uint8_t row, uint8_t col) {
    /* 本工程 DKL=8，层 8-15 是静态层：与核心补丁 61df67af 一致地回落静态键图 */
    if (layer >= test_keymap_layer_count) return KC_NO;
    return keycode_at_keymap_location_raw(layer, row, col);
}

/* ------------------------------------------------------------------ */
/* 修饰                                                               */
/* ------------------------------------------------------------------ */
uint8_t get_mods(void) { return keyboard_report.mods; }
uint8_t get_weak_mods(void) { return s_weak_mods; }
uint8_t get_oneshot_mods(void) { return s_oneshot_mods; }
void    add_mods(uint8_t mods) { keyboard_report.mods |= mods; }
void    del_mods(uint8_t mods) { keyboard_report.mods &= ~mods; }
void    set_mods(uint8_t mods) { keyboard_report.mods = mods; }
void    clear_mods(void) { keyboard_report.mods = 0; }
void    add_weak_mods(uint8_t mods) { s_weak_mods |= mods; }
void    del_weak_mods(uint8_t mods) { s_weak_mods &= ~mods; }
void    set_weak_mods(uint8_t mods) { s_weak_mods = mods; }
void    clear_weak_mods(void) { s_weak_mods = 0; }

void register_mods(uint8_t mods) {
    add_mods(mods);
    send_keyboard_report();
}
void unregister_mods(uint8_t mods) {
    del_mods(mods);
    send_keyboard_report();
}

/* ------------------------------------------------------------------ */
/* 报告                                                               */
/* ------------------------------------------------------------------ */
void add_key(uint16_t keycode) {
    keycode &= 0xFF;
    if (keycode == 0) return;
    for (int i = 0; i < 6; i++)
        if (keyboard_report.keys[i] == keycode) return;
    for (int i = 0; i < 6; i++) {
        if (keyboard_report.keys[i] == 0) {
            keyboard_report.keys[i] = (uint8_t)keycode;
            return;
        }
    }
}

void del_key(uint16_t keycode) {
    keycode &= 0xFF;
    for (int i = 0; i < 6; i++)
        if (keyboard_report.keys[i] == keycode) keyboard_report.keys[i] = 0;
}

void clear_keys(void) { memset(keyboard_report.keys, 0, sizeof(keyboard_report.keys)); }

void clear_mods_and_keys(void) {
    keyboard_report.mods = 0;
    s_weak_mods          = 0;
    s_oneshot_mods       = 0;
    clear_keys();
}

void clear_keyboard(void) {
    clear_mods_and_keys();
    send_keyboard_report();
}

static void push_kbd_frame(const report_keyboard_t *rep) {
    uint8_t n = 0;
    uint8_t keys[6] = {0};
    for (int i = 0; i < 6; i++) {
        uint8_t k = rep->keys[i];
        if (!k) continue;
        bool dup = false;
        for (int j = 0; j < n; j++)
            if (keys[j] == k) dup = true;
        if (!dup) keys[n++] = k;
    }
    hf_note_keyboard(rep->mods, keys, n);
}

void host_keyboard_send_report(report_keyboard_t *report) {
    /* 真机 USB HID：报告内容不变则不上总线；这里同样去重，避免实现多次 flush 被算成多帧 */
    if (s_have_last_kbd && kbd_equal(report, &s_last_kbd)) return;
    s_last_kbd      = *report;
    s_have_last_kbd = true;
    push_kbd_frame(report);
}

void send_keyboard_report(void) {
    report_keyboard_t rep = keyboard_report;
    rep.mods              = effective_mods();
    host_keyboard_send_report(&rep);
}

void host_consumer_send(uint16_t usage) {
    if (s_have_last_consumer && s_last_consumer == usage) return;
    s_last_consumer     = usage;
    s_have_last_consumer = true;
    if (usage) hf_note_consumer(usage);
    else hf_note_consumer(0);
}

void host_system_send(uint16_t usage) {
    if (s_have_last_consumer && s_last_consumer == usage) return;
    s_last_consumer     = usage;
    s_have_last_consumer = true;
    if (usage) hf_note_system(usage);
    else hf_note_system(0);
}

void host_mouse_send(report_mouse_t *report) {
    hf_note_mouse(report->buttons, report->x, report->y, report->v, report->h);
    report->x = 0;
    report->y = 0;
    report->v = 0;
    report->h = 0;
}

/* ------------------------------------------------------------------ */
/* 发键                                                               */
/* ------------------------------------------------------------------ */
static uint8_t mods_from_quantum(uint8_t qmods) {
    uint8_t m = 0;
    if (qmods & 0x01) m |= MOD_LCTL;
    if (qmods & 0x02) m |= MOD_LSFT;
    if (qmods & 0x04) m |= MOD_LALT;
    if (qmods & 0x08) m |= MOD_LGUI;
    if (qmods & 0x10) m |= MOD_RCTL;
    if (qmods & 0x20) m |= MOD_RSFT;
    if (qmods & 0x40) m |= MOD_RALT;
    if (qmods & 0x80) m |= MOD_RGUI;
    return m;
}

void register_code16(uint16_t keycode) {
    if (IS_QK_MODS(keycode) || (keycode >= 0x0100 && keycode < 0x2000)) {
        uint8_t mods = mods_from_quantum((uint8_t)((keycode >> 8) & 0xFF));
        add_mods(mods);
        uint16_t basic = keycode & 0xFF;
        if (basic) add_key(basic);
        send_keyboard_report();
        return;
    }
    register_code(keycode);
}

void unregister_code16(uint16_t keycode) {
    if (IS_QK_MODS(keycode) || (keycode >= 0x0100 && keycode < 0x2000)) {
        uint8_t mods = mods_from_quantum((uint8_t)((keycode >> 8) & 0xFF));
        uint16_t basic = keycode & 0xFF;
        if (basic) del_key(basic);
        del_mods(mods);
        send_keyboard_report();
        return;
    }
    unregister_code(keycode);
}

void register_code(uint16_t keycode) {
    if (keycode == KC_NO || keycode == KC_TRNS) return;
    if (IS_MODIFIER_KEYCODE(keycode)) {
        add_mods(MOD_BIT(keycode));
        send_keyboard_report();
    } else if (IS_MOUSE_KEYCODE(keycode)) {
        mousekey_on(keycode);
        mousekey_send();
    } else if (IS_SYSTEM_KEYCODE(keycode)) {
        host_system_send(keycode);
    } else if (IS_CONSUMER_KEYCODE(keycode)) {
        host_consumer_send(keycode);
    } else if (IS_QK_MODS(keycode) || (keycode >= 0x0100 && keycode < 0x2000)) {
        register_code16(keycode);
    } else if (IS_QK_MOMENTARY(keycode)) {
        layer_on(keycode & 0x1F);
    } else if (IS_QK_TO(keycode)) {
        layer_move(keycode & 0x1F);
    } else if (keycode >= QK_TOGGLE_LAYER && keycode < QK_ONE_SHOT_LAYER) {
        uint8_t l = keycode & 0x1F;
        if (layer_state & (1UL << l)) layer_off(l);
        else layer_on(l);
    } else if (keycode >= QK_DEF_LAYER && keycode < QK_TOGGLE_LAYER) {
        default_layer_set(1UL << (keycode & 0x1F));
    } else if (keycode >= QK_KB_0 && keycode <= QK_USER_31) {
        /* 16 位自定义码：等价原厂 ansi.c 的 QK_KB 处理（记录并吞掉） */
        s_custom_hits++;
        s_last_custom = keycode;
    } else {
        add_key(keycode);
        send_keyboard_report();
    }
}

void unregister_code(uint16_t keycode) {
    if (keycode == KC_NO || keycode == KC_TRNS) return;
    if (IS_MODIFIER_KEYCODE(keycode)) {
        del_mods(MOD_BIT(keycode));
        send_keyboard_report();
    } else if (IS_MOUSE_KEYCODE(keycode)) {
        mousekey_off(keycode);
        mousekey_send();
    } else if (IS_SYSTEM_KEYCODE(keycode)) {
        host_system_send(0);
    } else if (IS_CONSUMER_KEYCODE(keycode)) {
        host_consumer_send(0);
    } else if (IS_QK_MODS(keycode) || (keycode >= 0x0100 && keycode < 0x2000)) {
        unregister_code16(keycode);
    } else if (IS_QK_MOMENTARY(keycode)) {
        layer_off(keycode & 0x1F);
    } else if (IS_QK_TO(keycode) || IS_QK_LAYER_MOD(keycode)) {
        /* TO 在抬起时不做动作（层已切走） */
    } else if (keycode >= QK_KB_0 && keycode <= QK_USER_31) {
        /* 自定义码：抬起不做动作 */
    } else {
        del_key(keycode);
        send_keyboard_report();
    }
}

void tap_code(uint16_t keycode) {
    register_code(keycode);
    unregister_code(keycode);
}
void tap_code16(uint16_t keycode) {
    register_code16(keycode);
    unregister_code16(keycode);
}
void tap_code_delay(uint16_t keycode, uint16_t delay) {
    tap_code(keycode);
    wait_ms(delay);
}
void send_string(const char *str) {
    while (str && *str) {
        char c = *str++;
        /* 只支持 ASCII 小写/数字/常见符号的近似映射，够测试用 */
        static const char *lower = "abcdefghijklmnopqrstuvwxyz1234567890";
        const char *p = strchr(lower, c);
        if (p && c >= 'a' && c <= 'z') tap_code(KC_A + (uint16_t)(p - lower));
        else if (c >= '1' && c <= '9') tap_code(KC_1 + (uint16_t)(c - '1'));
        else if (c == '0') tap_code(KC_0);
    }
}
void send_char(char c) {
    char s[2] = {c, 0};
    send_string(s);
}

/* ------------------------------------------------------------------ */
/* 定时器 / 等待                                                       */
/* ------------------------------------------------------------------ */
uint32_t timer_read32(void) { return s_clock; }
uint16_t timer_read(void) { return (uint16_t)s_clock; }
uint32_t timer_elapsed32(uint32_t last) { return s_clock - last; }
uint16_t timer_elapsed(uint16_t last) { return (uint16_t)((uint16_t)s_clock - last); }
void     timer_init(void) {}
void     wait_ms(uint16_t ms) { s_clock += ms; }
void     wait_us(uint32_t us) { s_clock += us / 1000; }
void     wait_us_ms(uint32_t us) { s_clock += us / 1000; }

/* ------------------------------------------------------------------ */
/* 矩阵                                                               */
/* ------------------------------------------------------------------ */
matrix_row_t matrix_get_row(uint8_t row) { return row < MATRIX_ROWS ? matrix[row] : 0; }
bool         matrix_is_on(uint8_t row, uint8_t col) { return row < MATRIX_ROWS && (matrix[row] & (1UL << col)); }

/* ------------------------------------------------------------------ */
/* 鼠标                                                               */
/* ------------------------------------------------------------------ */
#define MOUSEKEY_MOVE_DELTA 8
void mousekey_on(uint16_t kc) {
    switch (kc) {
        case MS_BTN1: mouse_report.buttons |= 0x01; break;
        case MS_BTN2: mouse_report.buttons |= 0x02; break;
        case MS_BTN3: mouse_report.buttons |= 0x04; break;
        case MS_UP: mouse_report.y -= MOUSEKEY_MOVE_DELTA; break;
        case MS_DOWN: mouse_report.y += MOUSEKEY_MOVE_DELTA; break;
        case MS_LEFT: mouse_report.x -= MOUSEKEY_MOVE_DELTA; break;
        case MS_RGHT: mouse_report.x += MOUSEKEY_MOVE_DELTA; break;
        case MS_WHLU: mouse_report.v += 1; break;
        case MS_WHLD: mouse_report.v -= 1; break;
        case MS_WHLL: mouse_report.h -= 1; break;
        case MS_WHLR: mouse_report.h += 1; break;
        default: break;
    }
}
void mousekey_off(uint16_t kc) {
    switch (kc) {
        case MS_BTN1: mouse_report.buttons &= ~0x01; break;
        case MS_BTN2: mouse_report.buttons &= ~0x02; break;
        case MS_BTN3: mouse_report.buttons &= ~0x04; break;
        default: break; /* 轴/滚轮：松开即停止，无需反向 */
    }
}
void mousekey_send(void) { host_mouse_send(&mouse_report); }
void mousekey_clear(void) {
    mouse_report.buttons = 0;
    mouse_report.x = mouse_report.y = mouse_report.v = mouse_report.h = 0;
}

/* ------------------------------------------------------------------ */
/* RGB                                                                */
/* ------------------------------------------------------------------ */
void rgb_matrix_set_color(int index, uint8_t r, uint8_t g, uint8_t b) {
    if (index < 0 || index >= RGB_MATRIX_LED_COUNT) return;
    s_led_rgb[index][0] = r;
    s_led_rgb[index][1] = g;
    s_led_rgb[index][2] = b;
    if (!s_rgb_in_kb) {
        s_led_user_written[index] = true;
        s_led_user_write_count++;
    }
    s_led_any_written[index] = true;
}
void rgb_matrix_set_color_all(uint8_t r, uint8_t g, uint8_t b) {
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) rgb_matrix_set_color(i, r, g, b);
}
uint8_t rgb_matrix_get_val(void) { return s_rgb_val; }
uint8_t rgb_matrix_get_hue(void) { return 0; }
uint8_t rgb_matrix_get_sat(void) { return 255; }
void    rgb_matrix_sethsv(uint8_t h, uint8_t s, uint8_t v) { (void)h; (void)s; s_rgb_val = v; }
void    rgb_matrix_sethsv_noeeprom(uint8_t h, uint8_t s, uint8_t v) { rgb_matrix_sethsv(h, s, v); }
bool    rgb_matrix_is_enabled(void) { return s_rgb_mode != 0; }
void    rgb_matrix_toggle(void) { s_rgb_mode = s_rgb_mode ? 0 : 1; }
void    rgb_matrix_enable(void) { s_rgb_mode = 1; }
void    rgb_matrix_disable(void) { s_rgb_mode = 0; }
uint8_t rgb_matrix_get_mode(void) { return s_rgb_mode; }

/* 原厂 rgb_matrix_indicators_kb（ansi.c:703-713）的等价模拟 */
bool rgb_matrix_indicators_kb(void) {
    /* 先以「user 渲染」身份调用（写 LED 记为 user），之后才是原厂 kb 行为（84 号置黑） */
    s_rgb_in_kb = false;
    bool r      = rgb_matrix_indicators_user();
    s_rgb_in_kb = true;
    s_rgb_user_return = r;
    if (!r) {
        s_rgb_user_false = true;
        return true; /* ansi.c: user 返回 false 直接短路（不画电量、不灭 84） */
    }
    /* 原厂随后画 BAT_NUM 电量数字（测试不模拟像素），并把 84 号置黑 */
    rgb_matrix_set_color(84, 0, 0, 0);
    s_rgb_in_kb = false;
    return true;
}

void rgb_matrix_indicators_advanced_kb(uint8_t led_min, uint8_t led_max) {
    (void)led_min;
    (void)led_max;
    rgb_matrix_indicators_kb();
}

/* ------------------------------------------------------------------ */
/* EEPROM 最小面                                                       */
/* ------------------------------------------------------------------ */
static uint8_t s_user_block[EECONFIG_USER_DATA_SIZE];
void           eeconfig_init(void) {}
uint8_t        eeconfig_read_user_byte_eeprom(void) { return 0; }
void           eeconfig_update_user_datablock(void *data, uint32_t size) {
    if (size > sizeof(s_user_block)) size = sizeof(s_user_block);
    memcpy(s_user_block, data, size);
}
void eeconfig_read_user_datablock(void *data, uint32_t size) {
    if (size > sizeof(s_user_block)) size = sizeof(s_user_block);
    memcpy(data, s_user_block, size);
}

/* ------------------------------------------------------------------ */
/* 宿主/键盘状态                                                       */
/* ------------------------------------------------------------------ */
bool is_keyboard_master(void) { return true; }
bool is_keyboard_left(void) { return true; }
bool keyboard_is_nkro(void) { return false; }

/* ------------------------------------------------------------------ */
/* process_record_kb：原厂 ansi.c:445-448 的嵌套委托 + 24 个自定义码   */
/* ------------------------------------------------------------------ */
bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    if (!process_record_user(keycode, record)) return false;

    /* 原厂自定义码（QK_KB_0..QK_KB_23）：ansi.c 在 user 之后处理并返回 false */
    if (keycode >= QK_KB_0 && keycode < NUPHY_CUSTOM_END) {
        s_custom_hits++;
        s_last_custom = keycode;
        return false;
    }
    return true;
}

/* ------------------------------------------------------------------ */
/* 夹具内部接口（host.c 使用）                                          */
/* ------------------------------------------------------------------ */
uint16_t hk_keycode_at(uint8_t layer, keypos_t p) { return keymap_key_to_keycode(layer, p); }

/* 解析并缓存按下键码 */
static uint16_t resolve_press(keypos_t p, uint8_t *layer) {
    uint16_t kc = switch_get_kc(p, layer);
    s_cache_kc[p.row][p.col]    = kc;
    s_cache_layer[p.row][p.col] = layer ? *layer : 0;
    s_cache_valid[p.row][p.col] = true;
    return kc;
}

static uint16_t resolve_release(keypos_t p, uint8_t *layer) {
    if (p.row < MATRIX_ROWS && p.col < MATRIX_COLS && s_cache_valid[p.row][p.col]) {
        if (layer) *layer = s_cache_layer[p.row][p.col];
        return s_cache_kc[p.row][p.col];
    }
    return switch_get_kc(p, layer);
}

/* 默认动作分派（QMK action_exec 的等价简化） */
void hk_default_action(uint16_t kc, bool pressed);

/* 注入一次按键事件 */
void hk_inject(keypos_t p, bool pressed) {
    keyrecord_t rec;
    memset(&rec, 0, sizeof(rec));
    rec.event.key     = p;
    rec.event.pressed = pressed;
    rec.event.time    = (uint16_t)s_clock;

    uint8_t  layer = 0;
    uint16_t kc    = pressed ? resolve_press(p, &layer) : resolve_release(p, &layer);

    if (!process_record_kb(kc, &rec)) return; /* 被消费：不产生默认动作 */
    hk_default_action(kc, pressed);
}

void hk_default_action(uint16_t kc, bool pressed) {
    if (kc == KC_NO) return;
    if (pressed) register_code(kc);
    else unregister_code(kc);
}

/* 复位（host.c 的 hk_reset 调用） */
void hk_stub_reset(void) {
    /* 让实现的 post_init 重新初始化内部状态（等价 reboot）；
     * 静态表模式下不调用（表套件只链接 keymap.c，glue 符号可能未解析） */
    if (!hk_table_mode) keyboard_post_init_user();

    layer_state         = 0;
    default_layer_state = 1UL << default_layer;
    memset(&keyboard_report, 0, sizeof(keyboard_report));
    memset(&mouse_report, 0, sizeof(mouse_report));
    s_weak_mods = s_oneshot_mods = 0;
    s_clock     = 0;
    memset(raw_matrix, 0, sizeof(raw_matrix));
    memset(matrix, 0, sizeof(matrix));
    memset(s_cache_valid, 0, sizeof(s_cache_valid));
    memset(&s_last_kbd, 0, sizeof(s_last_kbd));
    s_have_last_kbd = false;
    s_last_consumer = 0;
    s_have_last_consumer = false;
    memset(s_led_rgb, 0, sizeof(s_led_rgb));
    memset(s_led_user_written, 0, sizeof(s_led_user_written));
    memset(s_led_any_written, 0, sizeof(s_led_any_written));
    s_led_user_write_count = 0;
    s_rgb_user_return      = true;
    s_rgb_user_false       = false;
    s_rgb_in_kb            = false;
    s_rgb_val              = 128;
    s_rgb_mode             = 1;
    s_custom_hits          = 0;
    s_last_custom          = 0;
    g_weak_user_hook_used  = false;
    g_weak_scan_hook_used  = false;
    g_weak_layer_hook_used = false;
    g_weak_init_hook_used  = false;
    g_weak_rgb_hook_used   = false;
    hf_frame_count         = 0;
}

/* 观测接口 */
uint8_t  hk_kbd_mods(void) { return effective_mods(); }
uint8_t  hk_kbd_nkeys(void) {
    uint8_t n = 0;
    for (int i = 0; i < 6; i++)
        if (keyboard_report.keys[i]) n++;
    return n;
}
uint16_t hk_kbd_key(uint8_t idx) { return idx < 6 ? keyboard_report.keys[idx] : 0; }
layer_state_t hk_layer_state(void) { return layer_state; }
layer_state_t hk_default_state(void) { return default_layer_state; }
int           hk_highest_layer(void) { return get_highest_layer(layer_state | default_layer_state); }
uint8_t       hk_mods(void) { return effective_mods(); }

hk_led_t hk_led(int index) {
    hk_led_t l = {0, 0, 0, false};
    if (index < 0 || index >= RGB_MATRIX_LED_COUNT) return l;
    l.r       = s_led_rgb[index][0];
    l.g       = s_led_rgb[index][1];
    l.b       = s_led_rgb[index][2];
    l.written = s_led_any_written[index];
    return l;
}
bool     hk_led_user_written(int index) { return index >= 0 && index < RGB_MATRIX_LED_COUNT && s_led_user_written[index]; }
unsigned hk_led_user_write_count(void) { return s_led_user_write_count; }
bool     hk_rgb_user_returned_false(void) { return s_rgb_user_false; }
bool     hk_rgb_user_return(void) { return s_rgb_user_return; }
uint8_t  hk_mouse_buttons(void) { return mouse_report.buttons; }
int8_t   hk_mouse_x(void) { return mouse_report.x; }
int8_t   hk_mouse_y(void) { return mouse_report.y; }
unsigned hk_custom_code_hits(void) { return s_custom_hits; }
uint16_t hk_last_custom_code(void) { return s_last_custom; }
bool     hk_impl_has_process_hook(void) { return !g_weak_user_hook_used; }
bool     hk_impl_has_periodic_hook(void) { return !g_weak_scan_hook_used; }
void     hk_advance(uint32_t ms) { s_clock += ms; }
uint32_t hk_now(void) { return s_clock; }
