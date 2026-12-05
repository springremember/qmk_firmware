/*
 * 宿主语义回放 —— 固件帧追踪器
 *
 * 作用：用 A 版主机夹具（真实实现源码 + QMK stub）执行一组 Vim 操作，
 *       把固件实际发往宿主的 HID 帧输出为 JSON，供 replay.js 在 Chromium
 *       <textarea> 中重放，断言最终文本 / 选区 / 剪贴板。
 *
 * 为什么需要它：
 *   现有 A/B 测试是帧级断言（发了哪些键），无法证明宿主最终文本正确。
 *   本追踪器把「实现 → 帧」这一段固定下来，重放器再把「帧 → 宿主结果」
 *   这一段固定下来；两层合起来才是验收。
 *
 * 用法：
 *   ./out/trace_runner <scenario>
 *   ./out/trace_runner --list
 *
 * 只读约束：不改实现；只调用 harness 公开 API。
 */
#include <stdio.h>
#include <string.h>

#include "cases.h"
#include "keys.h"

typedef void (*scenario_fn)(void);

typedef struct {
    const char  *name;
    scenario_fn  fn;
} scenario_t;

/* ---------------- 场景（与 replay.js 的 id 一一对应） ---------------- */

/* Visual 反向水平：从 f 进入，h h，y */
static void sc_vhh_y(void) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_H);
    h_tap(POS_H);
    h_tap(POS_Y);
}

/* Visual 反向水平跨锚点 ≥3 列：v h h h y */
static void sc_vhhh_y(void) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_H);
    h_tap(POS_H);
    h_tap(POS_H);
    h_tap(POS_Y);
}

/* Visual + count 左移：v 3 h d */
static void sc_v3h_d(void) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_3);
    h_tap(POS_H);
    h_tap(POS_D);
}

/* Visual 纵向上：v k d（宿主应删「abc\nd」，剩 ef） */
static void sc_vk_d(void) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_K);
    h_tap(POS_D);
}

/* Visual 词左：v b d */
static void sc_vb_d(void) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_B);
    h_tap(POS_D);
}

/* Visual 行首：v 0 d */
static void sc_v0_d(void) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(P_0);
    h_tap(POS_D);
}

/* Visual 文档首：v g g d */
static void sc_vgg_d(void) {
    SETUP_MAC();
    ENTER_VISUAL();
    h_tap(POS_G);
    h_tap(POS_G);
    h_tap(POS_D);
}

/* 行级 yank + p：yy p */
static void sc_yy_p(void) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_Y);
    h_tap(POS_Y);
    h_tap(POS_P);
}

/* 行级 delete + p：dd p */
static void sc_dd_p(void) {
    SETUP_MAC();
    ENTER_NORMAL();
    h_tap(POS_D);
    h_tap(POS_D);
    h_tap(POS_P);
}

/* 行选 yank + p：V y p */
static void sc_V_y_p(void) {
    SETUP_MAC();
    ENTER_VLINE();
    h_tap(POS_Y);
    h_tap(POS_P);
}

/* Fn 层 Caps：按住 Fn，轻点 Caps（应只发 KC_CAPS，不应带 LCTL） */
static void sc_fn_caps(void) {
    SETUP_MAC();
    h_press(P_FN);
    h_tap(P_CAPS);
    h_release(P_FN);
}

/* Fn 层 Caps + F1：按住 Fn + Caps，轻点 F1（应只发 F1，不应带 LCTL） */
static void sc_fn_caps_f1(void) {
    SETUP_MAC();
    h_press(P_FN);
    h_press(P_CAPS);
    h_tap(P_F1);
    h_release(P_CAPS);
    h_release(P_FN);
}

static const scenario_t k_scenarios[] = {
    {"vhh_y", sc_vhh_y},
    {"vhhh_y", sc_vhhh_y},
    {"v3h_d", sc_v3h_d},
    {"vk_d", sc_vk_d},
    {"vb_d", sc_vb_d},
    {"v0_d", sc_v0_d},
    {"vgg_d", sc_vgg_d},
    {"yy_p", sc_yy_p},
    {"dd_p", sc_dd_p},
    {"V_y_p", sc_V_y_p},
    {"fn_caps", sc_fn_caps},
    {"fn_caps_f1", sc_fn_caps_f1},
};

static const char *frame_type_name(frame_type_t t) {
    switch (t) {
        case FRAME_KBD:      return "kbd";
        case FRAME_CONSUMER: return "consumer";
        case FRAME_SYSTEM:   return "system";
        case FRAME_MOUSE:    return "mouse";
        default:             return "unknown";
    }
}

static void dump_frames(const char *scenario) {
    printf("{\"scenario\":\"%s\",\"frames\":[", scenario);
    for (int i = 0; i < h_frame_count(); i++) {
        const frame_t *f = h_frame(i);
        if (i) printf(",");
        printf("{\"type\":\"%s\",\"mods\":%u,\"keys\":[",
               frame_type_name(f->type), (unsigned)f->mods);
        int first = 1;
        for (int k = 0; k < 6; k++) {
            if (!f->keys[k]) continue;
            if (!first) printf(",");
            printf("%u", (unsigned)f->keys[k]);
            first = 0;
        }
        printf("],\"usage\":%u,\"buttons\":%u}",
               (unsigned)f->usage, (unsigned)f->buttons);
    }
    printf("]}\n");
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "用法: %s <scenario>|--list\n", argv[0]);
        return 2;
    }
    if (!strcmp(argv[1], "--list")) {
        for (size_t i = 0; i < sizeof(k_scenarios) / sizeof(k_scenarios[0]); i++)
            printf("%s\n", k_scenarios[i].name);
        return 0;
    }

    const scenario_t *sc = NULL;
    for (size_t i = 0; i < sizeof(k_scenarios) / sizeof(k_scenarios[0]); i++) {
        if (!strcmp(argv[1], k_scenarios[i].name)) {
            sc = &k_scenarios[i];
            break;
        }
    }
    if (!sc) {
        fprintf(stderr, "未知场景: %s\n", argv[1]);
        return 2;
    }

    h_global_init();
    sc->fn();
    dump_frames(sc->name);
    return 0;
}
