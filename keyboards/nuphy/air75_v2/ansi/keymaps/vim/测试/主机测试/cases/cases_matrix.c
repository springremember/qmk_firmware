/*
 * 组合矩阵基线（测试规则 X-16 / README §5.2「矩阵测试无 NEW-FAIL」）
 *
 * 做法：对「模式 × 修饰 × 键 × count」的确定性交叉组合，记录一帧不差的签名
 *       （键码/修饰/帧类型/鼠标字段/层状态），首次运行生成基线，后续运行逐条比对；
 *       基线存在而签名变化 = NEW-FAIL。
 * 这是对「组合交叉」的回归基线；原厂 0-4 层逐格快照由静态检查 S-2-03 覆盖。
 */
#include <stdio.h>
#include <string.h>

#include "cases.h"

#define MATRIX_MAX 256
#define MATRIX_PATH_DEFAULT "../基线/组合矩阵.txt"

typedef struct {
    char    id[48];
    void (*setup)(void);
    uint8_t mods;
    uint8_t keyr, keyc;
    int     count;
} mcombo_t;

static void m_insert(void) { h_boot(1); h_sync_cursor(); }
static void m_normal(void) { h_boot(1); ENTER_NORMAL(); }
static void m_visual(void) { h_boot(1); ENTER_VISUAL(); }
static void m_vline(void) { h_boot(1); ENTER_VLINE(); }
static void m_dop(void) { h_boot(1); ENTER_OP(POS_D); }
static void m_cop(void) { h_boot(1); ENTER_OP(POS_C); }
static void m_yop(void) { h_boot(1); ENTER_OP(POS_Y); }
static void m_mouse(void) { h_boot(1); ENTER_MOUSE(); }

typedef struct {
    const char *name;
    void (*setup)(void);
} mmode_t;

static const mmode_t MODES[] = {
    {"insert", m_insert}, {"normal", m_normal}, {"visual", m_visual}, {"vline", m_vline},
    {"dop", m_dop},       {"cop", m_cop},       {"yop", m_yop},       {"mouse", m_mouse},
};

static const struct {
    const char *name;
    uint8_t     mods;
    uint8_t     pos_row, pos_col;
} MODS[] = {
    {"none", 0, 0, 0},
    {"lsft", MOD_BIT_LSHIFT, POS_LSFT},
    {"lctl", MOD_BIT_LCTRL, POS_LCTL},
    {"lalt", MOD_BIT_LALT, POS_LALT_MAC},
};

static const struct {
    const char *name;
    uint8_t     row, col;
} KEYS[] = {
    {"h", POS_H}, {"w", POS_W}, {"x", POS_X}, {"d", POS_D}, {"y", POS_Y},
    {"dot", POS_DOT}, {"spc", POS_SPC}, {"ent", POS_ENT},
};

/* FNV-1a 64 */
static void sig_bytes(uint64_t *h, const void *p, size_t n) {
    const unsigned char *b = (const unsigned char *)p;
    for (size_t i = 0; i < n; i++) {
        *h ^= b[i];
        *h *= 1099511628211ULL;
    }
}

static void mod_press(uint8_t mods) {
    if (mods == MOD_BIT_LSHIFT) h_press(4, 0);
    else if (mods == MOD_BIT_LCTRL) h_press(5, 0);
    else if (mods) h_press(5, 1); /* Mac 左 Alt */
}

static void mod_release(uint8_t mods) {
    if (mods == MOD_BIT_LSHIFT) h_release(4, 0);
    else if (mods == MOD_BIT_LCTRL) h_release(5, 0);
    else if (mods) h_release(5, 1);
}

static uint64_t run_combo(const mcombo_t *c) {
    c->setup();
    h_sync_cursor();
    int m = h_mark();
    if (c->count > 1) h_tap(POS_3);
    if (c->mods) mod_press(c->mods);
    h_tap(c->keyr, c->keyc);
    if (c->mods) mod_release(c->mods);

    uint64_t h = 1469598103934665603ULL;
    for (int i = m; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        unsigned char t = (unsigned char)f->type;
        sig_bytes(&h, &t, 1);
        sig_bytes(&h, &f->mods, 1);
        sig_bytes(&h, f->keys, sizeof(f->keys));
        sig_bytes(&h, &f->usage, sizeof(f->usage));
        sig_bytes(&h, &f->buttons, 1);
        sig_bytes(&h, &f->x, 1);
        sig_bytes(&h, &f->y, 1);
        sig_bytes(&h, &f->v, 1);
        sig_bytes(&h, &f->h, 1);
    }
    layer_state_t st = h_layer_state();
    sig_bytes(&h, &st, sizeof(st));
    return h;
}

int h_matrix_run(const char *path, int create) {
    static mcombo_t combos[MATRIX_MAX];
    int             n = 0;
    for (size_t mi = 0; mi < ARRAY_SIZE(MODES); mi++) {
        for (size_t mo = 0; mo < ARRAY_SIZE(MODS); mo++) {
            for (size_t k = 0; k < ARRAY_SIZE(KEYS); k++) {
                for (int cnt = 1; cnt <= 3; cnt += 2) {
                    if (n >= MATRIX_MAX) break;
                    mcombo_t *c = &combos[n++];
                    snprintf(c->id, sizeof(c->id), "M-%s-%s-%s-c%d", MODES[mi].name, MODS[mo].name,
                             KEYS[k].name, cnt);
                    c->setup = MODES[mi].setup;
                    c->mods  = MODS[mo].mods;
                    c->keyr  = KEYS[k].row;
                    c->keyc  = KEYS[k].col;
                    c->count = cnt;
                }
            }
        }
    }

    uint64_t sigs[MATRIX_MAX];
    for (int i = 0; i < n; i++) sigs[i] = run_combo(&combos[i]);

    if (create) {
        FILE *f = fopen(path, "w");
        if (!f) {
            printf("矩阵：无法写入基线 %s\n", path);
            return 1;
        }
        fprintf(f, "# 组合矩阵基线（自动生成，勿手改）；共 %d 条\n", n);
        for (int i = 0; i < n; i++) fprintf(f, "%s %016llx\n", combos[i].id, (unsigned long long)sigs[i]);
        fclose(f);
        printf("矩阵：已写入基线 %s（%d 条组合）\n", path, n);
        return 0;
    }

    FILE *f = fopen(path, "r");
    if (!f) {
        printf("矩阵：基线不存在 %s（请先运行 --matrix-update）\n", path);
        return 1;
    }
    char     line[160];
    int      new_fail = 0, missing = 0, checked = 0;
    int      seen[MATRIX_MAX] = {0};
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#') continue;
        char     id[48];
        unsigned long long sig;
        if (sscanf(line, "%47s %llx", id, &sig) != 2) continue;
        for (int i = 0; i < n; i++) {
            if (strcmp(combos[i].id, id) == 0) {
                seen[i] = 1;
                checked++;
                if (sigs[i] != sig) {
                    printf("矩阵 NEW-FAIL：%s（基线 %016llx，现在 %016llx）\n", id, sig,
                           (unsigned long long)sigs[i]);
                    new_fail++;
                }
                break;
            }
        }
    }
    fclose(f);
    for (int i = 0; i < n; i++) {
        if (!seen[i]) {
            printf("矩阵新增组合（基线缺失）：%s\n", combos[i].id);
            missing++;
        }
    }
    printf("矩阵：基线 %d 条，本次 %d 条组合；NEW-FAIL=%d，新增=%d\n", checked, n, new_fail, missing);
    if (new_fail == 0 && missing == 0) printf("矩阵判定：PASS（对基线无 NEW-FAIL）\n");
    else printf("矩阵判定：FAIL\n");
    return new_fail + missing;
}
