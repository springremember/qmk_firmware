/*
 * 主机测试夹具（harness）公共接口
 *
 * 提供：虚拟时钟、矩阵注入（含同 scan 的 raw/matrix 双快照）、帧记录、
 * 层状态 / 灯光 / 鼠标观测、帧级断言。
 *
 * 约定：
 *   - 一个「动作」= 一份按下报告 + 一份松开报告；帧 = 一次 host_*_send。
 *   - 断言失败不中断用例（累计后统一判定），便于一次看到多处偏差。
 *   - 所有 API 均为纯 C，宿主 gcc 编译。
 */
#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include "quantum.h"

/* ------------------------------------------------------------------------- */
/* 帧模型                                                                     */
/* ------------------------------------------------------------------------- */
typedef enum {
    FRAME_KBD = 1,  /* 键盘报告（6KRO：mods + keys[6]） */
    FRAME_CONSUMER, /* 消费键报告（音量/亮度/媒体） */
    FRAME_SYSTEM,   /* 系统键报告（电源等） */
    FRAME_MOUSE,    /* 鼠标报告（不去重，每次调用都记） */
} frame_type_t;

typedef struct {
    frame_type_t type;
    uint8_t      mods;    /* FRAME_KBD：修饰位 */
    uint8_t      keys[6]; /* FRAME_KBD：已排序的 6KRO 键码，0 = 空 */
    uint16_t     usage;   /* FRAME_CONSUMER / FRAME_SYSTEM */
    uint8_t      buttons; /* FRAME_MOUSE */
    int8_t       x, y, v, h;
} frame_t;

/* ------------------------------------------------------------------------- */
/* 生命周期                                                                   */
/* ------------------------------------------------------------------------- */
void          h_reset(void);       /* 清空夹具状态（不含实现内部状态） */
void          h_boot(int mac_mode);/* 开机：默认层 + 调用实现初始化钩子 */
void          h_global_init(void); /* 进程启动时调用一次 */
void          h_set_default_layer(uint8_t layer);
layer_state_t h_layer_state(void);
layer_state_t h_default_layer(void);
layer_state_t h_effective(void);   /* layer_state | default_layer_state */
uint8_t       h_highest(void);
uint8_t       h_base_layer(void);  /* 按 default_layer 取 BASE：0 或 2 */
uint8_t       h_fn_layer(void);    /* 按 default_layer 取原厂 Fn：1 或 3 */

/* ------------------------------------------------------------------------- */
/* 虚拟时钟                                                                   */
/* ------------------------------------------------------------------------- */
void     h_set_time(uint32_t ms);
void     h_advance(uint32_t ms);
uint32_t h_now(void);

/* ------------------------------------------------------------------------- */
/* 矩阵注入                                                                   */
/* ------------------------------------------------------------------------- */
void h_press(uint8_t row, uint8_t col);   /* 置位 matrix+raw 并派发按下事件 */
void h_release(uint8_t row, uint8_t col); /* 清位并派发松开事件 */
void h_tap(uint8_t row, uint8_t col);     /* 按下 + 松开 */
void h_tap_n(uint8_t row, uint8_t col, int n);

/* 只改 raw（去抖前）或只改 matrix（去抖后），用于构造「同 scan」竞态 */
void h_raw_set(uint8_t row, uint8_t col, bool on);
void h_matrix_set(uint8_t row, uint8_t col, bool on);
void h_clear_matrix(void);
bool h_pressed(uint8_t row, uint8_t col);

uint16_t h_last_keycode(void); /* 最近一次事件解析出的键码 */
bool     h_last_consumed(void);/* 最近一次事件是否被实现吞掉 */
bool     h_impl_present(void); /* 被测实现是否提供 process_record_user */

/* 原厂处理链观测（夹具模拟 process_record_kb：user 放行后处理 QK_KB 原厂码） */
uint16_t h_kb_last_keycode(void);
int      h_kb_handled_count(void);
bool     h_kb_last_pressed(void);

/* 直接派发任意键码（用于重识别/分支顺序测试：绕过层表解析，但仍走原厂链） */
void h_dispatch_keycode(uint8_t row, uint8_t col, uint16_t keycode, bool pressed);

/* 直接跑 QMK 默认动作（不经过实现），供夹具自检验证 MO/TO/修饰等原语 */
void h_probe_keycode(uint16_t keycode, bool pressed);

/* ------------------------------------------------------------------------- */
/* 帧观测                                                                     */
/* ------------------------------------------------------------------------- */
int             h_mark(void);        /* 当前帧数（作为断言起点） */
int             h_frame_count(void);
const frame_t  *h_frame(int index);
void            h_frames_clear(void);
uint8_t         h_host_mods(void);   /* 最近一次键盘报告的修饰 */
bool            h_key_down(uint8_t kc);
uint8_t         h_mouse_buttons(void);
int             h_mouse_v(void); /* 当前滚轮状态（mousekey_on/off 记录） */

/* ------------------------------------------------------------------------- */
/* 帧级断言（全部为「从 mark 起」的断言）                                      */
/* ------------------------------------------------------------------------- */
void h_expect_since(int mark, const char *spec);
void h_expect_zero(int mark);       /* 无任何键/消费/鼠标动作帧（允许纯修饰帧） */
void h_expect_total_zero(int mark); /* 一个字面帧都没有（含纯修饰帧） */
void h_expect_layer(layer_state_t mask);
void h_expect_default(uint8_t layer);
void h_expect_highest(uint8_t layer);
void h_expect_insert_mode(void);
void h_expect_consumed(bool expect_consumed);
void h_expect_last_key(uint16_t kc);
void h_expect_mouse_since(int mark, const char *spec);

/* 自动游标断言：断言「上一次断言之后、到现在」产生的帧，断言后游标前移。
 * 这样用例里不必手工记录 mark；夹具 setup 结束时调用 h_sync_cursor() 归零。 */
void h_expect_auto(const char *spec);
void h_expect_zero_auto(void);
void h_expect_total_zero_auto(void);
void h_expect_mouse_auto(const char *spec);
void h_sync_cursor(void);

/* 灵活断言辅助：查询自 mark 起的帧 */
bool     h_has_chord_since(int mark, uint8_t mods, uint16_t kc);
int      h_count_key_press_since(int mark, uint16_t kc);
int      h_count_consumer_since(int mark, uint16_t usage);
int      h_find_chord_index(int mark, uint8_t mods, uint16_t kc);
uint32_t h_wait_ms_total(void);

/* 灯光 */
void h_render(void);            /* 调用实现的 rgb_matrix_indicators_user 并记录 */
bool h_led_user_ok(void);       /* 最近一次渲染 user 钩子是否返回 true（存在时） */
void h_expect_led(int index, int r, int g, int b); /* 兼容固定/跟随亮度两种策略 */
void h_expect_led_written_only(uint32_t mask);     /* 写过的 LED 索引集合 ⊆ mask（仅索引 <32） */
void h_expect_led_only_anchors(void);              /* 只允许写 LED 0 与 LED 80 */
void h_expect_led_written(int index, bool written);
bool h_led_last(int index, int *r, int *g, int *b);
bool h_side_last(int *r, int *g, int *b); /* 最近一次左侧 Vim 状态灯颜色（无写入返回 false） */

/* 失败记录 */
void        h_fail(const char *fmt, ...);
int         h_fail_count(void);
extern const char *h_case_id;

/* 帧转文字（失败 diff 用） */
const char *h_frame_str(const frame_t *f, char *buf, int bufsz);

/* ------------------------------------------------------------------------- */
/* 便捷宏                                                                     */
/* ------------------------------------------------------------------------- */
#define H_CHECK(expr)                                                      \
    do {                                                                   \
        if (!(expr)) h_fail("%s:%d 断言失败：%s", __FILE__, __LINE__, #expr); \
    } while (0)

#define EXPECT_KEYS(spec) h_expect_auto((spec))
#define EXPECT_ZERO() h_expect_zero_auto()
#define EXPECT_TOTAL_ZERO() h_expect_total_zero_auto()
#define EXPECT_MOUSE(spec) h_expect_mouse_auto((spec))
#define EXPECT_LAYER(mask) h_expect_layer((layer_state_t)(mask))
#define EXPECT_DEFAULT(layer) h_expect_default(layer)
#define EXPECT_HIGHEST(layer) h_expect_highest(layer)
#define EXPECT_INSERT() h_expect_insert_mode()
#define EXPECT_LAYER_HAS(layer) H_CHECK((layer_state & ((layer_state_t)1 << (layer))) != 0)
#define EXPECT_CONSUMED(v) h_expect_consumed(v)
#define EXPECT_LAST_KEY(kc) h_expect_last_key(kc)
#define EXPECT_LED(i, r, g, b) h_expect_led((i), (r), (g), (b))
#define EXPECT_LED_ONLY(mask) h_expect_led_written_only(mask)
#define EXPECT_LED_ONLY_ANCHORS() h_expect_led_only_anchors()
#define EXPECT_LED_WRITTEN(i, v) h_expect_led_written((i), (v))

/* 键盘物理位置（matrix row/col，来自 keyboard.json） */
#define POS_ESC   0, 0
#define POS_F1    0, 1
#define POS_F2    0, 2
#define POS_F3    0, 3
#define POS_F4    0, 4
#define POS_F5    0, 5
#define POS_F6    0, 6
#define POS_F7    0, 7
#define POS_F8    0, 8
#define POS_F9    0, 9
#define POS_F10   0, 10
#define POS_F11   0, 11
#define POS_F12   0, 12
#define POS_PRTSC 2, 14
#define POS_INS   0, 15
#define POS_DEL   0, 14
#define POS_GRV   1, 0
#define POS_1     1, 1
#define POS_2     1, 2
#define POS_3     1, 3
#define POS_4     1, 4
#define POS_5     1, 5
#define POS_6     1, 6
#define POS_7     1, 7
#define POS_8     1, 8
#define POS_9     1, 9
#define POS_0     1, 10
#define POS_MINS  1, 11
#define POS_EQL   1, 12
#define POS_BSPC  1, 13
#define POS_PGUP  1, 16
#define POS_TAB   2, 0
#define POS_Q     2, 1
#define POS_W     2, 2
#define POS_E     2, 3
#define POS_R     2, 4
#define POS_T     2, 5
#define POS_Y     2, 6
#define POS_U     2, 7
#define POS_I     2, 8
#define POS_O     2, 9
#define POS_P     2, 10
#define POS_LBRC  2, 11
#define POS_RBRC  2, 12
#define POS_BSLS  2, 13
#define POS_PGDN  2, 16
#define POS_CAPS  3, 0
#define POS_A     3, 1
#define POS_S     3, 2
#define POS_D     3, 3
#define POS_F     3, 4
#define POS_G     3, 5
#define POS_H     3, 6
#define POS_J     3, 7
#define POS_K     3, 8
#define POS_L     3, 9
#define POS_SCLN  3, 10
#define POS_QUOT  3, 11
#define POS_ENT   3, 13
#define POS_HOME  1, 15
#define POS_END   2, 15
#define POS_LSFT  4, 0
#define POS_Z     4, 2
#define POS_X     4, 3
#define POS_C     4, 4
#define POS_V     4, 5
#define POS_B     4, 6
#define POS_N     4, 7
#define POS_M     4, 8
#define POS_COMM  4, 9
#define POS_DOT   4, 10
#define POS_SLSH  4, 11
#define POS_RSFT  4, 13
#define POS_UP    4, 14
#define POS_LCTL  5, 0
#define POS_LGUI_MAC 5, 2
#define POS_LALT_MAC 5, 1
#define POS_SPC   5, 6
#define POS_RALT  5, 9 /* 右 Alt 位：Mac=RGUI，Win=RALT */
#define POS_FN    5, 10
#define POS_RCTL  3, 14
#define POS_LEFT  5, 13
#define POS_DOWN  5, 14
#define POS_RGHT  5, 15

/* 层号（README §1.2.1） */
#define L_BASE_MAC 0
#define L_FN_MAC   1
#define L_BASE_WIN 2
#define L_FN_WIN   3
#define L_SIDE     4
#define L_NORMAL   8
#define L_D_OP     9
#define L_C_OP     10
#define L_Y_OP     11
#define L_VISUAL   12
#define L_VLINE    13
#define L_MOUSE    14
#define L_FUNCTION 15

/* 常用动作组合宏：把一串物理键按顺序 tap */
#define TAP(...) h_tap(__VA_ARGS__)
#define PRESS(...) h_press(__VA_ARGS__)
#define RELEASE(...) h_release(__VA_ARGS__)
