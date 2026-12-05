/*
 * B 版测试代码 —— 宿主夹具：帧日志 / 输入注入 / 断言 / 用例运行器
 * =====================================================================
 * 期望串语法（hk_expect_actions）：
 *   逗号分隔动作；动作 = KEY 或 MOD[+MOD...]+KEY。
 *   KEY：A-Z、0-9、ESC、ENT、SPC、BSPC、TAB、DEL、INS、HOME、END、PGUP、PGDN、
 *        LEFT、RGHT、DOWN、UP、MINS、EQL、GRV、COMM、DOT、SLSH、SCLN、QUOT、
 *        LBRC、RBRC、BSLS、CAPS、F1..F12、VOLD、VOLU、MUTE、BRIU、BRID、
 *        MS_LEFT/MS_RGHT/MS_UP/MS_DOWN/MS_BTN1/MS_BTN2、WHLU/WHLD
 *   MOD：CTL/LCTL、RCTL、SFT/LSFT、RSFT、ALT/LALT、RALT、GUI/LGUI、RGUI
 *   别名（合并规则记号）：CX=CTL+X、CC=CTL+C、CV=CTL+V、CZ=CTL+Z、
 *        SE=SFT+END、SH=SFT+HOME、SD=SFT+DOWN、SU=SFT+UP、SL=SFT+LEFT、
 *        SR=SFT+RIGHT、SEN=SFT+ENT、STAB=SFT+TAB
 *   例："SE,CX" = Shift+End 然后 Ctrl+X；"" = 零动作。
 */
#define _GNU_SOURCE
#include "host_api.h"

#include <ctype.h>
#include <signal.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* ------------------------------------------------------------------ */
/* 帧日志                                                              */
/* ------------------------------------------------------------------ */
hf_frame_t hf_frames[HF_MAX_FRAMES];
unsigned   hf_frame_count;

static void push_frame(const hf_frame_t *f) {
    if (hf_frame_count >= HF_MAX_FRAMES) return;
    hf_frames[hf_frame_count++] = *f;
}

void hf_note_keyboard(uint8_t mods, const uint8_t *keys, uint8_t nkeys) {
    hf_frame_t f;
    memset(&f, 0, sizeof(f));
    f.kind  = HF_KBD;
    f.mods  = mods;
    f.nkeys = nkeys > 6 ? 6 : nkeys;
    for (int i = 0; i < f.nkeys; i++) f.keys[i] = keys[i];
    push_frame(&f);
}
void hf_note_mouse(uint8_t buttons, int8_t x, int8_t y, int8_t v, int8_t h) {
    hf_frame_t f;
    memset(&f, 0, sizeof(f));
    f.kind    = HF_MOUSE;
    f.buttons = buttons;
    f.x = x;
    f.y = y;
    f.v = v;
    f.h = h;
    push_frame(&f);
}
void hf_note_consumer(uint16_t usage) {
    hf_frame_t f;
    memset(&f, 0, sizeof(f));
    f.kind  = HF_CONSUMER;
    f.usage = usage;
    push_frame(&f);
}
void hf_note_system(uint16_t usage) {
    hf_frame_t f;
    memset(&f, 0, sizeof(f));
    f.kind  = HF_SYSTEM;
    f.usage = usage;
    push_frame(&f);
}

unsigned          hf_count(void) { return hf_frame_count; }
const hf_frame_t *hf_at(unsigned i) { return i < hf_frame_count ? &hf_frames[i] : NULL; }

/* ------------------------------------------------------------------ */
/* 用例上下文                                                          */
/* ------------------------------------------------------------------ */
bool        hk_table_mode = false;
const char *hk_case_id   = "?";
int         hk_case_fail = 0;

void hk_fail(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    printf("    ✗ ");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
    hk_case_fail++;
}
void hk_info(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    printf("    · ");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

/* ------------------------------------------------------------------ */
/* 生命周期 / 输入                                                     */
/* ------------------------------------------------------------------ */
void hk_set_default_layer(uint8_t layer) {
    default_layer = layer;
    default_layer_set(1UL << layer);
}
uint8_t hk_default_layer(void) { return default_layer; }

void hk_reset(void) { hk_stub_reset(); }

void hk_begin(int win) {
    default_layer = win ? 2 : 0;
    hk_stub_reset();
}

void hk_raw_disable(bool disable) { g_raw_available = !disable; }

void hk_press(keypos_t p) {
    if (g_raw_available) raw_matrix[p.row] |= (matrix_row_t)1 << p.col;
    matrix[p.row] |= (matrix_row_t)1 << p.col;
    hk_inject(p, true);
}
void hk_release(keypos_t p) {
    raw_matrix[p.row] &= ~((matrix_row_t)1 << p.col);
    matrix[p.row] &= ~((matrix_row_t)1 << p.col);
    hk_inject(p, false);
}
void hk_tap(keypos_t p) {
    hk_press(p);
    hk_release(p);
}
void hk_tap_dur(keypos_t p, uint32_t ms) {
    hk_press(p);
    hk_advance(ms);
    hk_release(p);
}
void hk_raw_set(keypos_t p, bool down) {
    if (!g_raw_available) return;
    if (down) raw_matrix[p.row] |= (matrix_row_t)1 << p.col;
    else raw_matrix[p.row] &= ~((matrix_row_t)1 << p.col);
}
bool hk_raw_get(keypos_t p) { return (raw_matrix[p.row] >> p.col) & 1; }

unsigned hk_run_periodic(unsigned n) {
    unsigned before = hf_frame_count;
    for (unsigned i = 0; i < n; i++) {
        matrix_scan_user();
        housekeeping_task_user();
    }
    return hf_frame_count - before;
}

void hk_render(void) { rgb_matrix_indicators_kb(); }

/* ------------------------------------------------------------------ */
/* 动作推导                                                            */
/* ------------------------------------------------------------------ */
#define MAX_ACTIONS 512
typedef struct {
    uint16_t kc;
    uint8_t  mods;
} hk_action_t;

static hk_action_t s_actions[MAX_ACTIONS];
static unsigned    s_action_n;

static int frame_has_key(const hf_frame_t *f, uint16_t kc) {
    for (int i = 0; i < f->nkeys; i++)
        if (f->keys[i] == kc) return 1;
    return 0;
}

static void derive_actions(void) {
    s_action_n = 0;
    uint16_t active[8];
    uint8_t  active_mods[8];
    unsigned nactive = 0;
    memset(active, 0, sizeof(active));
    memset(active_mods, 0, sizeof(active_mods));

    for (unsigned i = 0; i < hf_frame_count; i++) {
        const hf_frame_t *f = &hf_frames[i];
        if (f->kind != HF_KBD) continue;
        /* 先处理消失（抬起） */
        for (unsigned a = 0; a < nactive;) {
            if (!frame_has_key(f, active[a])) {
                if (s_action_n < MAX_ACTIONS) {
                    s_actions[s_action_n].kc   = active[a];
                    s_actions[s_action_n].mods = active_mods[a];
                    s_action_n++;
                }
                active[a]      = active[--nactive];
                active_mods[a] = active_mods[nactive];
            } else {
                a++;
            }
        }
        /* 再处理新按下 */
        for (int k = 0; k < f->nkeys; k++) {
            uint16_t kc    = f->keys[k];
            bool     found = false;
            for (unsigned a = 0; a < nactive; a++)
                if (active[a] == kc) found = true;
            if (found) continue;
            if (nactive < 8) {
                active[nactive]      = kc;
                active_mods[nactive] = f->mods;
                nactive++;
            }
        }
    }
    /* 用例结束时仍未松开的键：也记成动作（多数用例会因此暴露“忘记松开”） */
    for (unsigned a = 0; a < nactive; a++) {
        if (s_action_n < MAX_ACTIONS) {
            s_actions[s_action_n].kc   = active[a];
            s_actions[s_action_n].mods = active_mods[a];
            s_action_n++;
        }
    }
}

unsigned hk_action_count(void) {
    derive_actions();
    return s_action_n;
}
bool hk_action_at(unsigned i, uint16_t *kc, uint8_t *mods) {
    derive_actions();
    if (i >= s_action_n) return false;
    if (kc) *kc = s_actions[i].kc;
    if (mods) *mods = s_actions[i].mods;
    return true;
}

/* ------------------------------------------------------------------ */
/* 键码/修饰名字表                                                     */
/* ------------------------------------------------------------------ */
typedef struct {
    const char *name;
    uint16_t    kc;
} name_kc_t;

static const name_kc_t kc_names[] = {
    {"ESC", KC_ESC},       {"ENT", KC_ENT},         {"ENTER", KC_ENT},
    {"SPC", KC_SPC},       {"SPACE", KC_SPC},       {"BSPC", KC_BSPC},
    {"BACKSPACE", KC_BSPC},{"TAB", KC_TAB},         {"DEL", KC_DEL},
    {"INS", KC_INS},       {"HOME", KC_HOME},       {"END", KC_END},
    {"PGUP", KC_PGUP},     {"PGDN", KC_PGDN},       {"LEFT", KC_LEFT},
    {"RGHT", KC_RGHT},     {"RIGHT", KC_RGHT},      {"DOWN", KC_DOWN},
    {"UP", KC_UP},         {"MINS", KC_MINS},       {"EQL", KC_EQL},
    {"GRV", KC_GRV},       {"COMM", KC_COMM},       {"DOT", KC_DOT},
    {"SLSH", KC_SLSH},     {"SCLN", KC_SCLN},       {"QUOT", KC_QUOT},
    {"LBRC", KC_LBRC},     {"RBRC", KC_RBRC},       {"BSLS", KC_BSLS},
    {"CAPS", KC_CAPS},     {"VOLD", KC_VOLD},       {"VOLU", KC_VOLU},
    {"MUTE", KC_MUTE},     {"BRIU", KC_BRIU},       {"BRID", KC_BRID},
    {"MPRV", KC_MPRV},     {"MPLY", KC_MPLY},       {"MNXT", KC_MNXT},
    {"MS_LEFT", MS_LEFT},  {"MS_RGHT", MS_RGHT},    {"MS_UP", MS_UP},
    {"MS_DOWN", MS_DOWN},  {"MS_BTN1", MS_BTN1},    {"MS_BTN2", MS_BTN2},
    {"WHLU", MS_WHLU},     {"WHLD", MS_WHLD},       {"F1", KC_F1},
    {"F2", KC_F2},         {"F3", KC_F3},           {"F4", KC_F4},
    {"F5", KC_F5},         {"F6", KC_F6},           {"F7", KC_F7},
    {"F8", KC_F8},         {"F9", KC_F9},           {"F10", KC_F10},
    {"F11", KC_F11},       {"F12", KC_F12},         {"A", KC_A},
    {"B", KC_B},           {"C", KC_C},             {"D", KC_D},
    {"E", KC_E},           {"F", KC_F},             {"G", KC_G},
    {"H", KC_H},           {"I", KC_I},             {"J", KC_J},
    {"K", KC_K},           {"L", KC_L},             {"M", KC_M},
    {"N", KC_N},           {"O", KC_O},             {"P", KC_P},
    {"Q", KC_Q},           {"R", KC_R},             {"S", KC_S},
    {"T", KC_T},           {"U", KC_U},             {"V", KC_V},
    {"W", KC_W},           {"X", KC_X},             {"Y", KC_Y},
    {"Z", KC_Z},           {"0", KC_0},             {"1", KC_1},
    {"2", KC_2},           {"3", KC_3},             {"4", KC_4},
    {"5", KC_5},           {"6", KC_6},             {"7", KC_7},
    {"8", KC_8},           {"9", KC_9},
};

static bool lookup_kc(const char *s, uint16_t *out) {
    for (size_t i = 0; i < sizeof(kc_names) / sizeof(kc_names[0]); i++) {
        if (strcasecmp(s, kc_names[i].name) == 0) {
            *out = kc_names[i].kc;
            return true;
        }
    }
    return false;
}

static bool lookup_mod(const char *s, uint8_t *out) {
    if (!strcasecmp(s, "CTL") || !strcasecmp(s, "LCTL") || !strcasecmp(s, "CTRL")) *out = MOD_LCTL;
    else if (!strcasecmp(s, "RCTL")) *out = MOD_RCTL;
    else if (!strcasecmp(s, "SFT") || !strcasecmp(s, "LSFT") || !strcasecmp(s, "SHIFT")) *out = MOD_LSFT;
    else if (!strcasecmp(s, "RSFT")) *out = MOD_RSFT;
    else if (!strcasecmp(s, "ALT") || !strcasecmp(s, "LALT")) *out = MOD_LALT;
    else if (!strcasecmp(s, "RALT")) *out = MOD_RALT;
    else if (!strcasecmp(s, "GUI") || !strcasecmp(s, "LGUI")) *out = MOD_LGUI;
    else if (!strcasecmp(s, "RGUI")) *out = MOD_RGUI;
    else return false;
    return true;
}

typedef struct {
    const char *alias;
    const char *expansion;
} alias_t;

static const alias_t k_aliases[] = {
    {"CX", "CTL+X"},   {"CC", "CTL+C"},   {"CV", "CTL+V"},   {"CZ", "CTL+Z"},
    {"CA", "CTL+A"},   {"CF", "CTL+F"},   {"SE", "SFT+END"}, {"SH", "SFT+HOME"},
    {"SD", "SFT+DOWN"},{"SU", "SFT+UP"},  {"SL", "SFT+LEFT"},{"SR", "SFT+RIGHT"},
    {"SEN", "SFT+ENT"},{"STAB", "SFT+TAB"},
};

static bool parse_action_token(const char *tok, hk_action_t *out);

static bool parse_action_token(const char *tok, hk_action_t *out) {
    char buf[64];
    strncpy(buf, tok, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;

    for (unsigned i = 0; i < sizeof(k_aliases) / sizeof(k_aliases[0]); i++) {
        if (!strcasecmp(buf, k_aliases[i].alias)) return parse_action_token(k_aliases[i].expansion, out);
    }
    uint8_t mods = 0;
    char   *save = NULL;
    char   *part = strtok_r(buf, "+", &save);
    char   *next = part ? strtok_r(NULL, "+", &save) : NULL;
    while (part && next) {
        uint8_t m;
        if (!lookup_mod(part, &m)) return false;
        mods |= m;
        part = next;
        next = strtok_r(NULL, "+", &save);
    }
    if (!part) return false;
    uint16_t kc;
    if (!lookup_kc(part, &kc)) return false;
    out->mods = mods;
    out->kc   = kc;
    return true;
}

static bool parse_actions(const char *s, hk_action_t *out, unsigned max, unsigned *n) {
    *n = 0;
    if (!s || !*s) return true;
    char buf[1024];
    strncpy(buf, s, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    char *save = NULL;
    for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
        while (*tok == ' ') tok++;
        if (!*tok) continue;
        if (*n >= max) return false;
        if (!parse_action_token(tok, &out[*n])) return false;
        (*n)++;
    }
    return true;
}

static void fmt_action(uint16_t kc, uint8_t mods, char *buf, size_t n) {
    buf[0] = 0;
    if (mods & MOD_LCTL) strncat(buf, "CTL+", n - strlen(buf) - 1);
    if (mods & MOD_RCTL) strncat(buf, "RCTL+", n - strlen(buf) - 1);
    if (mods & MOD_LSFT) strncat(buf, "SFT+", n - strlen(buf) - 1);
    if (mods & MOD_RSFT) strncat(buf, "RSFT+", n - strlen(buf) - 1);
    if (mods & MOD_LALT) strncat(buf, "ALT+", n - strlen(buf) - 1);
    if (mods & MOD_RALT) strncat(buf, "RALT+", n - strlen(buf) - 1);
    if (mods & MOD_LGUI) strncat(buf, "GUI+", n - strlen(buf) - 1);
    if (mods & MOD_RGUI) strncat(buf, "RGUI+", n - strlen(buf) - 1);
    for (size_t i = 0; i < sizeof(kc_names) / sizeof(kc_names[0]); i++) {
        if (kc_names[i].kc == kc) {
            strncat(buf, kc_names[i].name, n - strlen(buf) - 1);
            return;
        }
    }
    char tmp[16];
    snprintf(tmp, sizeof(tmp), "0x%04X", kc);
    strncat(buf, tmp, n - strlen(buf) - 1);
}

/* ------------------------------------------------------------------ */
/* 断言                                                               */
/* ------------------------------------------------------------------ */
void hk_expect_zero_frames(void) {
    if (hf_frame_count != 0) {
        hk_fail("期望零帧，实际 %u 帧；首帧 kind=%d mods=0x%02X keys=%u", hf_frame_count,
                hf_frames[0].kind, hf_frames[0].mods, hf_frames[0].nkeys);
        for (unsigned i = 0; i < hf_frame_count && i < 8; i++) {
            const hf_frame_t *f = &hf_frames[i];
            hk_info("帧%u: kind=%d mods=0x%02X nkeys=%u k0=0x%04X mouse(b=%u x=%d y=%d v=%d)",
                    i, f->kind, f->mods, f->nkeys, f->keys[0], f->buttons, f->x, f->y, f->v);
        }
    }
}

void hk_expect_frame_count(unsigned n) {
    if (hf_frame_count != n) hk_fail("期望 %u 帧，实际 %u 帧", n, hf_frame_count);
}

void hk_expect_action_count(unsigned n) {
    unsigned got = hk_action_count();
    if (got != n) hk_fail("期望 %u 个动作，实际 %u 个", n, got);
}

void hk_expect_actions(const char *expected) {
    hk_action_t exp[128];
    unsigned    en = 0;
    if (!parse_actions(expected, exp, 128, &en)) {
        hk_fail("期望串解析失败：\"%s\"（测试代码自身错误）", expected);
        return;
    }
    unsigned got_n = hk_action_count();
    bool     bad   = false;
    unsigned n     = got_n > en ? got_n : en;
    for (unsigned i = 0; i < n; i++) {
        char e[64], g[64];
        if (i < en) fmt_action(exp[i].kc, exp[i].mods, e, sizeof(e));
        else snprintf(e, sizeof(e), "<无>");
        if (i < got_n) fmt_action(s_actions[i].kc, s_actions[i].mods, g, sizeof(g));
        else snprintf(g, sizeof(g), "<无>");
        if (i >= en || i >= got_n || exp[i].kc != s_actions[i].kc || exp[i].mods != s_actions[i].mods) {
            bad = true;
            hk_fail("动作[%u] 期望 %s，实际 %s", i, e, g);
        }
    }
    if (bad) {
        printf("     期望序列：%s\n", expected);
        printf("     实际序列：");
        for (unsigned i = 0; i < got_n; i++) {
            char g[64];
            fmt_action(s_actions[i].kc, s_actions[i].mods, g, sizeof(g));
            printf("%s%s", i ? ", " : "", g);
        }
        if (!got_n) printf("（零动作）");
        printf("\n");
    }
}

/* 有效层 = layer_state | default_layer_state（与固件“最高置位位”判定同源） */
static layer_state_t effective_layer_state(void) { return hk_layer_state() | hk_default_state(); }

void hk_expect_layer_mask(layer_state_t mask) {
    layer_state_t got = effective_layer_state();
    if (got != mask) hk_fail("期望层位图 0x%08X，实际 0x%08X", (unsigned)mask, (unsigned)got);
}
void hk_expect_layer(uint8_t layer) {
    layer_state_t st = effective_layer_state();
    uint8_t       hi = get_highest_layer(st);
    if (hi != layer) hk_fail("期望当前层 %u，实际最高层 %u（位图 0x%08X）", layer, hi, (unsigned)st);
}

void hk_expect_default_layer(uint8_t layer) {
    if (hk_default_state() != ((layer_state_t)1UL << layer))
        hk_fail("期望默认层 %u，实际 0x%08X", layer, (unsigned)hk_default_state());
}

void hk_expect_held(const char *expected) {
    hk_action_t exp[16];
    unsigned    en = 0;
    if (!parse_actions(expected, exp, 16, &en)) {
        hk_fail("按住期望串解析失败：\"%s\"", expected);
        return;
    }
    uint16_t got[6] = {0};
    uint8_t  gn     = 0;
    for (int i = 0; i < 6; i++)
        if (keyboard_report.keys[i]) got[gn++] = keyboard_report.keys[i];
    bool same = (gn == en);
    for (unsigned i = 0; same && i < en; i++) {
        bool found = false;
        for (unsigned j = 0; j < gn; j++)
            if (got[j] == exp[i].kc) found = true;
        if (!found) same = false;
    }
    if (!same) {
        char e[128] = {0}, g[128] = {0};
        for (unsigned i = 0; i < en; i++) {
            char t[24];
            fmt_action(exp[i].kc, 0, t, sizeof(t));
            strncat(e, t, sizeof(e) - strlen(e) - 1);
            if (i + 1 < en) strncat(e, ",", sizeof(e) - strlen(e) - 1);
        }
        for (unsigned i = 0; i < gn; i++) {
            char t[24];
            fmt_action(got[i], 0, t, sizeof(t));
            strncat(g, t, sizeof(g) - strlen(g) - 1);
            if (i + 1 < gn) strncat(g, ",", sizeof(g) - strlen(g) - 1);
        }
        hk_fail("期望按住 [%s]，实际 [%s]", e, g);
    }
}

void hk_expect_action_mods(unsigned i, uint8_t mods) {
    hk_action_count();
    if (i >= s_action_n) {
        hk_fail("动作[%u] 不存在（动作数 %u）", i, s_action_n);
        return;
    }
    if (s_actions[i].mods != mods)
        hk_fail("动作[%u] 修饰期望 0x%02X，实际 0x%02X", i, mods, s_actions[i].mods);
}

void hk_expect_led(int index, uint8_t r, uint8_t g, uint8_t b) {
    hk_led_t l = hk_led(index);
    if (!l.written) {
        hk_fail("LED %d 未被写（期望 %u,%u,%u）", index, r, g, b);
        return;
    }
    int dr = (int)l.r - r, dg = (int)l.g - g, db = (int)l.b - b;
    if (dr < 0) dr = -dr;
    if (dg < 0) dg = -dg;
    if (db < 0) db = -db;
    if (dr > 8 || dg > 8 || db > 8)
        hk_fail("LED %d 期望约 (%u,%u,%u)，实际 (%u,%u,%u)", index, r, g, b, l.r, l.g, l.b);
}

void hk_expect_led_written(int index, bool written) {
    hk_led_t l = hk_led(index);
    if (l.written != written)
        hk_fail("LED %d 写入状态期望 %s，实际 %s", index, written ? "写过" : "没写",
                l.written ? "写过" : "没写");
}

void hk_expect_led_class(int index, char cls) {
    hk_led_t l = hk_led(index);
    if (!l.written) {
        hk_fail("LED %d 未被写，无法判断颜色类 '%c'", index, cls);
        return;
    }
    int  r = l.r, g = l.g, b = l.b;
    bool ok = false;
    switch (cls) {
        case 'r': ok = (r >= g + 40 && r >= b + 40); break;
        case 'g': ok = (g >= r + 40 && g >= b + 40); break;
        case 'b': ok = (b >= r + 40 && b >= g + 40); break;
        case 'o': ok = (r > b + 20 && g > b + 20 && r > g && g > b); break;
        case 'y': ok = (r > b + 40 && g > b + 40 && (r > g ? r - g : g - r) <= 64); break;
        case 'p': ok = (r > g + 20 && b > g + 20 && b >= r); break;
        case 'm': ok = (r > g + 20 && b > g + 20 && r > b); break;
        case 'c': ok = (g > r + 20 && b > r + 20); break;
        default: break;
    }
    if (!ok) hk_fail("LED %d 颜色类期望 '%c'，实际 (%u,%u,%u)", index, cls, l.r, l.g, l.b);
}

void hk_expect_user_leds(const char *expected) {
    bool want[RGB_MATRIX_LED_COUNT];
    memset(want, 0, sizeof(want));
    char buf[256];
    strncpy(buf, expected, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    char *save = NULL;
    for (char *tok = strtok_r(buf, ", ", &save); tok; tok = strtok_r(NULL, ", ", &save)) {
        int idx = atoi(tok);
        if (idx >= 0 && idx < RGB_MATRIX_LED_COUNT) want[idx] = true;
    }
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        bool got = hk_led_user_written(i);
        if (got != want[i])
            hk_fail("用户渲染 LED %d 期望 %s，实际 %s", i, want[i] ? "写" : "不写", got ? "写" : "不写");
    }
}

void hk_expect_mouse_buttons(uint8_t buttons) {
    if (hk_mouse_buttons() != buttons)
        hk_fail("鼠标按键期望 0x%02X，实际 0x%02X", buttons, hk_mouse_buttons());
}

void hk_expect_mouse_move(int8_t dx_sign, int8_t dy_sign) {
    bool saw = false;
    int  dx = 0, dy = 0;
    for (unsigned i = 0; i < hf_frame_count; i++) {
        if (hf_frames[i].kind != HF_MOUSE) continue;
        if (hf_frames[i].x || hf_frames[i].y) {
            saw = true;
            dx  = hf_frames[i].x;
            dy  = hf_frames[i].y;
        }
    }
    if (!saw) {
        hk_fail("期望鼠标移动帧（dx符号=%d, dy符号=%d），未出现", dx_sign, dy_sign);
        return;
    }
    if (dx_sign && ((dx_sign > 0) != (dx > 0))) hk_fail("期望 dx 符号 %d，实际 %d", dx_sign, dx);
    if (dy_sign && ((dy_sign > 0) != (dy > 0))) hk_fail("期望 dy 符号 %d，实际 %d", dy_sign, dy);
}

void hk_expect_mouse_wheel(int8_t sign) {
    for (unsigned i = 0; i < hf_frame_count; i++) {
        if (hf_frames[i].kind != HF_MOUSE) continue;
        int v = hf_frames[i].v;
        if (v && ((sign > 0) == (v > 0))) return;
    }
    hk_fail("期望滚轮帧（符号 %d），未出现", sign);
}

void hk_expect_no_keyboard_frames(void) {
    for (unsigned i = 0; i < hf_frame_count; i++)
        if (hf_frames[i].kind == HF_KBD) {
            hk_fail("期望无键盘帧，但第 %u 帧是键盘帧（mods=0x%02X nkeys=%u）", i,
                    hf_frames[i].mods, hf_frames[i].nkeys);
            return;
        }
}

void hk_expect_consumer(const char *expected_usages) {
    char buf[256];
    strncpy(buf, expected_usages, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    unsigned idx = 0;
    char    *save = NULL;
    for (char *tok = strtok_r(buf, ", ", &save); tok; tok = strtok_r(NULL, ", ", &save)) {
        unsigned want = (unsigned)strtoul(tok, NULL, 0);
        while (idx < hf_frame_count && hf_frames[idx].kind != HF_CONSUMER) idx++;
        if (idx >= hf_frame_count) {
            hk_fail("消费键帧期望 usage=0x%02X，实际没有更多消费帧", want);
            return;
        }
        if (hf_frames[idx].usage != want)
            hk_fail("消费键帧期望 usage=0x%02X，实际 0x%02X", want, hf_frames[idx].usage);
        idx++;
    }
}

/* ------------------------------------------------------------------ */
/* 运行器：每个用例 fork 独立子进程（隔离实现内部静态状态）             */
/* ------------------------------------------------------------------ */
#define MAX_TESTS 512
static const hk_test_t *s_tests[MAX_TESTS];
static unsigned         s_test_n;

void hk_add_tests(const hk_test_t *t, unsigned n) {
    for (unsigned i = 0; i < n && s_test_n < MAX_TESTS; i++) s_tests[s_test_n++] = &t[i];
}

static int run_one(const hk_test_t *t) {
    int   fd[2];
    pid_t pid;
    fflush(stdout); /* 防止子进程继承父进程未刷新的缓冲导致日志重复 */
    if (pipe(fd) != 0) return 1;
    pid = fork();
    if (pid == 0) {
        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        dup2(fd[1], STDERR_FILENO);
        close(fd[1]);
        alarm(30);
        hk_case_id   = t->id;
        hk_case_fail = 0;
        hk_begin(0); /* 默认 Mac 档；用例可自行 hk_begin(2) */
        t->fn();
        fflush(stdout);
        _exit(hk_case_fail ? 1 : 0);
    }
    close(fd[1]);
    char    buf[8192];
    size_t  used = 0;
    ssize_t r;
    while ((r = read(fd[0], buf + used, sizeof(buf) - used - 1)) > 0) {
        used += (size_t)r;
        if (used >= sizeof(buf) - 1) break;
    }
    buf[used] = 0;
    close(fd[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    int  code = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    bool pass = (code == 0);
    printf("%s %s  %s\n", pass ? "[PASS]" : "[FAIL]", t->id, t->name);
    if (!pass) {
        if (buf[0]) fputs(buf, stdout);
        if (WIFSIGNALED(status)) printf("    ✗ 子进程被信号 %d 终止（疑似死循环/崩溃）\n", WTERMSIG(status));
        printf("    → 失败用例：%s（%s）\n", t->id, t->group);
    }
    return pass ? 1 : 0;
}

int hk_run_all(const char *filter) {
    unsigned pass = 0, fail = 0;
    for (unsigned i = 0; i < s_test_n; i++) {
        const hk_test_t *t = s_tests[i];
        if (filter && *filter) {
            if (!strstr(t->id, filter) && !strstr(t->group, filter) && !strstr(t->name, filter))
                continue;
        }
        int p = run_one(t);
        if (p) pass++;
        else fail++;
    }
    printf("\n===== 合计：PASS %u / FAIL %u（共 %u）=====\n", pass, fail, pass + fail);
    return fail == 0 ? 0 : 1;
}

/* ------------------------------------------------------------------ */
/* 宽松判据：只检查第 i 个 / 最后一个动作                               */
/* ------------------------------------------------------------------ */
static bool fmt_one(unsigned i, char *buf, size_t n) {
    hk_action_count();
    if (i >= s_action_n) return false;
    fmt_action(s_actions[i].kc, s_actions[i].mods, buf, n);
    return true;
}

void hk_expect_last_action(const char *expected) {
    hk_action_t exp[4];
    unsigned    en = 0;
    if (!parse_actions(expected, exp, 4, &en) || en != 1) {
        hk_fail("最后动作期望串非法：\"%s\"", expected);
        return;
    }
    unsigned n = hk_action_count();
    char     g[64];
    if (n == 0) {
        hk_fail("期望最后动作 %s，实际零动作", expected);
        return;
    }
    fmt_action(s_actions[n - 1].kc, s_actions[n - 1].mods, g, sizeof(g));
    char e[64];
    fmt_action(exp[0].kc, exp[0].mods, e, sizeof(e));
    if (exp[0].kc != s_actions[n - 1].kc || exp[0].mods != s_actions[n - 1].mods)
        hk_fail("最后动作期望 %s，实际 %s", e, g);
}

void hk_expect_action_at(unsigned i, const char *expected) {
    hk_action_t exp[4];
    unsigned    en = 0;
    if (!parse_actions(expected, exp, 4, &en) || en != 1) {
        hk_fail("动作期望串非法：\"%s\"", expected);
        return;
    }
    char g[64], e[64];
    if (!fmt_one(i, g, sizeof(g))) {
        hk_fail("动作[%u] 不存在（期望 %s）", i, expected);
        return;
    }
    fmt_action(exp[0].kc, exp[0].mods, e, sizeof(e));
    if (exp[0].kc != s_actions[i].kc || exp[0].mods != s_actions[i].mods)
        hk_fail("动作[%u] 期望 %s，实际 %s", i, e, g);
}
