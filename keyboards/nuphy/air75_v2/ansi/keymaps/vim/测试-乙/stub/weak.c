/*
 * B 版测试代码 —— 弱钩子兜底
 * =====================================================================
 * 实现（keymap.c / vim_*.c）提供强符号时覆盖这里；缺失时这里被调用，
 * 并把 g_weak_* 标志置位。测试据此区分：
 *   - process_record_user 缺失  → 行为套件全红（不是“恰好都通过”）
 *   - rgb_matrix_indicators_user 缺失 → 灯光套件红
 *   - matrix_scan_user 存在与否 → 只记录（README 要求无周期发键，
 *     真正断言是“连续周期钩子零帧”，见 hk_run_periodic）
 */
#include "host_api.h"

__attribute__((weak)) bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    (void)keycode;
    (void)record;
    g_weak_user_hook_used = true;
    return true; /* 不处理：让 QMK 默认动作继续（等价“功能不存在”） */
}

__attribute__((weak)) void matrix_scan_user(void) { g_weak_scan_hook_used = true; }

__attribute__((weak)) void keyboard_post_init_user(void) { g_weak_init_hook_used = true; }

__attribute__((weak)) layer_state_t layer_state_set_user(layer_state_t state) {
    g_weak_layer_hook_used = true;
    return state;
}

__attribute__((weak)) bool rgb_matrix_indicators_user(void) {
    g_weak_rgb_hook_used = true;
    return true;
}

__attribute__((weak)) void housekeeping_task_user(void) {}
__attribute__((weak)) void suspend_wakeup_init_user(void) {}
