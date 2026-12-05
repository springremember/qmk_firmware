#!/usr/bin/env bash
# 编译门禁：用真实 ARM 工具链编译指定 keymap，并断言产物/符号/层宽。
#
# 运行位置：容器 qmk-air75（arm-none-eabi-gcc + qmk 可用）或任何装了 ARM 工具链的宿主。
# 宿主没有工具链时输出 BLOCKED 并退出 3（不得当成 PASS）。
#
# 用法：
#   ./compile_gate.sh [--keymap NAME]... [--all] [--qmk-root PATH] [--jobs N]
# 默认 keymap = vim；--all 依次编译 vim / vim-a / vim-b。
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$(cd "$HERE/.." && pwd)"
KEYMAPS_DIR="$(cd "$TEST_DIR/../.." && pwd)"
QMK_ROOT_DEFAULT="$(cd "$KEYMAPS_DIR/../../../../.." && pwd)"
LOG_DIR="$TEST_DIR/日志"
mkdir -p "$LOG_DIR"

KEYMAPS=()
QMK_ROOT="$QMK_ROOT_DEFAULT"
JOBS=4
ALL=0
BUILD_DIR_NAME=".build_atest"

while [ $# -gt 0 ]; do
    case "$1" in
        --keymap) KEYMAPS+=("$2"); shift 2 ;;
        --keymap=*) KEYMAPS+=("${1#*=}"); shift ;;
        --all) ALL=1; shift ;;
        --qmk-root) QMK_ROOT="$2"; shift 2 ;;
        --jobs) JOBS="$2"; shift 2 ;;
        --build-dir) BUILD_DIR_NAME="$2"; shift 2 ;;
        -h|--help)
            sed -n '2,12p' "$0" | sed 's/^# \{0,1\}//'
            exit 0 ;;
        *) echo "未知参数：$1" >&2; exit 2 ;;
    esac
done

if [ "$ALL" = "1" ] || [ ${#KEYMAPS[@]} -eq 0 ]; then
    KEYMAPS=("vim" "vim-a" "vim-b")
fi

echo "=================================================================="
echo " 编译门禁（A 版）"
echo "   QMK 根 : $QMK_ROOT"
echo "   keymaps: ${KEYMAPS[*]}"
echo "   日志   : $LOG_DIR"
echo "=================================================================="

# 环境检查：没有工具链就 BLOCKED（不冒充 PASS）
if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
    echo "[BLOCKED] 找不到 arm-none-eabi-gcc。"
    echo "          编译门禁必须在容器 qmk-air75 内运行："
    echo "          lxc_exec name=qmk-air75 command='cd $TEST_DIR && ./编译门禁/compile_gate.sh --all'"
    exit 3
fi
if ! command -v make >/dev/null 2>&1; then
    echo "[BLOCKED] 找不到 make"
    exit 3
fi
if [ ! -d "$QMK_ROOT/quantum" ]; then
    echo "[BLOCKED] QMK 根目录不正确：$QMK_ROOT"
    exit 3
fi

PASS=0
FAIL=0
FAILED_NAMES=()

for km in "${KEYMAPS[@]}"; do
    echo "------------------------------------------------------------------"
    echo "▶ keymap: $km"

    if [ ! -d "$KEYMAPS_DIR/$km" ]; then
        echo "  [FAIL] keymap 目录不存在：$KEYMAPS_DIR/$km"
        FAIL=$((FAIL + 1)); FAILED_NAMES+=("$km:目录不存在")
        continue
    fi
    for f in keymap.c config.h rules.mk; do
        if [ ! -f "$KEYMAPS_DIR/$km/$f" ]; then
            echo "  [WARN] 缺少 $km/$f"
        fi
    done

    LOG="$LOG_DIR/compile-$km.log"
    echo "  日志：$LOG"
    # QMK_USERSPACE=none 跳过 NFS 上的 user space 扫描；timeout 防止 qmk list-keyboards 卡死。
    ( cd "$QMK_ROOT" && timeout 300 env QMK_USERSPACE=none SKIP_VERSION=yes SKIP_GIT=yes \
        make "nuphy/air75_v2/ansi:$km" -j"$JOBS" BUILD_DIR="$BUILD_DIR_NAME" QMK_BIN="$HERE/qmk-fast" ) \
        >"$LOG" 2>&1
    rc=$?
    if [ $rc -ne 0 ]; then
        echo "  [FAIL] make 返回 $rc（尾部日志）"
        tail -n 25 "$LOG" | sed 's/^/        /'
        FAIL=$((FAIL + 1)); FAILED_NAMES+=("$km:make rc=$rc")
        continue
    fi

    # 产物：.build/nuphy_air75_v2_ansi_<km>.{bin,elf}
    BIN="$QMK_ROOT/$BUILD_DIR_NAME/nuphy_air75_v2_ansi_${km}.bin"
    ELF="$QMK_ROOT/$BUILD_DIR_NAME/nuphy_air75_v2_ansi_${km}.elf"
    if [ ! -f "$BIN" ]; then
        BIN="$(find "$QMK_ROOT/$BUILD_DIR_NAME" -maxdepth 2 -name "*${km}.bin" 2>/dev/null | head -n1)"
    fi
    if [ ! -f "$ELF" ]; then
        ELF="$(find "$QMK_ROOT/$BUILD_DIR_NAME" -maxdepth 2 -name "*${km}.elf" 2>/dev/null | head -n1)"
    fi
    if [ -z "${BIN:-}" ] || [ ! -f "$BIN" ]; then
        echo "  [FAIL] 未找到 .bin 产物（$QMK_ROOT/$BUILD_DIR_NAME/*${km}.bin）"
        FAIL=$((FAIL + 1)); FAILED_NAMES+=("$km:无 bin")
        continue
    fi
    SIZE=$(stat -c %s "$BIN")
    echo "  产物：$BIN（$SIZE B）"
    if [ "$SIZE" -le 0 ] || [ "$SIZE" -gt 131072 ]; then
        echo "  [FAIL] 固件大小越界（0 < size <= 131072，实际 $SIZE）"
        FAIL=$((FAIL + 1)); FAILED_NAMES+=("$km:size=$SIZE")
        continue
    fi

    if [ -z "${ELF:-}" ] || [ ! -f "$ELF" ]; then
        echo "  [FAIL] 未找到 .elf（无法做符号断言）"
        FAIL=$((FAIL + 1)); FAILED_NAMES+=("$km:无 elf")
        continue
    fi

    ok=1
    # 1) 16 层 keymaps：16 × 6 × 17 × 2 = 3264 B
    read -r K_SIZE _ < <(arm-none-eabi-nm -S --defined-only "$ELF" 2>/dev/null | awk '$4=="keymaps"{print $2, $4}')
    if [ "${K_SIZE:-}" = "00000cc0" ] || [ "${K_SIZE:-}" = "cc0" ]; then
        echo "  [PASS] keymaps 符号 3264 B（16 层）"
    else
        echo "  [FAIL] keymaps 符号大小异常：期望 3264 B（0xcc0），实际 ${K_SIZE:-未找到}"
        ok=0
    fi
    # 2) 层状态 32 位
    read -r L_SIZE _ < <(arm-none-eabi-nm -S --defined-only "$ELF" 2>/dev/null | awk '$4=="layer_state"{print $2, $4}')
    if [ "${L_SIZE:-}" = "00000004" ] || [ "${L_SIZE:-}" = "4" ]; then
        echo "  [PASS] layer_state 4 B（32 位层状态）"
    else
        echo "  [FAIL] layer_state 大小异常：期望 4 B，实际 ${L_SIZE:-未找到}"
        ok=0
    fi
    # 3) 关键符号
    if arm-none-eabi-nm --defined-only "$ELF" 2>/dev/null | awk '{print $3}' | grep -qx "process_record_user"; then
        echo "  [PASS] process_record_user 已链接"
    else
        echo "  [FAIL] 缺少 process_record_user 符号"
        ok=0
    fi
    # 4) Vim 键码符号（弱要求：能证明实现参与链接）
    if arm-none-eabi-nm --defined-only "$ELF" 2>/dev/null | grep -q "vim_"; then
        echo "  [PASS] 存在 vim_* 实现符号"
    else
        echo "  [WARN] 未找到 vim_* 符号（可能被内联/改名，需人工确认）"
    fi

    if [ "$ok" = "1" ]; then
        echo "  [PASS] $km 编译门禁通过"
        PASS=$((PASS + 1))
    else
        FAIL=$((FAIL + 1)); FAILED_NAMES+=("$km:符号断言")
    fi
done

echo "=================================================================="
echo "编译门禁结果：PASS=$PASS FAIL=$FAIL"
if [ "$FAIL" -ne 0 ]; then
    printf '  失败项：%s\n' "${FAILED_NAMES[*]}"
    echo "判定：FAIL"
    exit 1
fi
echo "判定：PASS"
exit 0
