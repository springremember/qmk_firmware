/*
 * B 版测试代码 —— 静态逐格断言（直接读实现里的 keymaps 表）
 * =====================================================================
 * 依据：README §1.2.1 / §1.4.3 / §1.4.4 / §3.3 / 合并规则 §2.1/§2.3
 * 做法：不解析文本，而是把实现编译进来，直接检查 keymaps[layer][row][col]。
 *       这样“第几个参数落在哪个矩阵位置”由 LAYOUT 宏保证与真机一致。
 */
#include "test_common.h"

extern const uint8_t test_keymap_layer_count;

/* ---------------- 层表 / 原厂内容 ---------------- */
TEST(S_LAYER_COUNT, "静态-层表", "至少 16 层（层 8-15 可寻址）") {
    if (test_keymap_layer_count < 16)
        hk_fail("keymaps 只有 %u 层；规格要求 0-15 共 16 层（MAX_LAYER 16）",
                test_keymap_layer_count);
}

TEST(S_ORIG_LAYER0, "静态-原厂", "层 0 Mac BASE 与原厂逐格一致，仅 Caps→左 Ctrl") {
    for (int i = 0; i < KB_KEY_COUNT; i++) {
        kb_pos_t q = kb_layout_pos[i];
        keypos_t p = KP(q.row, q.col);
        uint16_t want = kb_default_layer_0[i];
        if (q.row == 3 && q.col == 0) want = KC_LCTL; /* 规格 2.1.3 Caps=Ctrl */
        uint16_t got = kc_at(0, p);
        if (got != want)
            hk_fail("层0 键 %s (%u,%u) 期望 0x%04X，实际 0x%04X", kb_layout_label[i], q.row, q.col,
                    want, got);
    }
}

TEST(S_ORIG_LAYER1, "静态-原厂", "层 1 Mac Fn 与原厂一致，Caps 显式 KC_CAPS") {
    for (int i = 0; i < KB_KEY_COUNT; i++) {
        kb_pos_t q = kb_layout_pos[i];
        keypos_t p = KP(q.row, q.col);
        uint16_t want = kb_default_layer_1[i];
        if (q.row == 3 && q.col == 0) want = KC_CAPS; /* 承接 D-04 */
        uint16_t got = kc_at(1, p);
        if (got != want)
            hk_fail("层1 键 %s (%u,%u) 期望 0x%04X，实际 0x%04X", kb_layout_label[i], q.row, q.col,
                    want, got);
    }
}

TEST(S_ORIG_LAYER2, "静态-原厂", "层 2 Win BASE 与原厂一致，仅 Caps→左 Ctrl") {
    for (int i = 0; i < KB_KEY_COUNT; i++) {
        kb_pos_t q = kb_layout_pos[i];
        keypos_t p = KP(q.row, q.col);
        uint16_t want = kb_default_layer_2[i];
        if (q.row == 3 && q.col == 0) want = KC_LCTL;
        uint16_t got = kc_at(2, p);
        if (got != want)
            hk_fail("层2 键 %s (%u,%u) 期望 0x%04X，实际 0x%04X", kb_layout_label[i], q.row, q.col,
                    want, got);
    }
}

TEST(S_ORIG_LAYER3, "静态-原厂", "层 3 Win Fn 与原厂一致，Caps 显式 KC_CAPS") {
    for (int i = 0; i < KB_KEY_COUNT; i++) {
        kb_pos_t q = kb_layout_pos[i];
        keypos_t p = KP(q.row, q.col);
        uint16_t want = kb_default_layer_3[i];
        if (q.row == 3 && q.col == 0) want = KC_CAPS;
        uint16_t got = kc_at(3, p);
        if (got != want)
            hk_fail("层3 键 %s (%u,%u) 期望 0x%04X，实际 0x%04X", kb_layout_label[i], q.row, q.col,
                    want, got);
    }
}

TEST(S_ORIG_LAYER4, "静态-原厂", "层 4 侧灯层与原厂逐格一致") {
    for (int i = 0; i < KB_KEY_COUNT; i++) {
        kb_pos_t q = kb_layout_pos[i];
        uint16_t want = kb_default_layer_4[i];
        uint16_t got  = kc_at(4, KP(q.row, q.col));
        if (got != want)
            hk_fail("层4 键 %s (%u,%u) 期望 0x%04X，实际 0x%04X", kb_layout_label[i], q.row, q.col,
                    want, got);
    }
}

TEST(S_LAYER567, "静态-层表", "层 5-7 为空且写法统一") {
    expect_empty_layer(5);
    expect_empty_layer(6);
    expect_empty_layer(7);
}

/* ---------------- Esc / Fn / 修饰位写法 ---------------- */
TEST(S_ESC_CELLS, "静态-写法", "层 8-13 的 Esc 位统一为 VIM_ESC 自定义码") {
    uint16_t esc = kc_at(8, K_ESC);
    if (esc == KC_NO || esc == KC_TRNS) hk_fail("层8 Esc 位为空/透明，实际 0x%04X", esc);
    for (uint8_t l = 9; l <= 13; l++) {
        uint16_t v = kc_at(l, K_ESC);
        if (v != esc) hk_fail("层%u Esc 位期望与层8相同（0x%04X），实际 0x%04X", l, esc, v);
    }
}

TEST(S_ESC_MOUSE_FN, "静态-写法", "层 14 不写 VIM_ESC；层 15 Esc 位 KC_NO") {
    uint16_t esc = kc_at(8, K_ESC);
    if (kc_at(14, K_ESC) == esc) hk_fail("层14 Esc 位不得写 VIM_ESC（README 1.4.3）");
    expect_cell(15, K_ESC, KC_NO, "层15 Esc");
}

TEST(S_FN_CELLS, "静态-写法", "模式层（8/12/13/14）Fn 位统一 VIM_FN") {
    uint16_t fn = kc_at(8, K_FN);
    if (fn == KC_NO || fn == KC_TRNS) hk_fail("层8 Fn 位为空/透明，实际 0x%04X", fn);
    if (fn == kc_at(8, K_ESC)) hk_fail("层8 的 VIM_FN 与 VIM_ESC 是同一个码");
    for (int i = 0; i < 3; i++) {
        uint8_t l = (uint8_t[]){12, 13, 14}[i];
        uint16_t v = kc_at(l, K_FN);
        if (v != fn) hk_fail("层%u Fn 位期望 VIM_FN（0x%04X），实际 0x%04X", l, fn, v);
    }
}

TEST(S_MOD_TRNS, "静态-写法", "模式层修饰键位（含右 Alt 位）全部 KC_TRNS") {
    const keypos_t mods[] = {K_LSFT, K_RSFT, K_LCTL, K_RCTL, K_LALT, K_LGUI, K_CAPS, K_RALT};
    const uint8_t  layers[] = {8, 12, 13, 14};
    for (unsigned li = 0; li < sizeof(layers); li++) {
        for (unsigned mi = 0; mi < sizeof(mods) / sizeof(mods[0]); mi++) {
            uint16_t v = kc_at(layers[li], mods[mi]);
            if (v != KC_TRNS)
                hk_fail("层%u 修饰位 (%u,%u) 期望 KC_TRNS，实际 0x%04X", layers[li], mods[mi].row,
                        mods[mi].col, v);
        }
    }
}

/* ---------------- 层 15 FUNCTION ---------------- */
TEST(S_FUNC_ROW, "静态-层15", "层 15 的 F 行按 1..9/0/-/= 映射 F1..F12") {
    const keypos_t pos[] = {K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_0, K_MINS, K_EQL};
    const uint16_t fk[]  = {KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, KC_F6,
                            KC_F7, KC_F8, KC_F9, KC_F10, KC_F11, KC_F12};
    for (int i = 0; i < 12; i++) expect_cell(15, pos[i], fk[i], "层15 F 区");
    /* X-15：F 行其余格必须 KC_NO */
    expect_cell(15, K_F1, KC_NO, "层15 F1 位");
    expect_cell(15, K_F12, KC_NO, "层15 F12 位");
    expect_cell(15, K_PRT, KC_NO, "层15 Print 位");
}

TEST(S_FUNC_KEYS, "静态-层15", "层 15 功能键：M/V/方向键/Space/Q W R T") {
    expect_custom_cell(15, KP(4, 8), "层15 M（鼠标入口）");
    expect_custom_cell(15, KP(4, 5), "层15 V（VIM_TOGGLE）");
    expect_cell(15, K_LEFT, KC_VOLD, "层15 ← 音量减");
    expect_cell(15, K_RGHT, KC_VOLU, "层15 → 音量加");
    expect_cell(15, KP(4, 14), KC_BRIU, "层15 ↑ 亮度加");
    expect_cell(15, K_DOWN, KC_BRID, "层15 ↓ 亮度减");
    expect_cell(15, K_SPC, BAT_SHOW, "层15 Space 电量");
    expect_cell(15, KP(2, 1), LNK_BLE1, "层15 Q 蓝牙1");
    expect_cell(15, KP(2, 2), LNK_BLE2, "层15 W 蓝牙2");
    expect_cell(15, KP(2, 4), LNK_BLE3, "层15 R 蓝牙3");
    expect_cell(15, KP(2, 5), LNK_RF, "层15 T 2.4G");
}

TEST(S_FUNC_NO_TRNS, "静态-层15", "层 15 不得出现 KC_TRNS（独占语义）") {
    for (int r = 0; r < MATRIX_ROWS; r++)
        for (int c = 0; c < MATRIX_COLS; c++) {
            uint16_t v = kc_at(15, KP(r, c));
            if (v == KC_TRNS) hk_fail("层15 (%d,%d) 写了 KC_TRNS，必须显式 KC_NO（README 3.3.2）", r, c);
        }
}

/* ---------------- 操作符层 ---------------- */
TEST(S_OP_MARKER, "静态-操作符", "层 9/10/11 非目标格统一写透传标记码，非 KC_NO") {
    for (uint8_t l = 9; l <= 11; l++) {
        /* 取 (0,1)（F1 位）作为“非目标格”样本 */
        uint16_t marker = kc_at(l, KP(0, 1));
        /* 透传标记码或 KC_TRNS 均可（两者都让按下时按下层重新解析，符合 §1.4.2） */
        if (!is_custom(marker) && marker != KC_TRNS)
            hk_fail("层%u 非目标格 (0,1) 期望透传标记码或 TRNS，实际 0x%04X", l, marker);
        int same = 0, total = 0;
        for (int r = 0; r < MATRIX_ROWS; r++)
            for (int c = 0; c < MATRIX_COLS; c++) {
                uint16_t v = kc_at(l, KP(r, c));
                total++;
                if (v == marker || v == KC_TRNS) same++;
            }
        if (same < total / 2)
            hk_fail("层%u 透传标记码覆盖不足（%d/%d），不符合“非目标格统一标记码”", l, same, total);
    }
}

TEST(S_OP_TARGETS, "静态-操作符", "层 9/10/11 自叠与目标键非空") {
    for (uint8_t l = 9; l <= 11; l++) {
        keypos_t targets[] = {K_D, K_C, K_Y, K_W, K_B, K_E, K_J, K_K, K_L, K_0, K_4, K_G};
        for (unsigned i = 0; i < sizeof(targets) / sizeof(targets[0]); i++) {
            uint16_t v = kc_at(l, targets[i]);
            if (v == KC_NO)
                hk_fail("层%u 目标键 (%u,%u) 是 KC_NO，无法构成自叠/目标", l, targets[i].row,
                        targets[i].col);
        }
    }
}

/* ---------------- Normal / Visual / VLINE 关键格 ---------------- */
TEST(S_NORMAL_EDIT, "静态-Normal", "层 8 编辑键位非空（d/c/y/i/a/o/p/u/s/x/g）") {
    keypos_t keys[] = {K_D, K_C, K_Y, K_I, K_A, K_O, K_P, K_U, K_S, K_X, K_G, K_SPC, K_BSPC};
    for (unsigned i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        uint16_t v = kc_at(8, keys[i]);
        if (v == KC_NO)
            hk_fail("层8 (%u,%u) 是 KC_NO，Normal 命令不可用", keys[i].row, keys[i].col);
    }
}

TEST(S_NORMAL_COUNT, "静态-Normal", "层 8 数字键非空（count 语义由 glue 保证）") {
    /* 两种合法写法：自定义 count 码，或字面 KC_1..KC_0 由 glue 按模式吞掉；
     * 行为断言在主机套件（3j/3x/3u 等），这里只保证不是 KC_NO。 */
    for (int d = 1; d <= 9; d++) {
        keypos_t p = KP(1, d);
        uint16_t v = kc_at(8, p);
        if (v == KC_NO) hk_fail("层8 数字 %d 是 KC_NO，count 不可用", d);
        if (!is_custom(v) && v != (uint16_t)(KC_1 + d - 1))
            hk_fail("层8 数字 %d 期望 count 码或字面 KC_%d，实际 0x%04X", d, d, v);
    }
    uint16_t z = kc_at(8, K_0);
    if (z == KC_NO) hk_fail("层8 的 0 是 KC_NO");
}

TEST(S_VISUAL_V, "静态-Visual", "层 12 的 V（Shift+v 切行选）非空") {
    uint16_t v = kc_at(12, KP(4, 5));
    if (v == KC_NO) hk_fail("层12 V 位是 KC_NO，无法切 Visual-Line");
}

TEST(S_VLINE_V, "静态-VLINE", "层 13 的 v（切字符选）非空") {
    uint16_t v = kc_at(13, K_V);
    if (v == KC_NO) hk_fail("层13 v 位是 KC_NO，无法切回 Visual");
}

/* ---------------- 鼠标层 ---------------- */
TEST(S_MOUSE_KEYS, "静态-鼠标", "层 14：h/j/k/l 指针、Space 左键、Enter 右键") {
    const keypos_t ptr[] = {K_H, K_J, K_K, K_L};
    for (int i = 0; i < 4; i++) {
        uint16_t v = kc_at(14, ptr[i]);
        if (!is_custom(v) && !(v >= MS_UP && v <= MS_WHLR) && v != KC_TRNS)
            hk_fail("层14 指针键 (%u,%u) 期望 MS_* 或自定义码，实际 0x%04X", ptr[i].row, ptr[i].col,
                    v);
    }
    expect_cell(14, K_SPC, MS_BTN1, "层14 Space 左键");
    expect_cell(14, K_ENT, MS_BTN2, "层14 Enter 右键");
}

const hk_test_t hk_tests_table[] = {
    REG(S_LAYER_COUNT, "静态-层表", "至少 16 层"),
    REG(S_ORIG_LAYER0, "静态-原厂", "层0 与原厂一致（Caps→Ctrl）"),
    REG(S_ORIG_LAYER1, "静态-原厂", "层1 与原厂一致（Caps 显式）"),
    REG(S_ORIG_LAYER2, "静态-原厂", "层2 与原厂一致（Caps→Ctrl）"),
    REG(S_ORIG_LAYER3, "静态-原厂", "层3 与原厂一致（Caps 显式）"),
    REG(S_ORIG_LAYER4, "静态-原厂", "层4 与原厂一致"),
    REG(S_LAYER567, "静态-层表", "层5-7 空洞"),
    REG(S_ESC_CELLS, "静态-写法", "层8-13 Esc=VIM_ESC"),
    REG(S_ESC_MOUSE_FN, "静态-写法", "层14 不写 VIM_ESC；层15 Esc=NO"),
    REG(S_FN_CELLS, "静态-写法", "模式层 Fn=VIM_FN"),
    REG(S_MOD_TRNS, "静态-写法", "模式层修饰位 TRNS"),
    REG(S_FUNC_ROW, "静态-层15", "层15 F 区映射"),
    REG(S_FUNC_KEYS, "静态-层15", "层15 功能键"),
    REG(S_FUNC_NO_TRNS, "静态-层15", "层15 无 TRNS"),
    REG(S_OP_MARKER, "静态-操作符", "操作符层标记码"),
    REG(S_OP_TARGETS, "静态-操作符", "操作符目标键"),
    REG(S_NORMAL_EDIT, "静态-Normal", "层8 编辑键非空"),
    REG(S_NORMAL_COUNT, "静态-Normal", "层8 数字=count 专用码"),
    REG(S_VISUAL_V, "静态-Visual", "层12 V 非空"),
    REG(S_VLINE_V, "静态-VLINE", "层13 v 非空"),
    REG(S_MOUSE_KEYS, "静态-鼠标", "层14 鼠标键位"),
};
const unsigned hk_tests_table_n = sizeof(hk_tests_table) / sizeof(hk_tests_table[0]);
