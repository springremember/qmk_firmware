/* 自动生成，勿手改：键盘布局元信息 */
#pragma once

#define KB_MATRIX_ROWS 6
#define KB_MATRIX_COLS 17
#define KB_KEY_COUNT 84

typedef struct { unsigned char row, col; } kb_pos_t;

static const kb_pos_t kb_layout_pos[KB_KEY_COUNT] = { { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 }, { 0, 5 }, { 0, 6 }, { 0, 7 }, { 0, 8 }, { 0, 9 }, { 0, 10 }, { 0, 11 }, { 0, 12 }, { 2, 14 }, { 0, 15 }, { 0, 14 }, { 1, 0 }, { 1, 1 }, { 1, 2 }, { 1, 3 }, { 1, 4 }, { 1, 5 }, { 1, 6 }, { 1, 7 }, { 1, 8 }, { 1, 9 }, { 1, 10 }, { 1, 11 }, { 1, 12 }, { 1, 13 }, { 1, 16 }, { 2, 0 }, { 2, 1 }, { 2, 2 }, { 2, 3 }, { 2, 4 }, { 2, 5 }, { 2, 6 }, { 2, 7 }, { 2, 8 }, { 2, 9 }, { 2, 10 }, { 2, 11 }, { 2, 12 }, { 2, 13 }, { 2, 16 }, { 3, 0 }, { 3, 1 }, { 3, 2 }, { 3, 3 }, { 3, 4 }, { 3, 5 }, { 3, 6 }, { 3, 7 }, { 3, 8 }, { 3, 9 }, { 3, 10 }, { 3, 11 }, { 3, 13 }, { 1, 15 }, { 4, 0 }, { 4, 2 }, { 4, 3 }, { 4, 4 }, { 4, 5 }, { 4, 6 }, { 4, 7 }, { 4, 8 }, { 4, 9 }, { 4, 10 }, { 4, 11 }, { 4, 13 }, { 4, 14 }, { 2, 15 }, { 5, 0 }, { 5, 1 }, { 5, 2 }, { 5, 6 }, { 5, 9 }, { 5, 10 }, { 3, 14 }, { 5, 13 }, { 5, 14 }, { 5, 15 } };
static const char *const kb_layout_label[KB_KEY_COUNT] = { "Esc", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "Print", "Ins", "Del", "~`", "!1", "@2", "#3", "$4", "%5", "^6", "&7", "*8", "(9", ")0", "_-", "+=", "Backsp", "PageUp", "Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "{[", "}]", "|\\", "PageDn", "Caps", "A", "S", "D", "F", "G", "H", "J", "K", "L", ":", "\"", "Enter", "Home", "Shift", "Z", "X", "C", "V", "B", "N", "M", "<,", ">.", "?/", "Shift", "↑", "End", "Ctrl", "Opt", "Cmd", "Space", "Cmd", "Fn", "Ctrl", "←", "↓", "→" };

/* 矩阵位置 -> layout 顺序下标；不存在返回 -1 */
static inline int kb_layout_index(int row, int col) {
    for (int i = 0; i < KB_KEY_COUNT; i++) {
        if (kb_layout_pos[i].row == row && kb_layout_pos[i].col == col) return i;
    }
    return -1;
}
