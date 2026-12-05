#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
从 keyboard.json 生成主机测试用的 LAYOUT_ansi_84 宏（与 QMK 构建期生成的宏等价）。

QMK 在构建时会按 keyboard.json 的 layouts 数组生成 LAYOUT_<name> 宏；主机测试
不跑 QMK 构建，所以这里离线生成一份：参数顺序 = layouts 数组顺序（keymap 的书写
顺序），每个参数落到它自己的矩阵位置 (row, col)。

用法：
  python3 gen_layout.py <keyboard.json> <输出头文件>
"""
import json
import sys


def main() -> int:
    if len(sys.argv) != 3:
        print("用法: gen_layout.py <keyboard.json> <out_header>", file=sys.stderr)
        return 2
    src, dst = sys.argv[1], sys.argv[2]
    data = json.load(open(src, encoding="utf-8"))
    mat = data.get("matrix_size", {})
    rows, cols = int(mat["rows"]), int(mat["cols"])
    layouts = data["layouts"]
    if len(layouts) != 1:
        print("警告：layouts 不止一个，取第一个", file=sys.stderr)
    name, lay = next(iter(layouts.items()))
    entries = lay["layout"]
    n = len(entries)
    if n != 84:
        print("错误：LAYOUT 条目数 %d != 84" % n, file=sys.stderr)
        return 1

    # 参数名与位置
    used = set()
    cell = {}  # (r,c) -> 参数名
    params = []
    for i, e in enumerate(entries):
        r, c = e["matrix"]
        if not (0 <= r < rows and 0 <= c < cols):
            print("错误：第 %d 项矩阵位置越界 (%d,%d)" % (i, r, c), file=sys.stderr)
            return 1
        if (r, c) in used:
            print("错误：矩阵位置重复 (%d,%d)" % (r, c), file=sys.stderr)
            return 1
        used.add((r, c))
        p = "k%02d" % i
        params.append(p)
        cell[(r, c)] = p

    lines = []
    lines.append("/* 自动生成：请勿手改。由 测试/主机测试/gen/gen_layout.py 从 keyboard.json 生成。 */")
    lines.append("#pragma once")
    lines.append("")
    lines.append("#ifndef QMK_LAYOUT_STUB_H")
    lines.append("#define QMK_LAYOUT_STUB_H")
    lines.append("")
    lines.append("#define %s( \\" % name)
    # 参数每行 12 个，按键盘行分组便于阅读
    per_line = 12
    for i in range(0, n, per_line):
        chunk = params[i:i + per_line]
        suffix = ", \\" if i + per_line < n else ") { \\"
        lines.append("    " + ", ".join(chunk) + suffix)
    # 矩阵体：每行一个初始化器；除最后一行外都以「, \」续行
    row_lines = []
    for r in range(rows):
        row_cells = [cell.get((r, c), "KC_NO") for c in range(cols)]
        row = "    { " + ", ".join(row_cells) + " }"
        row_lines.append(row + (", \\" if r < rows - 1 else " }"))
    lines.extend(row_lines)
    lines.append("")
    lines.append("")
    lines.append("#endif /* QMK_LAYOUT_STUB_H */")
    lines.append("")
    open(dst, "w", encoding="utf-8").write("\n".join(lines))
    print("生成 %s：%s，%d 参数，%d×%d 矩阵" % (dst, name, n, rows, cols))
    return 0


if __name__ == "__main__":
    sys.exit(main())
