#!/usr/bin/env bash
# 主机测试覆盖率：gcc --coverage 构建变体 → 跑全部主机用例 → gcov 统计实现源码。
#
# README §5.2 的 make all 子目标之一。输出持久报告：覆盖率/覆盖报告.md
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$(cd "$HERE/.." && pwd)"
KEYMAPS_DIR="$(cd "$TEST_DIR/../.." && pwd)"
KEYMAP_NAME="vim"

while [ $# -gt 0 ]; do
    case "$1" in
        --keymap) KEYMAP_NAME="$2"; shift 2 ;;
        --keymap=*) KEYMAP_NAME="${1#*=}"; shift ;;
        -h|--help) sed -n '2,6p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "未知参数：$1" >&2; exit 2 ;;
    esac
done

KEYMAP_DIR="$KEYMAPS_DIR/$KEYMAP_NAME"
HOST_DIR="$TEST_DIR/主机测试"
OUT_DIR="$TEST_DIR/覆盖率"
LOG_DIR="$TEST_DIR/日志"
mkdir -p "$OUT_DIR" "$LOG_DIR"
BIN_BASE="host-tests-${KEYMAP_NAME}-cov"
COV_BIN="$HOST_DIR/产物/$BIN_BASE"

if [ ! -d "$KEYMAP_DIR" ]; then
    echo "错误：找不到 keymap 目录 $KEYMAP_DIR" >&2
    exit 2
fi

echo "=================================================================="
echo " 主机测试覆盖率（gcc --coverage + gcov）"
echo "   被测 keymap：$KEYMAP_NAME"
echo "   报告目录  ：$OUT_DIR"
echo "=================================================================="

# 1) 构建覆盖率变体（--coverage 会生成 .gcno，不能删）
if ! make -C "$HOST_DIR" -B "产物/$BIN_BASE" KEYMAP_DIR="$KEYMAP_DIR" >"$LOG_DIR/coverage-build.log" 2>&1; then
    echo "[FAIL] 覆盖率变体编译失败，见 $LOG_DIR/coverage-build.log"
    exit 1
fi

# 2) 清旧计数，跑全部用例（用例子进程会 __gcov_reset/dump）
rm -f "$HOST_DIR"/产物/*.gcda
( cd "$HOST_DIR" && "./产物/$BIN_BASE" >"$LOG_DIR/coverage-run.log" 2>&1 )
TEST_RC=$?
if [ "$TEST_RC" -ne 0 ]; then
    echo "[FAIL] 覆盖率变体用例未全绿（rc=$TEST_RC），见 $LOG_DIR/coverage-run.log"
    exit 1
fi

# 3) 逐文件 gcov
WORK="$OUT_DIR/gcov-work"
rm -rf "$WORK"
mkdir -p "$WORK"
REPORT="$OUT_DIR/覆盖报告.md"
TMP="$OUT_DIR/.cov.rows"
: >"$TMP"

for src in "$KEYMAP_DIR"/*.c; do
    base="$(basename "$src" .c)"
    gcda="$HOST_DIR/产物/${BIN_BASE}-${base}.gcda"
    [ -f "$gcda" ] || continue
    out="$( cd "$WORK" && gcov -b -c -o "$HOST_DIR/产物" "$gcda" 2>&1 )"
    pct="$(printf '%s\n' "$out" | sed -n 's/^Lines executed:\([0-9.]*\)% of \([0-9]*\)$/\1 \2/p' | head -1)"
    [ -n "$pct" ] || continue
    p="${pct%% *}"
    n="${pct##* }"
    exec_lines=$(python3 -c "print(round(float('$p')*$n/100))")
    printf '%s\t%s\t%s\t%s\n' "$(basename "$src")" "$p" "$n" "$exec_lines" >>"$TMP"
done

# 4) 写报告
{
    echo "# 主机测试覆盖率报告（make coverage 生成）"
    echo
    echo "- 生成时间：$(date '+%F %T %Z')"
    echo "- 被测实现：\`$KEYMAP_DIR\`"
    echo "- 构建/运行日志：\`测试/日志/coverage-build.log\`、\`测试/日志/coverage-run.log\`"
    echo "- 口径：行覆盖率（gcov -b -c）；只统计被测实现 .c；测试夹具/用例自身不计入"
    echo
    echo "| 实现文件 | 代码行 | 已执行（约） | 行覆盖率 |"
    echo "|---|---|---|---|"
    total=0; hit=0
    while IFS=$'\t' read -r f p n e; do
        echo "| $f | $n | $e | ${p}% |"
        total=$((total + n)); hit=$((hit + e))
    done <"$TMP"
    if [ "$total" -gt 0 ]; then
        overall=$(python3 -c "print(round(100.0*$hit/$total,2))")
    else
        overall=0
    fi
    echo
    echo "**加权总行覆盖率：${overall}%**（已执行约 $hit / $total 行）"
    echo
    echo "> 说明：fork 子进程在用例前后调用 \`__gcov_reset/__gcov_dump\`，计数由 libgcov 合并；"
    echo "> 覆盖率只反映主机可执行路径，不等价真机行为（真机清单见 \`验收/真机清单.md\`）。"
} >"$REPORT"

# 清理 gcov 中间文件，保留报告与日志
rm -f "$WORK"/*.gcov
rm -f "$TMP"

echo "覆盖率报告：$REPORT"
grep -E "加权总行覆盖率" "$REPORT" || true
echo "判定：PASS（覆盖率报告已生成；用例全绿）"
exit 0
