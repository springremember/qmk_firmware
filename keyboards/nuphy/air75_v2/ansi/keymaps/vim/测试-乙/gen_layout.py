#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
B 版测试代码 —— 布局生成器
===========================

从键盘的 keyboard.json 读取 LAYOUT_ansi_84 的 84 个键位（label + matrix[row,col]），
生成宿主测试要用的 C 头文件：

  gen/layout_ansi_84.h   LAYOUT_ansi_84(...) 宏（与 QMK 生成规则等价：
                         按 layout 数组顺序取 84 个参数，落到 6×17 矩阵的指定行列，
                         其余格 KC_NO）
  gen/kb_meta.h          矩阵尺寸 / 键数 / 位置表 / 标签表（静态断言与诊断用）

为什么必须生成：宿主测试要直接编译实现里的 keymaps[][][]，
LAYOUT_ansi_84 必须与真机 QMK 的展开完全一致，否则“第几个参数落在哪个矩阵位置”
会错，静态逐格断言就失去意义。

用法：
  python3 gen_layout.py [keyboard.json 路径] [-o 输出目录]

约束：只读 keyboard.json；产物写到测试目录内（持久目录，不使用 /tmp）。
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_JSON = os.path.join(
    HERE, "..", "..", "..", "keyboard.json"
)  # keymaps/vim/测试-乙 → ansi/keyboard.json


def load_layout(path):
    with open(path, "r", encoding="utf-8") as f:
        data = json.load(f)
    layouts = data.get("layouts") or {}
    name = "LAYOUT_ansi_84" if "LAYOUT_ansi_84" in layouts else None
    if name is None:
        if len(layouts) != 1:
            raise SystemExit("无法确定 LAYOUT 名称：%r" % list(layouts.keys()))
        name = next(iter(layouts.keys()))
    layout = layouts[name]["layout"]
    rows = int(data["matrix_size"]["rows"])
    cols = int(data["matrix_size"]["cols"])
    return name, rows, cols, layout


def sanitize(label):
    """把键帽标签转成 C 标识符片段（诊断输出用）。"""
    table = {
        "`": "GRV", "-": "MINS", "=": "EQL", "[": "LBRC", "]": "RBRC",
        "\\": "BSLS", ";": "SCLN", "'": "QUOT", ",": "COMM", ".": "DOT",
        "/": "SLSH", "↑": "UP", "↓": "DOWN", "←": "LEFT", "→": "RGHT",
        " ": "SPACE",
    }
    if label in table:
        return table[label]
    out = []
    for ch in label:
        if ch.isalnum() or ch == "_":
            out.append(ch)
        else:
            out.append("_")
    s = "".join(out)
    return s or "KEY"




# ---------------------------------------------------------------------------
# 原厂 default keymap → C 表（用于“层 0-4 未被改动”静态断言）
# ---------------------------------------------------------------------------
# 名称 → 数值，与 stub/qmk_stub.h 保持一致；只列 default keymap 用到的名字。
KC = {
    # 基础
    "KC_NO": 0x0000, "XXXXXXX": 0x0000, "KC_TRNS": 0x0001, "_______": 0x0001,
    "KC_A": 0x04, "KC_B": 0x05, "KC_C": 0x06, "KC_D": 0x07, "KC_E": 0x08,
    "KC_F": 0x09, "KC_G": 0x0A, "KC_H": 0x0B, "KC_I": 0x0C, "KC_J": 0x0D,
    "KC_K": 0x0E, "KC_L": 0x0F, "KC_M": 0x10, "KC_N": 0x11, "KC_O": 0x12,
    "KC_P": 0x13, "KC_Q": 0x14, "KC_R": 0x15, "KC_S": 0x16, "KC_T": 0x17,
    "KC_U": 0x18, "KC_V": 0x19, "KC_W": 0x1A, "KC_X": 0x1B, "KC_Y": 0x1C,
    "KC_Z": 0x1D,
    "KC_1": 0x1E, "KC_2": 0x1F, "KC_3": 0x20, "KC_4": 0x21, "KC_5": 0x22,
    "KC_6": 0x23, "KC_7": 0x24, "KC_8": 0x25, "KC_9": 0x26, "KC_0": 0x27,
    "KC_ENT": 0x28, "KC_ESC": 0x29, "KC_BSPC": 0x2A, "KC_TAB": 0x2B,
    "KC_SPC": 0x2C, "KC_MINS": 0x2D, "KC_EQL": 0x2E, "KC_LBRC": 0x2F,
    "KC_RBRC": 0x30, "KC_BSLS": 0x31, "KC_SCLN": 0x33, "KC_QUOT": 0x34,
    "KC_GRV": 0x35, "KC_COMM": 0x36, "KC_DOT": 0x37, "KC_SLSH": 0x38,
    "KC_CAPS": 0x39,
    "KC_F1": 0x3A, "KC_F2": 0x3B, "KC_F3": 0x3C, "KC_F4": 0x3D, "KC_F5": 0x3E,
    "KC_F6": 0x3F, "KC_F7": 0x40, "KC_F8": 0x41, "KC_F9": 0x42, "KC_F10": 0x43,
    "KC_F11": 0x44, "KC_F12": 0x45, "KC_PSCR": 0x46, "KC_INS": 0x49,
    "KC_HOME": 0x4A, "KC_PGUP": 0x4B, "KC_DEL": 0x4C, "KC_END": 0x4D,
    "KC_PGDN": 0x4E, "KC_RGHT": 0x4F, "KC_LEFT": 0x50, "KC_DOWN": 0x51,
    "KC_UP": 0x52,
    "KC_MUTE": 0xA8, "KC_VOLU": 0xA9, "KC_VOLD": 0xAA, "KC_MNXT": 0xAB,
    "KC_MPRV": 0xAC, "KC_MPLY": 0xAD, "KC_BRIU": 0xBD, "KC_BRID": 0xBE,
    "KC_LCTL": 0xE0, "KC_LSFT": 0xE1, "KC_LALT": 0xE2, "KC_LGUI": 0xE3,
    "KC_RCTL": 0xE4, "KC_RSFT": 0xE5, "KC_RALT": 0xE6, "KC_RGUI": 0xE7,
    # RGB
    "RGB_TOG": 0x7820, "RGB_MOD": 0x7821, "RGB_RMOD": 0x7822, "RGB_HUI": 0x7823,
    "RGB_HUD": 0x7824, "RGB_SAI": 0x7825, "RGB_SAD": 0x7826, "RGB_VAI": 0x7827,
    "RGB_VAD": 0x7828, "RGB_SPI": 0x7829, "RGB_SPD": 0x782A,
    # NuPhy 自定义（QK_KB_0 起，见 ansi.h）
    "RF_DFU": 0x7E00, "LNK_USB": 0x7E01, "LNK_RF": 0x7E02, "LNK_BLE1": 0x7E03,
    "LNK_BLE2": 0x7E04, "LNK_BLE3": 0x7E05, "MAC_TASK": 0x7E06,
    "MAC_SEARCH": 0x7E07, "MAC_VOICE": 0x7E08, "MAC_CONSOLE": 0x7E09,
    "MAC_PRT": 0x7E0A, "MAC_PRTA": 0x7E0B, "SIDE_VAI": 0x7E0C,
    "SIDE_VAD": 0x7E0D, "SIDE_MOD": 0x7E0E, "SIDE_HUI": 0x7E0F,
    "SIDE_SPI": 0x7E10, "SIDE_SPD": 0x7E11, "DEV_RESET": 0x7E12,
    "SLEEP_MODE": 0x7E13, "BAT_SHOW": 0x7E14, "MAC_DND": 0x7E15,
    "BAT_NUM": 0x7E16, "RGB_TEST": 0x7E17,
}

def tok_value(tok):
    tok = tok.strip()
    if not tok:
        raise ValueError("空 token")
    m = re.fullmatch(r"MO\((\d+)\)", tok)
    if m:
        return 0x5220 | int(m.group(1))
    m = re.fullmatch(r"TO\((\d+)\)", tok)
    if m:
        return 0x5200 | int(m.group(1))
    if tok in KC:
        return KC[tok]
    if tok.startswith("KC_"):
        raise KeyError("未登记的键码名：%s（请在 gen_layout.py 的 KC 表补登）" % tok)
    raise KeyError("未登记的 token：%s" % tok)


def parse_default_keymap(path, n_expected):
    text = open(path, encoding="utf-8").read()
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    layers = {}
    for m in re.finditer(r"\[\s*(\d+)\s*\]\s*=\s*LAYOUT_ansi_84\s*\(", text):
        layer = int(m.group(1))
        i = m.end()
        depth = 1
        body = []
        while i < len(text) and depth:
            ch = text[i]
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    break
            body.append(ch)
            i += 1
        toks = [t.strip() for t in "".join(body).split(",")]
        toks = [t for t in toks if t]
        if len(toks) != n_expected:
            raise SystemExit("keymap.c 层 %d 条目数 %d != %d" % (layer, len(toks), n_expected))
        layers[layer] = [tok_value(t) for t in toks]
    return layers


def emit_default_layers(layout, out_dir, keymap_path):
    n = len(layout)
    layers = parse_default_keymap(keymap_path, n)
    rows = ["/* 自动生成，勿手改：原厂 default keymap 的层 0-4（按 LAYOUT 顺序）*/",
            "#pragma once", "#include <stdint.h>", ""]
    for l in sorted(layers):
        vals = ", ".join("0x%04X" % v for v in layers[l])
        rows.append("static const uint16_t kb_default_layer_%d[%d] = { %s };" % (l, n, vals))
    rows.append("")
    rows.append("#define KB_DEFAULT_LAYER_COUNT %d" % len(layers))
    with open(os.path.join(out_dir, "default_layers.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(rows) + "\n")
    return layers


def emit(layout, rows, cols, name, out_dir):
    os.makedirs(out_dir, exist_ok=True)

    # ---- LAYOUT 宏 ----
    n = len(layout)
    params = ", ".join("k%d" % i for i in range(n))
    macro = ["/* 自动生成，勿手改：LAYOUT_%s 的宿主展开（%d 键，%dx%d 矩阵） */" %
             (name.replace("LAYOUT_", ""), n, rows, cols),
             "#pragma once",
             "",
             "#ifndef LAYOUT_ansi_84",
             "#define LAYOUT_ansi_84(%s) \\" % params,
             "    { \\"]
    for r in range(rows):
        cells = []
        for i, k in enumerate(layout):
            mr, mc = k["matrix"]
            if mr == r:
                cells.append("[%d] = k%d" % (mc, i))
        body = ", ".join(cells) if cells else "0"
        suffix = ", \\" if r != rows - 1 else " \\"
        macro.append("      { %s }%s" % (body, suffix))
    macro.append("    }")
    macro.append("#endif")
    with open(os.path.join(out_dir, "layout_ansi_84.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(macro) + "\n")

    # ---- 元信息 ----
    pos = ", ".join("{ %d, %d }" % (k["matrix"][0], k["matrix"][1]) for k in layout)
    labels = ", ".join('"%s"' % k["label"].replace("\\", "\\\\").replace('"', '\\"') for k in layout)
    meta = [
        "/* 自动生成，勿手改：键盘布局元信息 */",
        "#pragma once",
        "",
        "#define KB_MATRIX_ROWS %d" % rows,
        "#define KB_MATRIX_COLS %d" % cols,
        "#define KB_KEY_COUNT %d" % n,
        "",
        "typedef struct { unsigned char row, col; } kb_pos_t;",
        "",
        "static const kb_pos_t kb_layout_pos[KB_KEY_COUNT] = { %s };" % pos,
        "static const char *const kb_layout_label[KB_KEY_COUNT] = { %s };" % labels,
        "",
        "/* 矩阵位置 -> layout 顺序下标；不存在返回 -1 */",
        "static inline int kb_layout_index(int row, int col) {",
        "    for (int i = 0; i < KB_KEY_COUNT; i++) {",
        "        if (kb_layout_pos[i].row == row && kb_layout_pos[i].col == col) return i;",
        "    }",
        "    return -1;",
        "}",
    ]
    with open(os.path.join(out_dir, "kb_meta.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(meta) + "\n")

    # ---- 原厂 default 层 ----
    km = os.path.normpath(os.path.join(HERE, "..", "..", "default", "keymap.c"))
    if os.path.exists(km):
        emit_default_layers(layout, out_dir, km)
    print("[gen] %s: %d 键 / %dx%d 矩阵 -> %s" % (name, n, rows, cols, out_dir))


def main():
    args = sys.argv[1:]
    out_dir = os.path.join(HERE, "gen")
    path = DEFAULT_JSON
    i = 0
    while i < len(args):
        if args[i] == "-o":
            out_dir = args[i + 1]
            i += 2
        else:
            path = args[i]
            i += 1
    name, rows, cols, layout = load_layout(path)
    emit(layout, rows, cols, name, out_dir)
    return 0


if __name__ == "__main__":
    sys.exit(main())
