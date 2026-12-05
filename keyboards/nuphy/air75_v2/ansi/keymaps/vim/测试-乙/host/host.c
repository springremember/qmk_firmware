/*
 * B 版测试代码 —— 宿主夹具实现（帧日志 / 输入注入 / 断言 / 用例运行器）
 * =====================================================================
 * 关键点：
 *   1. 每个用例在 fork 出的子进程里跑（全局状态与实现内部静态状态互不污染），
 *      子进程 10s 超时；父进程只汇总 PASS/FAIL 与失败详情。
 *   2. 帧日志只记录“真正发给宿主”的报告；键盘报告去重、鼠标不去重。
 *   3. 动作 = 一个键在键盘帧里“出现→消失”的一次完整按键；
 *      期望串语法：逗号分隔，每个 "KEY" 或 "MOD+MOD+KEY"（见 parse_action）。
 *   4. 失败信息带用例编号与期望/实际差异，方便第 7 步变异定位。
 */
#include "host_api.h"
#include "keys.h"

#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

/* ------------------------------------------------------------------ */
/* 帧日志                                                              */
/* ------------------------------------------------------------------ */
hf_frame_t hf_frames[HF_MAX_FRAMES];
unsigned   hf_frame_count;

void hf_note_keyboard(uint8_t mods, const uint8_t *keys, uint8_t nkeys) {
    if (hf_frame_count >= HF_MAX_FRAMES) return;
    hf_frame_t *f = &hf_frames[hf_frame_count++];
    memset(f, 0, sizeof(*f));
    f->kind  = HF_KBD;
    f->mods  = mods;
    f->nkeys = nkeys;
    for (int i = 0; i < nkeys && i < 6; i++) f->keys[i] = keys[i];
}

void hf_note_mouse(uint8_t buttons, int8_t x, int8_t y, int8_t v, int8_t h) {
    if (hf_frame_count >= HF_MAX_FRAMES) return;
    hf_frame_t *f = &hf_frames[hf_frame_count++];
    memset(f, 0, sizeof(*f));
    f->kind    = HF_MOUSE;
    f->buttons = buttons;
    f->x = x;
    f->y = y;
    f->v = v;
    f->h = h;
}

void hf_note_consumer(uint16_t usage) {
    if (hf_frame_count >= HF_MAX_FRAMES) return;
    hf_frame_t *f = &hf_frames[hf_frame_count++];
    memset(f, 0, sizeof(*f));
    f->kind  = HF_CONSUMER;
    f->usage = usage;
}

void hf_note_system(uint16_t usage) {
    if (hf_frame_count >= HF_MAX_FRAMES) return;
    hf_frame_t *f = &hf_frames[hf_frame_count++];
    memset(f, 0, sizeof(*f));
    f->kind  = HF_SYSTEM;
    f->usage = usage;
}

unsigned          hf_count(void) { return hf_frame_count; }
const hf_frame_t *hf_at(unsigned i) { return i < hf_frame_count ? &hf_frames[i] : NULL; }

/* ------------------------------------------------------------------ */
/* 生命周期 / 输入                                                     */
/* ------------------------------------------------------------------ */
void hk_set_default_layer(uint8_t layer) {
    default_layer        = layer;
    default_layer_state  = 1UL << layer;
}

uint8_t hk_default_layer(void) { return default_layer; }

void hk_reset(void) { hk_stub_reset(); }

void hk_begin(int win) {
    default_layer = win ? 2 : 0;
    hk_stub_reset();
}

static void matrix_set(keypos_t p, bool on) {
    if (p.row >= MATRIX_ROWS || p.col >= MATRIX_COLS) return;
    if (on) {
        raw_matrix[p.row] |= (1UL << p.col);
        matrix[p.row] |= (1UL << p.col);
    } else {
        raw_matrix[p.row] &= ~(1UL << p.col);
        matrix[p.row] &= ~(1UL << p.col);
    }
}

void hk_press(keypos_t p) {
    matrix_set(p, true);
    hk_inject(p, true);
}
void hk_release(keypos_t p) {
    matrix_set(p, false);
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
    if (p.row >= MATRIX_ROWS || p.col >= MATRIX_COLS) return;
    if (down) raw_matrix[p.row] |= (1UL << p.col);
    else raw_matrix[p.row] &= ~(1UL << p.col);
}
bool hk_raw_get(keypos_t p) {
    if (p.row >= MATRIX_ROWS || p.col >= MATRIX_COLS) return false;
    return (raw_matrix[p.row] & (1UL << p.col)) != 0;
}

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
/* 键名表                                                              */
/* ------------------------------------------------------------------ */
typedef struct {
    const char *name;
    uint16_t    kc;
} hk_name_t;

static const hk_name_t hk_names[] = {
    {"A", KC_A},     {"B", KC_B},     {"C", KC_C},     {"D", KC_D},     {"E", KC_E},
    {"F", KC_F},     {"G", KC_G},     {"H", KC_H},     {"I", KC_I},     {"J", KC_J},
    {"K", KC_K},     {"L", KC_L},     {"M", KC_M},     {"N", KC_N},     {"O", KC_O},
    {"P", KC_P},     {"Q", KC_Q},     {"R", KC_R},     {"S", KC_S},     {"T", KC_T},
    {"U", KC_U},     {"V", KC_V},     {"W", KC_W},     {"X", KC_X},     {"Y", KC_Y},
    {"Z", KC_Z},     {"0", KC_0},     {"1", KC_1},     {"2", KC_2},     {"3", KC_3},
    {"4", KC_4},     {"5", KC_5},     {"6", KC_6},     {"7", KC_7},     {"8", KC_8},
    {"9", KC_9},     {"ESC", KC_ESC}, {"ENT", KC_ENT}, {"ENTER", KC_ENT},
    {"SPC", KC_SPC}, {"SPACE", KC_SPC}, {"BSPC", KC_BSPC}, {"BACKSPACE", KC_BSPC},
    {"TAB", KC_TAB}, {"HOME", KC_HOME}, {"END", KC_END}, {"PGUP", KC_PGUP},
    {"PGDN", KC_PGDN}, {"LEFT", KC_LEFT}, {"RGHT", KC_RGHT}, {"RIGHT", KC_RGHT},
    {"DOWN", KC_DOWN}, {"UP", KC_UP}, {"DEL", KC_DEL}, {"DELETE", KC_DEL},
    {"INS", KC_INS}, {"MINS", KC_MINS}, {"EQL", KC_EQL}, {"LBRC", KC_LBRC},
    {"RBRC", KC_RBRC}, {"BSLS", KC_BSLS}, {"SCLN", KC_SCLN}, {"QUOT", KC_QUOT},
    {"GRV", KC_GRV}, {"COMM", KC_COMM}, {"DOT", KC_DOT}, {"SLSH", KC_SLSH},
    {"CAPS", KC_CAPS},
    {"F1", KC_F1},   {"F2", KC_F2},   {"F3", KC_F3},   {"F4", KC_F4},   {"F5", KC_F5},
    {"F6", KC_F6},   {"F7", KC_F7},   {"F8", KC_F8},   {"F9", KC_F9},   {"F10", KC_F10},
    {"F11", KC_F11}, {"F12", KC_F12},
    {"VOLD", KC_VOLD}, {"VOLU", KC_VOLU}, {"MUTE", KC_MUTE}, {"BRIU", KC_BRIU},
    {"BRID", KC_BRID}, {"MPLY", KC_MPLY}, {"MPRV", KC_MPRV}, {"MNXT", KC_MNXT},
    {NULL, 0},
};

static bool name_to_kc(const char *name, uint16_t *out) {
    for (int i = 0; hk_names[i].name; i++) {
        if (strcmp(hk_names[i].name, name) == 0) {
            *out = hk_names[i].kc;
            return true;
        }
    }
    return false;
}

/* 修饰名 → HID 位 */
static bool name_to_mod(const char *name, uint8_t *out) {
    if (!strcmp(name, "CTL") || !strcmp(name, "LCTL") || !strcmp(name, "CTRL")) *out = MOD_LCTL;
    else if (!strcmp(name, "RCTL")) *out = MOD_RCTL;
    else if (!strcmp(name, "SFT") || !strcmp(name, "LSFT") || !strcmp(name, "SHIFT")) *out = MOD_LSFT;
    else if (!strcmp(name, "RSFT")) *out = MOD_RSFT;
    else if (!strcmp(name, "ALT") || !strcmp(name, "LALT")) *out = MOD_LALT;
    else if (!strcmp(name, "RALT")) *out = MOD_RALT;
    else if (!strcmp(name, "GUI") || !strcmp(name, "LGUI")) *out = MOD_LGUI;
    else if (!strcmp(name, "RGUI")) *out = MOD_RGUI;
    else return false;
    return true;
}

/* 解析 "MOD+...+KEY"；别名表见 host.c 头注释 */
static bool parse_action(const char *tok, uint16_t *kc, uint8_t *mods) {
    char buf[64];
    if (strlen(tok) >= sizeof(buf)) return false;
    strcpy(buf, tok);

    /* 组合别名（不可与键名冲突的多字符缩写） */
    struct {
        const char *alias;
        const char *expand;
    } aliases[] = {
        {"CX", "CTL+X"},  {"CC", "CTL+C"}, {"CV", "CTL+V"}, {"CZ", "CTL+Z"},
        {"CA", "CTL+A"},  {"CF", "CTL+F"}, {"CB", "CTL+B"},
        {"SE", "SFT+END"}, {"SH", "SFT+HOME"}, {"SD", "SFT+DOWN"},
        {"SU", "SFT+UP"},  {"SL", "SFT+LEFT"}, {"SR", "SFT+RGHT"},
        {"SEN", "SFT+ENT"}, {"STAB", "SFT+TAB"},
        {NULL, NULL},
    };
    for (int i = 0; aliases[i].alias; i++) {
        if (!strcmp(buf, aliases[i].alias)) {
            strcpy(buf, aliases[i].expand);
            break;
        }
    }

    *mods = 0;
    char *p = buf;
    for (;;) {
        char *plus = strchr(p, '+');
        if (!plus) break;
        *plus = 0;
        uint8_t m;
        if (!name_to_mod(p, &m)) return false;
        *mods |= m;
        p = plus + 1;
    }
    return name_to_kc(p, kc);
}

/* ------------------------------------------------------------------ */
/* 动作推导                                                            */
/* ------------------------------------------------------------------ */
#define HK_MAX_ACTIONS 512
typedef struct {
    uint16_t kc;
    uint8_t  mods;
} hk_action_t;

static hk_action_t s_actions[HK_MAX_ACTIONS];
static unsigned    s_action_count;
static unsigned    s_action_done;

/* 重新扫描帧日志，填充动作表（惰性） */
static void build_actions(void) {
    uint16_t held[6] = {0};
    uint8_t  nheld   = 0;
    s_action_count   = 0;

    for (unsigned i = 0; i < hf_frame_count; i++) {
        const hf_frame_t *f = &hf_frames[i];
        if (f->kind != HF_KBD) continue;

        /* 本帧按键集合 */
        uint16_t cur[6] = {0};
        uint8_t  ncur   = 0;
        for (int k = 0; k < f->nkeys; k++) cur[ncur++] = f->keys[k];

        /* 新出现的键 → 新动作（记按下帧的修饰） */
        for (uint8_t a = 0; a < ncur; a++) {
            bool was = false;
            for (uint8_t b = 0; b < nheld; b++)
                if (held[b] == cur[a]) was = true;
            if (!was && s_action_count < HK_MAX_ACTIONS) {
                s_actions[s_action_count].kc   = cur[a];
                s_actions[s_action_count].mods = f->mods;
                s_action_count++;
            }
        }
        /* 键消失 → 动作结束（不记录，只看总数） */
        memcpy(held, cur, sizeof(cur));
        nheld = ncur;
    }
    s_action_done = 1;
}

unsigned hk_action_count(void) {
    build_actions();
    return s_action_count;
}

bool hk_action_at(unsigned i, uint16_t *kc, uint8_t *mods) {
    build_actions();
    if (i >= s_action_count) return false;
    if (kc) *kc = s_actions[i].kc;
    if (mods) *mods = s_actions[i].mods;
    return true;
}

/* ------------------------------------------------------------------ */
/* 断言输出                                                            */
/* ------------------------------------------------------------------ */
const char *hk_case_id   = "";
int         hk_case_fail = 0;

void hk_fail(const char *fmt, ...) {
    hk_case_fail++;
    printf("    \xE2\x9C\x97 %s: ", hk_case_id);
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

void hk_info(const char *fmt, ...) {
    printf("    · ");
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

/* 键码 → 可读名（失败信息用） */
static const char *kc_name(uint16_t kc) {
    for (int i = 0; hk_names[i].name; i++)
        if (hk_names[i].kc == kc) return hk_names[i].name;
    static char buf[32];
    snprintf(buf, sizeof(buf), "0x%04X", kc);
    return buf;
}

static void fmt_action(char *out, size_t n, uint16_t kc, uint8_t mods) {
    char mods_buf[32] = {0};
    if (mods & MOD_LCTL) strcat(mods_buf, "CTL+");
    if (mods & MOD_RCTL) strcat(mods_buf, "RCTL+");
    if (mods & MOD_LSFT) strcat(mods_buf, "SFT+");
    if (mods & MOD_RSFT) strcat(mods_buf, "RSFT+");
    if (mods & MOD_LALT) strcat(mods_buf, "ALT+");
    if (mods & MOD_RALT) strcat(mods_buf, "RALT+");
    if (mods & MOD_LGUI) strcat(mods_buf, "GUI+");
    if (mods & MOD_RGUI) strcat(mods_buf, "RGUI+");
    snprintf(out, n, "%s%s", mods_buf, kc_name(kc));
}

void hk_expect_actions(const char *expected) {
    build_actions();

    /* 解析期望 */
    hk_action_t exp[HK_MAX_ACTIONS];
    unsigned    nexp = 0;
    if (expected && *expected) {
        char buf[1024];
        strncpy(buf, expected, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = 0;
        char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            while (*tok == ' ') tok++;
            uint16_t kc;
            uint8_t  mods;
            if (!parse_action(tok, &kc, &mods)) {
                hk_fail("期望串含未知记号 '%s'（检查 host.c 别名表）", tok);
                return;
            }
            exp[nexp].kc   = kc;
            exp[nexp].mods = mods;
            nexp++;
        }
    }

    if (nexp != s_action_count) {
        hk_fail("动作数不符：期望 %u，实际 %u", nexp, s_action_count);
    }
    unsigned n = nexp < s_action_count ? nexp : s_action_count;
    for (unsigned i = 0; i < n; i++) {
        if (exp[i].kc != s_actions[i].kc || exp[i].mods != s_actions[i].mods) {
            char e[64], a[64];
            fmt_action(e, sizeof(e), exp[i].kc, exp[i].mods);
            fmt_action(a, sizeof(a), s_actions[i].kc, s_actions[i].mods);
            hk_fail("第 %u 个动作不符：期望 %s，实际 %s", i + 1, e, a);
        }
    }
    if (nexp != s_action_count) {
        /* 附带完整实际序列，便于定位 */
        char line[1024] = {0};
        for (unsigned i = 0; i < s_action_count; i++) {
            char a[64];
            fmt_action(a, sizeof(a), s_actions[i].kc, s_actions[i].mods);
            strncat(line, a, sizeof(line) - strlen(line) - 2);
            if (i + 1 < s_action_count) strncat(line, ",", 2);
        }
        hk_info("实际动作序列：%s", line[0] ? line : "(空)");
    }
}

void hk_expect_zero_frames(void) {
    if (hf_frame_count != 0) {
        hk_fail("期望零帧，实际 %u 帧", hf_frame_count);
        for (unsigned i = 0; i < hf_frame_count && i < 8; i++) {
            const hf_frame_t *f = &hf_frames[i];
            if (f->kind == HF_KBD) {
                char a[64] = {0};
                for (int k = 0; k < f->nkeys; k++) {
                    char t[32];
                    fmt_action(t, sizeof(t), f->keys[k], 0);
                    strcat(a, t);
                    if (k + 1 < f->nkeys) strcat(a, ",");
                }
                hk_info("  帧%u: 键盘 mods=0x%02X keys=[%s]", i, f->mods, a);
            } else if (f->kind == HF_MOUSE) {
                hk_info("  帧%u: 鼠标 btn=0x%02X (%d,%d v%d)", i, f->buttons, f->x, f->y, f->v);
            } else {
                hk_info("  帧%u: 消费/系统 usage=0x%02X", i, f->usage);
            }
        }
    }
}

void hk_expect_frame_count(unsigned n) {
    if (hf_frame_count != n) hk_fail("帧数不符：期望 %u，实际 %u", n, hf_frame_count);
}

void hk_expect_action_count(unsigned n) {
    unsigned got = hk_action_count();
    if (got != n) hk_fail("动作数不符：期望 %u，实际 %u", n, got);
}

void hk_expect_layer_mask(layer_state_t mask) {
    layer_state_t got = hk_layer_state() | hk_default_state();
    if (got != mask) hk_fail("层状态不符：期望 0x%08X，实际 0x%08X（最高层 %d）", (unsigned)mask, (unsigned)got,
                             hk_highest_layer());
}

void hk_expect_layer(uint8_t layer) { hk_expect_layer_mask(1UL << layer); }

void hk_expect_default_layer(uint8_t layer) {
    if (hk_default_layer() != layer) hk_fail("默认层不符：期望 %u，实际 %u", layer, hk_default_layer());
}

void hk_expect_held(const char *expected_keys) {
    uint16_t exp[6] = {0};
    unsigned nexp   = 0;
    if (expected_keys && *expected_keys) {
        char buf[256];
        strncpy(buf, expected_keys, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = 0;
        char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            uint16_t kc;
            uint8_t  mods;
            if (!parse_action(tok, &kc, &mods) || mods) {
                hk_fail("held 期望串非法 '%s'", tok);
                return;
            }
            exp[nexp++] = kc;
        }
    }
    unsigned got = hk_kbd_nkeys();
    if (got != nexp) hk_fail("按住键数不符：期望 %u，实际 %u", nexp, got);
    for (unsigned i = 0; i < nexp; i++) {
        bool found = false;
        for (int k = 0; k < 6; k++)
            if (hk_kbd_key(k) == exp[i]) found = true;
        if (!found) hk_fail("缺少按住键 %s", kc_name(exp[i]));
    }
}

void hk_expect_action_mods(unsigned i, uint8_t mods) {
    build_actions();
    if (i >= s_action_count) {
        hk_fail("第 %u 个动作不存在（共 %u）", i + 1, s_action_count);
        return;
    }
    if (s_actions[i].mods != mods) hk_fail("第 %u 个动作修饰不符：期望 0x%02X，实际 0x%02X", i + 1, mods, s_actions[i].mods);
}

/* ------------------------------------------------------------------ */
/* 灯光断言                                                            */
/* ------------------------------------------------------------------ */
void hk_expect_led(int index, uint8_t r, uint8_t g, uint8_t b) {
    hk_led_t l = hk_led(index);
    if (!l.written) {
        hk_fail("LED %d 未被写入（期望 RGB(%u,%u,%u)）", index, r, g, b);
        return;
    }
    int dr = (int)l.r - r, dg = (int)l.g - g, db = (int)l.b - b;
    if (dr < 0) dr = -dr;
    if (dg < 0) dg = -dg;
    if (db < 0) db = -db;
    if (dr > 8 || dg > 8 || db > 8)
        hk_fail("LED %d 颜色不符：期望 RGB(%u,%u,%u)，实际 RGB(%u,%u,%u)", index, r, g, b, l.r, l.g, l.b);
}

void hk_expect_led_written(int index, bool written) {
    hk_led_t l = hk_led(index);
    if (l.written != written) hk_fail("LED %d 写入状态不符：期望 %s", index, written ? "写过" : "未写");
}

/* 相对判据（对应 X-07：跟随亮度策略不锁绝对值，只锁颜色家族/可区分） */
void hk_expect_led_class(int index, char cls) {
    hk_led_t l = hk_led(index);
    if (!l.written) {
        hk_fail("LED %d 未写入（期望颜色家族 '%c'）", index, cls);
        return;
    }
    int r = l.r, g = l.g, b = l.b;
    const char *name = "?";
    switch (cls) {
        case 'r':
            name = "红";
            if (!(r >= 30 && r >= g + 20 && r >= b + 20)) hk_fail("LED %d 非红：RGB(%d,%d,%d)", index, r, g, b);
            break;
        case 'g':
            name = "绿";
            if (!(g >= 30 && g >= r + 20 && g >= b + 20)) hk_fail("LED %d 非绿：RGB(%d,%d,%d)", index, r, g, b);
            break;
        case 'b':
            name = "蓝";
            if (!(b >= 30 && b >= r + 20 && b >= g + 20)) hk_fail("LED %d 非蓝：RGB(%d,%d,%d)", index, r, g, b);
            break;
        case 'o':
            name = "橙";
            if (!(r >= 30 && r > g + 10 && g > b + 10)) hk_fail("LED %d 非橙：RGB(%d,%d,%d)", index, r, g, b);
            break;
        case 'y':
            name = "黄";
            if (!(r >= 30 && g >= 30 && r > b + 20 && g > b + 20 && abs(r - g) <= 40))
                hk_fail("LED %d 非黄：RGB(%d,%d,%d)", index, r, g, b);
            break;
        case 'p':
            name = "紫";
            if (!(r >= 20 && b >= 20 && r > g + 15 && b > g + 15 && b >= r))
                hk_fail("LED %d 非紫：RGB(%d,%d,%d)", index, r, g, b);
            break;
        case 'm':
            name = "洋红";
            if (!(r >= 20 && b >= 20 && r > g + 15 && b > g + 15 && r > b))
                hk_fail("LED %d 非洋红：RGB(%d,%d,%d)", index, r, g, b);
            break;
        case 'c':
            name = "青";
            if (!(g >= 20 && b >= 20 && g > r + 15 && b > r + 15)) hk_fail("LED %d 非青：RGB(%d,%d,%d)", index, r, g, b);
            break;
        default: hk_fail("未知颜色分类 '%c'", cls); return;
    }
    (void)name;
}

void hk_expect_user_leds(const char *expected) {
    bool exp[RGB_MATRIX_LED_COUNT];
    memset(exp, 0, sizeof(exp));
    if (expected && *expected) {
        char buf[256];
        strncpy(buf, expected, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = 0;
        char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            int idx = atoi(tok);
            if (idx >= 0 && idx < RGB_MATRIX_LED_COUNT) exp[idx] = true;
        }
    }
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        bool got = hk_led_user_written(i);
        if (exp[i] != got) hk_fail("用户渲染 LED %d：期望%s写，实际%s写", i, exp[i] ? "" : "不", got ? "" : "不");
    }
}

/* ------------------------------------------------------------------ */
/* 鼠标 / 消费键断言                                                   */
/* ------------------------------------------------------------------ */
void hk_expect_mouse_buttons(uint8_t buttons) {
    const hf_frame_t *last = NULL;
    for (unsigned i = hf_frame_count; i > 0; i--) {
        if (hf_frames[i - 1].kind == HF_MOUSE) {
            last = &hf_frames[i - 1];
            break;
        }
    }
    if (!last) {
        hk_fail("没有任何鼠标帧（期望按键位 0x%02X）", buttons);
        return;
    }
    if (last->buttons != buttons) hk_fail("鼠标按键位不符：期望 0x%02X，实际 0x%02X", buttons, last->buttons);
}

void hk_expect_mouse_move(int8_t dx_sign, int8_t dy_sign) {
    for (unsigned i = 0; i < hf_frame_count; i++) {
        const hf_frame_t *f = &hf_frames[i];
        if (f->kind != HF_MOUSE) continue;
        bool okx = (dx_sign == 0) || (dx_sign > 0 ? f->x > 0 : f->x < 0);
        bool oky = (dy_sign == 0) || (dy_sign > 0 ? f->y > 0 : f->y < 0);
        if (okx && oky) return;
    }
    hk_fail("没有方向匹配的鼠标移动帧（期望 dx%s, dy%s）", dx_sign > 0 ? ">0" : dx_sign < 0 ? "<0" : "任意",
            dy_sign > 0 ? ">0" : dy_sign < 0 ? "<0" : "任意");
}

void hk_expect_mouse_wheel(int8_t sign) {
    for (unsigned i = 0; i < hf_frame_count; i++) {
        const hf_frame_t *f = &hf_frames[i];
        if (f->kind != HF_MOUSE) continue;
        if (sign > 0 && f->v > 0) return;
        if (sign < 0 && f->v < 0) return;
    }
    hk_fail("没有方向匹配的滚轮帧（期望 v%s0）", sign > 0 ? ">" : "<");
}

void hk_expect_no_keyboard_frames(void) {
    for (unsigned i = 0; i < hf_frame_count; i++)
        if (hf_frames[i].kind == HF_KBD) {
            hk_fail("出现了键盘帧（期望无键盘发键），首个在第 %u 帧", i);
            return;
        }
}

void hk_expect_consumer(const char *expected_usages) {
    uint16_t exp[16];
    unsigned nexp = 0;
    if (expected_usages && *expected_usages) {
        char buf[256];
        strncpy(buf, expected_usages, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = 0;
        char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            while (*tok == ' ') tok++;
            uint16_t kc;
            if (!name_to_kc(tok, &kc)) {
                hk_fail("消费键期望串含未知记号 '%s'", tok);
                return;
            }
            exp[nexp++] = kc;
        }
    }
    uint16_t got[16];
    unsigned ngot = 0;
    for (unsigned i = 0; i < hf_frame_count && ngot < 16; i++) {
        const hf_frame_t *f = &hf_frames[i];
        if ((f->kind == HF_CONSUMER || f->kind == HF_SYSTEM) && f->usage) got[ngot++] = f->usage;
    }
    if (ngot != nexp) {
        hk_fail("消费键帧数不符：期望 %u，实际 %u", nexp, ngot);
        return;
    }
    for (unsigned i = 0; i < nexp; i++) {
        if (got[i] != exp[i]) hk_fail("第 %u 个消费键不符：期望 0x%02X，实际 0x%02X", i + 1, exp[i], got[i]);
    }
}

/* ------------------------------------------------------------------ */
/* 用例运行器（fork 隔离 + 超时）                                      */
/* ------------------------------------------------------------------ */
extern const hk_test_t hk_test_table[];
extern const unsigned  hk_test_total;

unsigned hk_test_pass;
unsigned hk_test_fail;

static void run_one(const hk_test_t *t) {
    int   fd[2];
    pid_t pid;
    if (pipe(fd) != 0) {
        printf("FAIL %-16s %s（pipe 失败）\n", t->id, t->name);
        hk_test_fail++;
        return;
    }
    pid = fork();
    if (pid < 0) {
        printf("FAIL %-16s %s（fork 失败）\n", t->id, t->name);
        hk_test_fail++;
        close(fd[0]);
        close(fd[1]);
        return;
    }
    if (pid == 0) {
        /* 子进程：独立全局状态与实现静态状态 */
        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        close(fd[1]);
        alarm(10);
        hk_case_id   = t->id;
        hk_case_fail = 0;
        t->fn();
        fflush(NULL);
        _exit(hk_case_fail ? 1 : 0);
    }

    close(fd[1]);
    char   out[16384] = {0};
    size_t used       = 0;
    ssize_t n;
    while ((n = read(fd[0], out + used, sizeof(out) - 1 - used)) > 0) used += (size_t)n;
    out[used] = 0;
    close(fd[0]);

    int status = 0;
    waitpid(pid, &status, 0);
    bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0;

    if (ok) {
        hk_test_pass++;
        printf("PASS %-16s %s\n", t->id, t->name);
    } else {
        hk_test_fail++;
        if (WIFSIGNALED(status)) {
            printf("FAIL %-16s %s（子进程被信号 %d 终止：崩溃或超时）\n", t->id, t->name, WTERMSIG(status));
        } else {
            printf("FAIL %-16s %s\n", t->id, t->name);
        }
        fputs(out, stdout);
    }
}

int hk_run_all(const char *filter) {
    printf("== 用例执行（filter=%s）==\n", filter && *filter ? filter : "全部");
    for (unsigned i = 0; i < hk_test_total; i++) {
        const hk_test_t *t = &hk_test_table[i];
        if (filter && *filter && !strstr(t->id, filter) && !strstr(t->name, filter) && !strstr(t->group, filter))
            continue;
        run_one(t);
    }
    printf("\n== 汇总 ==\n通过 %u / 失败 %u / 合计 %u\n", hk_test_pass, hk_test_fail, hk_test_pass + hk_test_fail);
    return hk_test_fail == 0 ? 0 : 1;
}
