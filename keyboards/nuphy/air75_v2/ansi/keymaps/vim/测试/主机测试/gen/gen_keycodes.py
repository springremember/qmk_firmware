#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
从 QMK 的 quantum/keycodes.h 生成主机测试用的键码常量头（纯数值，不依赖 QMK 头文件）。

为什么需要这个脚本：
  主机测试不编译 QMK 核心（QMK 自带 gtest 不可用），但实现代码里大量使用
  KC_*/QK_*/MS_* 这些键码。为保证「测试与实现看到同一套数值」，直接从 QMK
  源码解析 enum 赋值，生成一份 #define 头文件，而不是手抄。

用法：
  python3 gen_keycodes.py <qmk 根目录> <输出头文件>
"""
import os
import re
import sys


def strip_comments(text: str) -> str:
    """去掉 C 注释（块注释与行注释），避免注释里的等号被误解析。"""
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return text


def resolve(expr: str, vals: dict):
    """解析 enum 赋值的右值：十六进制 / 十进制 / 已解析的名字 / 简单括号。"""
    expr = expr.strip()
    if re.fullmatch(r"0[xX][0-9A-Fa-f]+", expr):
        return int(expr, 16)
    if re.fullmatch(r"\d+", expr):
        return int(expr)
    if expr in vals:
        return vals[expr]
    if expr.startswith("(") and expr.endswith(")"):
        inner = expr[1:-1].strip()
        if inner in vals:
            return vals[inner]
        if re.fullmatch(r"0[xX][0-9A-Fa-f]+|\d+", inner):
            return int(inner, 0)
    return None


def main() -> int:
    if len(sys.argv) != 3:
        print("用法: gen_keycodes.py <qmk_root> <out_header>", file=sys.stderr)
        return 2
    qmk_root, out_path = sys.argv[1], sys.argv[2]
    src = os.path.join(qmk_root, "quantum", "keycodes.h")
    if not os.path.isfile(src):
        print("找不到 %s" % src, file=sys.stderr)
        return 2

    text = strip_comments(open(src, encoding="utf-8").read())
    # 只解析「枚举项 = 值」的行；跳过结构体成员与函数参数（它们通常不在 enum 里）
    pat = re.compile(r"^\s*([A-Z][A-Z0-9_]*)\s*=\s*([^,;{}]+?)\s*,", re.M)

    vals = {}
    order = []
    for m in pat.finditer(text):
        name, expr = m.group(1), m.group(2)
        if not re.match(r"^(KC_|QK_|MS_|RGB_|BL_|AU_|MU_|MAGIC_|VLK_)", name):
            continue
        if name in vals:  # 同一个名字只在第一次出现时取，避免重复定义
            continue
        v = resolve(expr, vals)
        if v is None:
            continue
        vals[name] = v
        order.append((name, v))

    # 额外解析 #define 形式的键码（部分别名用宏定义）
    for m in re.finditer(r"^\s*#\s*define\s+((?:KC|QK|MS|RGB|BL|AU|MU|MAGIC|VLK)_[A-Z0-9_]+)\s+([^\n/]+)$", text, re.M):
        name, expr = m.group(1).strip(), m.group(2).strip()
        if name in vals:
            continue
        v = resolve(expr, vals)
        if v is not None:
            vals[name] = v
            order.append((name, v))

    if not order:
        print("解析失败：未取到任何键码", file=sys.stderr)
        return 1

    with open(out_path, "w", encoding="utf-8") as f:
        f.write("/* 自动生成：请勿手改。\n")
        f.write(" * 由 测试/主机测试/gen/gen_keycodes.py 从 QMK quantum/keycodes.h 解析。\n")
        f.write(" * 目的：主机测试与实现共用同一套键码数值。\n")
        f.write(" * 生成数量：%d 条。 */\n" % len(order))
        f.write("#pragma once\n\n")
        f.write("#ifndef QMK_KEYCODES_STUB_H\n#define QMK_KEYCODES_STUB_H\n\n")
        for name, v in order:
            if v <= 0xFFFF:
                f.write("#define %-34s 0x%04X\n" % (name, v))
        f.write("\n#endif /* QMK_KEYCODES_STUB_H */\n")

    print("生成 %s：%d 条键码定义" % (out_path, len(order)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
