#!/usr/bin/env bash
# A 版测试一键入口：夹具自检 → 静态检查 → 主机功能测试 → 编译门禁。
#
# 输出每个套件的 PASS/FAIL 统计与总退出码（0 = 全绿）。
# 日志写到持久目录 测试/日志/（禁止 /tmp）。
#
# 用法：
#   ./run-all.sh                  # 默认被测 keymap = vim
#   ./run-all.sh --keymap vim-a   # 换被测 keymap
#   ./run-all.sh --no-compile     # 跳过编译门禁（宿主无 ARM 工具链时）
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$HERE"
KEYMAP_NAME="vim"
RUN_COMPILE=1
RUN_STATIC=1
RUN_HOST=1

while [ $# -gt 0 ]; do
    case "$1" in
        --keymap) KEYMAP_NAME="$2"; shift 2 ;;
        --keymap=*) KEYMAP_NAME="${1#*=}"; shift ;;
        --no-compile) RUN_COMPILE=0; shift ;;
        --no-static) RUN_STATIC=0; shift ;;
        --no-host) RUN_HOST=0; shift ;;
        -h|--help)
            sed -n '2,12p' "$0" | sed 's/^# \{0,1\}//'
            exit 0 ;;
        *) echo "未知参数：$1" >&2; exit 2 ;;
    esac
done

KEYMAP_DIR="$(cd "$TEST_DIR/../.." && pwd)/$KEYMAP_NAME"
if [ ! -d "$KEYMAP_DIR" ]; then
    echo "错误：被测 keymap 目录不存在：$KEYMAP_DIR" >&2
    exit 2
fi

LOG_DIR="$TEST_DIR/日志"
mkdir -p "$LOG_DIR"
STAMP="$(date +%Y%m%d-%H%M%S)"
LOG="$LOG_DIR/run-$STAMP-$KEYMAP_NAME.log"
: >"$LOG"

# 同时输出到终端与日志
run() {
    echo "------------------------------------------------------------------"
    echo "▶ $*"
    "$@" 2>&1 | tee -a "$LOG"
    return "${PIPESTATUS[0]}"
}

echo "=================================================================="
echo " qmk-vim-alt / Air75 V2 —— A 版测试（一键运行）"
echo "   被测 keymap : $KEYMAP_NAME"
echo "   目录        : $KEYMAP_DIR"
echo "   日志        : $LOG"
echo "   时间        : $(date '+%F %T %Z')"
echo "=================================================================="

SELF_RC=0
STATIC_RC=0
HOST_RC=0
COMPILE_RC=0

# 1. 夹具自检（不依赖实现；必须全绿，否则功能用例结论不可信）
run make -C "$TEST_DIR/主机测试" selftest || SELF_RC=$?

# 2. 静态检查
if [ "$RUN_STATIC" = "1" ]; then
    run python3 "$TEST_DIR/静态检查/static_check.py" --keymap-dir "$KEYMAP_DIR" || STATIC_RC=$?
else
    echo "（跳过静态检查）"
fi

# 3. 主机功能测试（帧级）
if [ "$RUN_HOST" = "1" ]; then
    run make -C "$TEST_DIR/主机测试" host KEYMAP_DIR="$KEYMAP_DIR" || HOST_RC=$?
else
    echo "（跳过主机测试）"
fi

# 4. 编译门禁（真实 ARM 工具链；宿主没有则 BLOCKED 退出 3）
if [ "$RUN_COMPILE" = "1" ]; then
    run "$TEST_DIR/编译门禁/compile_gate.sh" --keymap "$KEYMAP_NAME" || COMPILE_RC=$?
    if [ "$COMPILE_RC" = "3" ]; then
        echo "注意：编译门禁 BLOCKED（未证明可编译），不计为 PASS。"
    fi
else
    echo "（跳过编译门禁）"
fi

echo "=================================================================="
echo " 汇总（被测 keymap：$KEYMAP_NAME）"
printf "   夹具自检   : %s\n" "$([ "$SELF_RC" = "0" ] && echo PASS || echo "FAIL(rc=$SELF_RC)")"
printf "   静态检查   : %s\n" "$([ "$STATIC_RC" = "0" ] && echo PASS || echo "FAIL(rc=$STATIC_RC)")"
printf "   主机测试   : %s\n" "$([ "$HOST_RC" = "0" ] && echo PASS || echo "FAIL(rc=$HOST_RC)")"
if [ "$RUN_COMPILE" = "1" ]; then
    if [ "$COMPILE_RC" = "0" ]; then
        printf "   编译门禁   : PASS\n"
    elif [ "$COMPILE_RC" = "3" ]; then
        printf "   编译门禁   : BLOCKED（宿主无 ARM 工具链，请在容器 qmk-air75 运行）\n"
    else
        printf "   编译门禁   : FAIL(rc=$COMPILE_RC)\n"
    fi
fi

FAILED=0
[ "$SELF_RC" != "0" ] && FAILED=1
[ "$STATIC_RC" != "0" ] && FAILED=1
[ "$HOST_RC" != "0" ] && FAILED=1
[ "$COMPILE_RC" != "0" ] && FAILED=1

echo "------------------------------------------------------------------"
if [ "$FAILED" = "0" ]; then
    echo " 总判定：全绿（PASS）"
    exit 0
fi
echo " 总判定：未全绿（FAIL / BLOCKED；细节见上方与日志 $LOG）"
exit 1
