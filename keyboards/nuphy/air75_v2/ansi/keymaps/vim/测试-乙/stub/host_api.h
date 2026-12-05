/*
 * B 版测试代码 —— 宿主夹具 API（帧模型 / 输入注入 / 断言 / 用例注册）
 * =====================================================================
 * 分层：
 *   qmk_stub.c   QMK 语义替身（层、修饰、报告、鼠标、RGB、时钟）
 *   host.c       帧日志、输入注入（矩阵 → 层解析 → 钩子 → 默认动作）、断言
 *   tests/xxx.c  用例（只调用本文件的 API 与 gen/keys.h 的键位常量）
 *
 * 帧（frame）= 一次发往宿主的 HID 报告；断言同时看键码、修饰、帧数。
 * 动作（action）= 一次完整按键（按下帧 + 抬起帧）；预算/键数断言用动作数。
 */
#pragma once

#include "qmk_stub.h"
#include <stdarg.h>
#include <stdio.h>

/* ------------------------------------------------------------------ */
/* 帧日志                                                              */
/* ------------------------------------------------------------------ */
typedef enum {
    HF_KBD = 0,   /* 键盘报告（6KRO，变化才发） */
    HF_MOUSE = 1, /* 鼠标报告（不去重） */
    HF_CONSUMER = 2,
    HF_SYSTEM = 3,
} hf_kind_t;

typedef struct {
    hf_kind_t kind;
    uint8_t   mods;
    uint8_t   nkeys;
    uint16_t  keys[6];
    uint8_t   buttons;
    int8_t    x, y, v, h;
    uint16_t  usage;
} hf_frame_t;

#define HF_MAX_FRAMES 8192
extern hf_frame_t hf_frames[HF_MAX_FRAMES];
extern unsigned   hf_frame_count;

/* 由 qmk_stub.c 在“真正发给宿主”时调用 */
void hf_note_keyboard(uint8_t mods, const uint8_t *keys, uint8_t nkeys);
void hf_note_mouse(uint8_t buttons, int8_t x, int8_t y, int8_t v, int8_t h);
void hf_note_consumer(uint16_t usage);
void hf_note_system(uint16_t usage);

/* ------------------------------------------------------------------ */
/* 夹具生命周期                                                        */
/* ------------------------------------------------------------------ */
/* 完整复位：时钟=0、层=默认层、修饰/报告/帧/灯光/矩阵全部清零 */
void hk_reset(void);
/* 设为 Mac 档（default_layer=0）或 Win 档（default_layer=2） */
void hk_set_slot(int win);
/* 直接设置默认层（层号），用于 Mac/Win 两档切换 */
void hk_set_default_layer(uint8_t layer);
uint8_t hk_default_layer(void);

/* 虚拟时钟 */
void     hk_advance(uint32_t ms);
uint32_t hk_now(void);

/* ------------------------------------------------------------------ */
/* 输入注入                                                            */
/* ------------------------------------------------------------------ */
/* 按物理位置按下/抬起（走完整路径：层解析 → process_record_kb → 默认动作） */
void hk_press(keypos_t p);
void hk_release(keypos_t p);
void hk_tap(keypos_t p);
/* 按下并保持 ms 毫秒后抬起（Esc 时长判定用） */
void hk_tap_dur(keypos_t p, uint32_t ms);

/* 只改“去抖前 raw matrix”，不产生按键事件：用于同 scan 用例 */
void hk_raw_set(keypos_t p, bool down);
bool hk_raw_get(keypos_t p);
/* 模拟“夹具没有矩阵几何”：关闭后 raw 读全 0，实现必须退回影子语义 */
void hk_raw_disable(bool disable);

/* 连续跑 n 次周期钩子（matrix_scan_user / housekeeping_task_user），
 * 返回期间新增帧数（零周期钩子断言用） */
unsigned hk_run_periodic(unsigned n);

/* 调用一次原厂渲染钩子（rgb_matrix_indicators_kb） */
void hk_render(void);

/* 读取矩阵位置对应的键码（静态检查/诊断用） */
uint16_t hk_keycode_at(uint8_t layer, keypos_t p);

/* ------------------------------------------------------------------ */
/* 观测                                                                */
/* ------------------------------------------------------------------ */
unsigned hf_count(void);
const hf_frame_t *hf_at(unsigned i);

/* 帧 → 动作（键 press→release 配对）；返回动作数 */
unsigned hk_action_count(void);
/* 取第 i 个动作：kc 与按下时的修饰；越界返回 false */
bool hk_action_at(unsigned i, uint16_t *kc, uint8_t *mods);

/* 当前键盘报告（未发也算） */
uint8_t  hk_kbd_mods(void);
uint8_t  hk_kbd_nkeys(void);
uint16_t hk_kbd_key(uint8_t idx);

/* 层状态 */
layer_state_t hk_layer_state(void);
layer_state_t hk_default_state(void);
int           hk_highest_layer(void);

/* 修饰影子观测（真机为 get_mods + 弱修饰） */
uint8_t hk_mods(void);

/* 灯光 */
typedef struct {
    uint8_t r, g, b;
    bool    written; /* 本次 reset 后是否被写过 */
} hk_led_t;
hk_led_t hk_led(int index);
/* 用户渲染写过的 LED 索引位图（85 位，分两个 64 位字） */
bool hk_led_user_written(int index);
unsigned hk_led_user_write_count(void);
/* 原厂 kb 钩子是否因 user 返回 false 而短路（承接 D-18） */
bool hk_rgb_user_returned_false(void);
/* 用户钩子最后一次返回值 */
bool hk_rgb_user_return(void);

/* 鼠标当前状态 */
uint8_t hk_mouse_buttons(void);
int8_t  hk_mouse_x(void);
int8_t  hk_mouse_y(void);

/* 键码是否到达原厂自定义码处理器（QK_KB_0..23 放行断言，D-11） */
unsigned hk_custom_code_hits(void);
uint16_t hk_last_custom_code(void);

/* 实现的钩子是否存在 */
bool hk_impl_has_process_hook(void);
bool hk_impl_has_periodic_hook(void);

/* ------------------------------------------------------------------ */
/* 断言（记录失败；同一用例内可多次失败，全部输出）                     */
/* ------------------------------------------------------------------ */
extern bool hk_table_mode; /* 静态表模式：不调用实现的 post_init/渲染钩子 */
extern const char *hk_case_id;   /* 当前用例编号（runner 设置） */
extern int         hk_case_fail; /* 当前用例失败数 */

void hk_fail(const char *fmt, ...);
void hk_info(const char *fmt, ...);

/* 期望动作序列完全一致（含修饰）。expected 语法见 host.c 头注释：
 *   逗号分隔；每个动作 "KEY" 或 "MOD+MOD+KEY"；别名见 host.c。
 *   expected 为 "" 表示零动作。 */
void hk_expect_actions(const char *expected);
/* 期望宿主零帧（不产生任何报告，含空报告） */
void hk_expect_zero_frames(void);
/* 期望原始帧数 */
void hk_expect_frame_count(unsigned n);
/* 期望动作数（键码预算断言） */
void hk_expect_action_count(unsigned n);
/* 期望层状态（精确位图；mode 层互斥） */
void hk_expect_layer_mask(layer_state_t mask);
void hk_expect_layer(uint8_t layer);
/* 期望默认层 */
void hk_expect_default_layer(uint8_t layer);
/* 期望当前按住键集合（键盘报告） */
void hk_expect_held(const char *expected_keys);
/* 期望最后一个动作（常用于“命令以 Ctrl+X 结尾”等宽松判据） */
void hk_expect_last_action(const char *expected);
/* 期望第 i 个动作（i 从 0 起），不检查总数 */
void hk_expect_action_at(unsigned i, const char *expected);
/* 期望某动作的修饰（i 从 0 起） */
void hk_expect_action_mods(unsigned i, uint8_t mods);
/* 期望 LED 颜色（±tol） */
void hk_expect_led(int index, uint8_t r, uint8_t g, uint8_t b);
void hk_expect_led_written(int index, bool written);
/* 期望 LED 颜色类别：r/g/b/o/y/p/m/c（兼容固定/跟随亮度两种策略） */
void hk_expect_led_class(int index, char cls);
/* 期望用户渲染只写这些 LED（逗号分隔索引；""=没写） */
void hk_expect_user_leds(const char *expected);
/* 期望鼠标按键位（HF_MOUSE 最新帧） */
void hk_expect_mouse_buttons(uint8_t buttons);
void hk_expect_mouse_move(int8_t dx_sign, int8_t dy_sign); /* 0=不检查, ±1=方向 */
void hk_expect_mouse_wheel(int8_t sign);
/* 期望“没有任何键盘帧”（只允许鼠标/消费） */
void hk_expect_no_keyboard_frames(void);
/* 期望消费键帧 usage 序列 */
void hk_expect_consumer(const char *expected_usages);

/* ------------------------------------------------------------------ */
/* 用例注册与运行                                                      */
/* ------------------------------------------------------------------ */
typedef void (*hk_test_fn)(void);
typedef struct {
    const char *id;
    const char *group;
    const char *name;
    hk_test_fn  fn;
} hk_test_t;

/* 各测试文件只写函数；runner 里按分组登记 */
extern const hk_test_t hk_test_table[];
extern const unsigned  hk_test_total;
extern unsigned        hk_test_pass;
extern unsigned        hk_test_fail;

int hk_run_all(const char *filter);

/* 登记用例表（main 调用） */
void hk_add_tests(const hk_test_t *t, unsigned n);

/* 用例内部常用：设置 Mac/Win 档 + 复位 */
void hk_begin(int win);
/* 内部：qmk_stub.c 提供 */
void hk_stub_reset(void);
void hk_inject(keypos_t p, bool pressed);
void hk_default_action(uint16_t kc, bool pressed);

/* 用例结束（runner 调用，返回失败数） */
int hk_end(void);
