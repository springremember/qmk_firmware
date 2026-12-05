#!/usr/bin/env bash
# 真机清单：从承接报告 §7 抽取 V01-V20，输出 UNVERIFIED 清单与状态文件。
#
# README §5.2 的 make all 子目标之一。真机项目无法在主机声明 PASS，
# 这里只生成「未验证」记录，交付前必须逐条实测或由用户书面接受。
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$(cd "$HERE/.." && pwd)"
KEYMAP_DIR="$(cd "$TEST_DIR/.." && pwd)"
REPORT="$KEYMAP_DIR/承接报告.md"
OUT_DIR="$TEST_DIR/验收"
mkdir -p "$OUT_DIR"

if [ ! -f "$REPORT" ]; then
    echo "错误：找不到承接报告 $REPORT" >&2
    exit 2
fi

python3 - "$REPORT" "$OUT_DIR" <<'PYEOF'
import re, sys, datetime
report, outdir = sys.argv[1], sys.argv[2]
text = open(report, encoding="utf-8").read()
# 取 §7 未验证项小节
m = re.search(r"##\s*7\.\s*未验证项.*?(?=\n##\s*8\.|\Z)", text, re.S)
section = m.group(0) if m else text
rows = []
for line in section.splitlines():
    if not line.strip().startswith("|"):
        continue
    cols = [c.strip() for c in line.strip().strip("|").split("|")]
    if len(cols) < 3:
        continue
    if not re.fullmatch(r"V\d{2}", cols[0]):
        continue
    rows.append((cols[0], cols[1], cols[3] if len(cols) > 3 else ""))
# 兜底：报告缺项时补齐 V01-V20 占位（仍标 UNVERIFIED，不伪造验证）
have = {r[0] for r in rows}
for i in range(1, 21):
    vid = "V%02d" % i
    if vid not in have:
        rows.append((vid, "（承接报告未列出）", "需在交付前补充验证方法"))
rows.sort(key=lambda r: r[0])

now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
md = ["# 真机验证清单（由 `make device` 生成）", "",
      "- 生成时间：%s" % now,
      "- 来源：`%s` §7 未验证项" % report,
      "- 状态：**全部 UNVERIFIED**（主机测试不能替代真机；未验证不得当 PASS）",
      "- 判定：交付前逐条实测勾选，或由用户书面接受未验证项", "",
      "| 编号 | 未验证项 | 验证方法（判定标准） | 状态 |", "|---|---|---|---|"]
for vid, title, how in rows:
    md.append("| %s | %s | %s | UNVERIFIED |" % (vid, title, how.replace("|", "\\|")))
md += ["", "> 本文件仅供交付核对；`make device` 成功 ≠ 真机通过。"]
open(outdir + "/真机清单.md", "w", encoding="utf-8").write("\n".join(md) + "\n")
with open(outdir + "/真机清单.status", "w", encoding="utf-8") as f:
    for vid, title, _ in rows:
        f.write("%s UNVERIFIED %s\n" % (vid, title))
print("真机清单：%d 项，全部 UNVERIFIED -> %s/真机清单.md" % (len(rows), outdir))
PYEOF
rc=$?
echo "状态文件：$OUT_DIR/真机清单.status"
echo "注意：UNVERIFIED 不是 PASS；交付前必须实测或书面接受。"
exit $rc
