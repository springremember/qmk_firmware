#!/usr/bin/env python3
"""
从 文档/测试规则-合并.md §4 的 287 行需求基线，生成 v2 需求矩阵：
  测试/规则/需求矩阵.csv
  测试/规则/需求矩阵.md

说明：
- 旧矩阵的 ✅ 只代表「当时有帧/静态用例」，不代表宿主语义正确；
  v2 增加 layers / sem_family / exec_status 三列，把「有测试」与「验收正确」分开。
- 分层是「按 README 小节 + 行内编辑关键字」的初版标注；用例落地时逐行复核。
- 不改旧文件；旧矩阵仍是历史来源。
"""
import csv
import re
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
KEYMAP = HERE.parent.parent
SRC = KEYMAP / "文档" / "测试规则-合并.md"
OUT_CSV = HERE / "需求矩阵.csv"
OUT_MD = HERE / "需求矩阵.md"
OUT_SEC = HERE / "需求矩阵-节汇总.md"

ROW_RE = re.compile(r"^\|\s*(\d+)\s*\|\s*(.+?)\s*\|\s*(.+?)\s*\|\s*(✅|⚠️|⚪|❌)\s*\|$")
SEC_RE = re.compile(r"§(\d+(?:\.\d+)*)")

# 行内包含这些编辑关键字时，Normal/Shift 小节需要宿主语义用例。
EDIT_KW = [
    "x", "X", "s", "S", "C", "D", "Y", "p", "P", "J", "u", "dd", "dw", "db",
    "de", "dk", "d$", "dG", "dgg", "cc", "cw", "cb", "ce", "yy", "yw", "yb",
    "ye", "yl", "yj", "yk", "y0", "y$", "yG", "ygg", "删除", "复制", "粘贴",
    "整行", "编辑", "寄存器", ">>", "<<", "3dd", "多行",
]
DEV_KW = ["真机", "无线", "睡眠", "观感", "EEPROM", "VIA", "Bootloader", "原厂驱动",
          "宿主", "链路", "断开", "侧灯", "功耗", "手感"]
STATIC_KW = ["层表", "层写法", "构建", "配置", "静态", "键码定义", "禁止", "负向",
             "预算", "编译", "层号", "文件", "源码", "命名", "断言"]

# 明确需要宿主语义的行（按 README 小节）
SEM_BY_SECTION = {
    "2.3": "SEM-VIS", "2.4": "SEM-VIS",
    "2.5": "SEM-ED",
    "2.7.1": "SEM-INS", "2.7.2": "SEM-INS", "2.7.3": "SEM-INS",
    "2.7.4": "SEM-P",
    "2.1.3": "SEM-MOD",
    "2.8.2": "SEM-ED", "2.8.4": "SEM-ED",
}
# 行号级例外/补充（旧矩阵 #）
SEM_OVERRIDE = {
    60: "SEM-MOD", 61: "SEM-MOD", 63: "SEM-MOD", 214: "SEM-MOD",
    129: "SEM-VIS", 209: "SEM-VIS",
    192: "SEM-P",
    196: "SEM-ED", 198: "SEM-ED", 199: "SEM-ED", 200: "SEM-ED",
    201: "SEM-ED", 202: "SEM-ED", 203: "SEM-ED",
    # Normal/Shift 编辑键（2.2.1/2.2.2）
    78: "SEM-INS", 80: "SEM-ED", 81: "SEM-ED", 82: "SEM-ED", 83: "SEM-ED",
    101: "SEM-ED", 102: "SEM-ED", 103: "SEM-VIS", 105: "SEM-P",
    106: "SEM-INS", 107: "SEM-ED",
}


def chapter_of(n):
    if n <= 3:
        return 1
    if n <= 224:
        return 2
    if n <= 262:
        return 3
    if n <= 285:
        return 4
    return 5


def classify(n, point, old):
    ch = chapter_of(n)
    m = SEC_RE.search(point)
    sec = m.group(1) if m else ""
    if old == "⚪":
        return ch, sec, "NA", "", "NA", "说明性/流程项/不适用"

    if ch == 1:
        return ch, sec, "S/H", "", "S/H", "层表/构建/通用规则"

    if ch == 5:
        if any(k in point for k in DEV_KW):
            return ch, sec, "H+DEV", "", "DEV", "真机/宿主/原厂项"
        if any(k in point for k in STATIC_KW):
            return ch, sec, "S/C", "", "S/C", "静态/编译/文档"
        if sec in ("5.4", "5.6"):
            return ch, sec, "NA", "", "NA", "流程/交付项"
        return ch, sec, "S/H", "", "S/H", "实现约束/预算"

    if ch == 3:
        if "Caps" in point and ("Fn" in point or "原厂" in point):
            return ch, sec, "H+SEM+DEV", "SEM-MOD", "SEM 部分", "原厂 Fn Caps"
        return ch, sec, "H+DEV", "", "H+DEV", "Alt/Fn 层（宿主效果需真机）"

    if ch == 4:
        return ch, sec, "H+DEV", "", "H+DEV", "鼠标（宿主/真机）"

    # 第二章
    if sec.startswith("2.1.5"):
        return ch, sec, "H+DEV", "", "H+DEV", "灯光颜色/观感"
    if n == 110:
        return ch, sec, "H+DEV", "", "H+DEV", "缩进依赖编辑器 Tab 语义"
    if sec.startswith("2.3") or sec.startswith("2.4"):
        sem = "SEM-VIS"
    elif sec.startswith("2.5"):
        sem = "SEM-ED"
    elif sec.startswith("2.7.1") or sec.startswith("2.7.2") or sec.startswith("2.7.3"):
        sem = "SEM-INS"
    elif sec.startswith("2.7.4"):
        sem = "SEM-P"
    elif sec.startswith("2.1.3"):
        sem = "SEM-MOD"
    elif sec.startswith("2.8.2") or sec.startswith("2.8.4"):
        sem = "SEM-ED"
    else:
        sem = ""
    if sem:
        # 2.2/2.8 只有编辑关键字才需要宿主语义（2.3–2.7 已按节定义）
        # 2.2/2.8 只有编辑关键字才需要宿主语义
        if n in SEM_OVERRIDE:
            sem = SEM_OVERRIDE[n]
        status = "SEM 部分" if sem in ("SEM-VIS", "SEM-P", "SEM-MOD") else "SEM 待补"
        return ch, sec, "H+SEM", sem, status, "宿主文本/选区/剪贴板"
    if n in SEM_OVERRIDE:
        sem = SEM_OVERRIDE[n]
        status = "SEM 部分" if sem in ("SEM-VIS", "SEM-P", "SEM-MOD") else "SEM 待补"
        return ch, sec, "H+SEM", sem, status, "宿主文本/选区/剪贴板"
    if sec in ("2.1.2", "2.1.4", "2.6", "2.9", "2.10.1", "2.10.2", "2.10.3"):
        return ch, sec, "H", "", "H", "模式/计数/修饰（帧级）"
    if sec in ("2.2.3", "2.2.4"):
        return ch, sec, "H+DEV", "", "H+DEV", "Ctrl/Alt/GUI 宿主行为"
    return ch, sec, "H", "", "H", "帧级行为"


def parse():
    text = SRC.read_text(encoding="utf-8")
    rows = []
    for line in text.splitlines():
        m = ROW_RE.match(line)
        if m:
            rows.append((int(m.group(1)), m.group(2), m.group(3), m.group(4)))
    return rows


def main():
    rows = parse()
    if len(rows) != 287:
        print(f"WARN: 解析到 {len(rows)} 行（预期 287）", file=sys.stderr)
    out = []
    for i, (n, point, cases, old) in enumerate(rows, 1):
        ch, sec, layers, sem, status, note = classify(n, point, old)
        out.append({
            "req_id": f"REQ-{i:03d}",
            "old_no": n,
            "chapter": ch,
            "section": sec,
            "checkpoint": point,
            "old_cases": cases,
            "old_status": old,
            "layers": layers,
            "sem_family": sem,
            "exec_status": status,
            "note": note,
        })
    with OUT_CSV.open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(out[0].keys()), lineterminator="\n")
        w.writeheader()
        w.writerows(out)

    lines = ["# 需求矩阵 v2（287 行）", "",
             "> 由 `测试/规则/gen_matrix.py` 从 `文档/测试规则-合并.md` §4 生成。",
             "> `layers` 是验证层，`exec_status` 是执行状态；`SEM 待补` 不是 PASS。", "",
             "| REQ | 原# | 节 | 核对点 | 验证层 | 语义族 | 执行状态 | 备注 |",
             "|---|---:|---|---|---|---|---|---|"]
    for r in out:
        lines.append("| {req_id} | {old_no} | {section} | {checkpoint} | {layers} | {sem_family} | {exec_status} | {note} |".format(**r))
    OUT_MD.write_text("\n".join(lines) + "\n", encoding="utf-8")

    # 节汇总
    from collections import defaultdict
    secs = defaultdict(lambda: {"n": 0, "layers": Counter(), "sem": Counter(), "status": Counter()})
    for r in out:
        d = secs[r["section"] or "?"]
        d["n"] += 1
        d["layers"][r["layers"]] += 1
        d["sem"][r["sem_family"]] += 1
        d["status"][r["exec_status"]] += 1
    def key(s):
        return [int(x) if x.isdigit() else 0 for x in s.split(".")]
    lines2 = ["# 需求矩阵 v2 —— 按 README 节汇总", "",
              "> 由 `gen_matrix.py` 生成；完整 287 行见 `需求矩阵.csv` / `需求矩阵.md`。", "",
              "| README 节 | 条数 | 验证层分布 | 语义族 | 执行状态 |",
              "|---|---:|---|---|---|"]
    for sec in sorted(secs, key=key):
        d = secs[sec]
        lay = ", ".join(f"{k}×{v}" for k, v in d["layers"].most_common())
        sem = ", ".join(f"{k}×{v}" for k, v in d["sem"].most_common() if k) or "—"
        st = ", ".join(f"{k}×{v}" for k, v in d["status"].most_common())
        lines2.append(f"| §{sec} | {d['n']} | {lay} | {sem} | {st} |")
    OUT_SEC.write_text("\n".join(lines2) + "\n", encoding="utf-8")

    c = Counter(r["exec_status"] for r in out)
    s = Counter(r["sem_family"] for r in out if r["sem_family"])
    ch = Counter(r["chapter"] for r in out)
    print(f"rows={len(out)} chapters={dict(sorted(ch.items()))}")
    print("status:", dict(c))
    print("sem:", dict(s))


if __name__ == "__main__":
    main()
