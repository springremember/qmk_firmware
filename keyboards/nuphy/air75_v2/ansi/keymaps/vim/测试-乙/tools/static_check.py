#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
B 版测试代码 —— 静态检查（不编译，直接读源码/配置）
=====================================================
检查项来自 README §1.2.3 / §1.4.4 / §2.1.3 / §3.4 / §5.5 / §5.7 / §5.8 与承接报告：
  * 构建配置：VIA / 32 位层状态 / DKL=8 / MAX_LAYER=16 / 层号宏
  * 层表结构：keymap.c 有 16 个 LAYOUT_ansi_84 层，索引为 {0-4, 8-15}
  * 负向约束：禁 STRICT_LAYER_RELEASE / process_record_nocache / malloc / /tmp
  * 预算常量：250（动作上限）/ 64（录制容量）/ 100（选区跨度）
  * 原厂未改动：13 个驱动/配置/keymap 文件的 SHA-256 前 16 位与承接报告一致
  * 文档：承接报告存在且首部标注 README commit + 行数
每一项输出 [PASS]/[FAIL] 行；有 FAIL 时退出码 1。

用法：
  python3 tools/static_check.py --keymap-dir <keymaps/vim> --keyboard-dir <ansi>
"""
import argparse
import hashlib
import os
import re
import sys

# 承接报告 附录 D.1 的源码快照哈希（SHA-256 前 16 位）
EXPECTED_HASH = {
    "ansi.c": "e1572d9c91e03941",
    "ansi.h": "48cd4cf4ce3ae1ce",
    "config.h": "5749525a8aa92527",
    "keyboard.json": "770b92baebe19678",
    "rules.mk": "dae7ebb2e58f9c17",
    "side.c": "da5865215e1e4656",
    "side_driver.c": "d2596be1c37f3cd9",
    "side_table.h": "370f3a0aae3b5ddb",
    "sleep.c": "33e399b96963af7c",
    "rf.c": "070d90774568d65c",
    "rf_driver.c": "93d01eb465cd0bf3",
    "rf_driver.h": "1f56576f5fcf9839",
    "keymaps/default/keymap.c": "72b71b737af43829",
    "keymaps/via/keymap.c": "e0eb517184aea045",
}

RESULTS = []


def check(cid, name, cond, detail=""):
    RESULTS.append((cid, bool(cond), name, detail))
    print("[%s] %s %s%s" % ("PASS" if cond else "FAIL", cid, name, ("：" + detail) if detail and not cond else ""))


def read(path):
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            return f.read()
    except OSError:
        return ""


def find_sources(root):
    out = []
    for dirpath, _dirnames, filenames in os.walk(root):
        if os.path.basename(dirpath) in ("测试", "测试-乙", "测试-甲", "out", "gen"):
            continue
        for fn in filenames:
            if fn.endswith((".c", ".h", ".mk")) or fn == "rules.mk":
                out.append(os.path.join(dirpath, fn))
    return out


def parse_defines(text):
    d = {}
    for m in re.finditer(r"^\s*#\s*define\s+([A-Za-z_]\w*)\s+(0x[0-9A-Fa-f]+|\d+)\b", text, re.M):
        d[m.group(1)] = int(m.group(2), 0)
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--keymap-dir", required=True)
    ap.add_argument("--keyboard-dir", required=True)
    ap.add_argument("--repo-root", default=None)
    args = ap.parse_args()

    km = os.path.abspath(args.keymap_dir)
    kb = os.path.abspath(args.keyboard_dir)
    km_c = os.path.join(km, "keymap.c")
    cfg = os.path.join(km, "config.h")
    rules = os.path.join(km, "rules.mk")
    src_text = ""
    for p in find_sources(km):
        src_text += "\n" + read(p)
    cfg_text = read(cfg)
    rules_text = read(rules)
    keymap_text = read(km_c)
    configs = cfg_text + "\n" + rules_text

    # ---------------- 构建配置 ----------------
    check("S-CFG-01", "rules.mk 打开 VIA_ENABLE=yes",
          re.search(r"^\s*VIA_ENABLE\s*=\s*yes\b", rules_text, re.M) is not None,
          "未找到 VIA_ENABLE = yes")
    check("S-CFG-02", "启用 32 位层状态（LAYER_STATE_32BIT）",
          re.search(r"LAYER_STATE_32BIT", configs) is not None,
          "config.h/rules.mk 均未声明 LAYER_STATE_32BIT")
    dkl = re.search(r"DYNAMIC_KEYMAP_LAYER_COUNT\s*[= ]\s*(\d+)", configs)
    dkl_v = int(dkl.group(1)) if dkl else -1
    check("S-CFG-03", "DYNAMIC_KEYMAP_LAYER_COUNT = 8（VIA 只管 0-7）", dkl_v == 8,
          "实际 %d" % dkl_v)
    ml = re.search(r"MAX_LAYER\s*[= ]\s*(\d+)", configs)
    ml_v = int(ml.group(1)) if ml else -1
    check("S-CFG-04", "MAX_LAYER = 16（层 8-15 可寻址）", ml_v == 16, "实际 %d" % ml_v)

    defines = parse_defines(cfg_text)
    layer_defs = {k: v for k, v in defines.items() if "LAYER" in k and "COUNT" not in k}
    vals = list(layer_defs.values())
    need = {0, 1, 2, 3, 4, 8, 9, 10, 11, 12, 13, 14, 15}
    check("S-CFG-05", "层号宏集中定义、覆盖 0-4 与 8-15、两两不同",
          len(layer_defs) >= 12 and need.issubset(set(vals)) and len(vals) == len(set(vals)),
          "宏 %d 个，值 %s" % (len(layer_defs), sorted(set(vals))))

    # EEPROM 预算（承接 D5.8.8：头部 48 + DKL×204 + 宏区 ≥100 ≤ 4096）
    if dkl_v > 0:
        used = 48 + dkl_v * 204 + 100
        check("S-CFG-06", "EEPROM 预算成立（头部 48 + %d×204 + 宏 100 ≤ 4096）" % dkl_v,
              used <= 4096, "需要 %d B" % used)
    else:
        check("S-CFG-06", "EEPROM 预算成立", False, "DKL 未定义")

    # ---------------- 层表结构 ----------------
    idx = []
    for m in re.finditer(r"\[\s*([A-Za-z_]\w*|\d+)\s*\]\s*=\s*LAYOUT_ansi_84\s*\(", keymap_text):
        tok = m.group(1)
        if tok.isdigit():
            idx.append(int(tok))
        else:
            idx.append(defines.get(tok, -999))
    check("S-KEY-01", "keymap.c 层定义覆盖 {0-4, 8-15}、索引不重复（5-7 可为空层）",
          need.issubset(set(idx)) and len(idx) == len(set(idx))
          and all(0 <= v <= 15 for v in idx),
          "解析到 %d 层：%s" % (len(idx), sorted(idx)))
    check("S-KEY-02", "keymap.c 使用 LAYOUT_ansi_84（84 键布局）",
          "LAYOUT_ansi_84(" in keymap_text)

    # ---------------- 负向约束 ----------------
    check("S-NEG-01", "未开启 STRICT_LAYER_RELEASE（否则松开无法按按下层解析）",
          re.search(r"^\s*#\s*define\s+STRICT_LAYER_RELEASE", src_text, re.M) is None)
    check("S-NEG-02", "未使用 process_record_nocache（必须用按下时缓存层）",
          "process_record_nocache" not in src_text)
    check("S-NEG-03", "无动态内存（malloc/calloc/realloc/free）—— 无队列约束",
          re.search(r"\b(malloc|calloc|realloc|free)\s*\(", src_text) is None)
    check("S-NEG-04", "源码中无 /tmp 路径", "/tmp" not in src_text)

    # ---------------- 预算常量 ----------------
    for cid, num, what in (
        ("S-BUD-01", 250, "单命令动作上限 250"),
        ("S-BUD-02", 64, "计数插入录制容量 64"),
        ("S-BUD-03", 100, "可视选区跨度上限 100"),
    ):
        check(cid, "存在预算常量 %d（%s）" % (num, what),
              re.search(r"\b%d\b" % num, src_text) is not None,
              "源码中未出现 %d（若实现用宏/表达式请改用具名常量）" % num)

    # ---------------- 原厂未改动（哈希核对） ----------------
    bad = []
    for rel, want in EXPECTED_HASH.items():
        path = os.path.join(kb, rel)
        if not os.path.exists(path):
            bad.append(rel + "(缺失)")
            continue
        h = hashlib.sha256(open(path, "rb").read()).hexdigest()[:16]
        if h != want:
            bad.append("%s(%s≠%s)" % (rel, h, want))
    check("S-ORIG-01", "原厂驱动/配置/default/via keymap 13 项哈希未变", not bad,
          "；".join(bad))

    # ---------------- 文档 ----------------
    repo = os.path.abspath(args.repo_root or os.path.join(km, "承接报告.md"))
    report = os.path.join(km, "承接报告.md")
    rep_text = read(report)
    check("S-DOC-01", "承接报告存在（keymaps/vim/承接报告.md）", os.path.exists(report))
    check("S-DOC-02", "承接报告首部标注 README commit + 行数",
          ("56f7ee87" in rep_text) and ("1067" in rep_text))
    check("S-DOC-03", "源码含中文注释（UTF-8）",
          any(ord(ch) > 0x4E00 for ch in src_text))

    passed = sum(1 for r in RESULTS if r[1])
    failed = len(RESULTS) - passed
    print("\n----- 静态检查：PASS %d / FAIL %d（共 %d）-----" % (passed, failed, len(RESULTS)))
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
