#!/usr/bin/env bash
# =====================================================================
# B 版测试代码 —— 一键门禁 run-all.sh
# ---------------------------------------------------------------------
# 步骤（对应 README §5.2 make all 的子目标）：
#   0. gen      生成 LAYOUT / 原厂层表头文件（读 keyboard.json / default keymap）
#   1. static   静态检查（配置、层表、负向约束、预算、原厂未改动、文档）
#   2. selftest 夹具自检（证明 stub / 帧模型 / 断言可信，与被测实现无关）
#   3. table    静态逐格断言（只编译 keymap.c，读真实 keymaps 表）
#   4. host     主机行为套件（全部实现 .c + QMK stub，帧级断言）
#   5. compile  编译门禁（真实 ARM 工具链，产物 .bin）
#
# 用法：
#   ./run-all.sh                  # 默认目标 keymaps/vim，跑 0-4（含 ARM 编译）
#   ./run-all.sh --all            # vim / vim-a / vim-b 三个目标全跑
#   ./run-all.sh -t vim-a         # 指定目标
#   ./run-all.sh --no-compile     # 跳过 ARM 编译门禁（快速）
#   ./run-all.sh --compile-only   # 只跑编译门禁
#   ./run-all.sh -f ESC           # 只跑匹配的用例（传给 runner 的过滤器）
#   ./run-all.sh --list           # 列出全部用例编号
#   ./run-all.sh -v               # 显示完整编译/运行输出
# 退出码：0 = 全绿；1 = 有 FAIL
# 约束：不使用 /tmp；全部产物写在本目录 out/。
# =====================================================================
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KB="$(cd "$HERE/../../.." && pwd)"                 # ansi/
KEYMAPS="$(cd "$HERE/../.." && pwd)"               # keymaps/
# 从测试-乙 向上 7 层到 qmk_firmware 根
QMK="$(cd "$HERE/../../../../../../.." && pwd)"

TARGETS=("vim")
DO_COMPILE=1
COMPILE_ONLY=0
VERBOSE=0
FILTER=""
LIST_ONLY=0

CFLAGS=(-std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-function
        -Wno-sign-compare -Wno-missing-field-initializers
        -Istub -Igen -Itests -I"$KB" -DQMK_KEYBOARD_H='"qmk_stub.h"')
# 每个目标补：目标 keymap 目录（config.h/vim.h）+ 强制包含 config.h（等价 QMK 构建）
target_cflags() {
    local km="$KEYMAPS/$1"
    printf '%s\n' "-I$km" "-include" "$km/config.h"
}

while [ $# -gt 0 ]; do
    case "$1" in
        -t|--target) TARGETS=("$2"); shift 2 ;;
        --all) TARGETS=(vim vim-a vim-b); shift ;;
        --no-compile) DO_COMPILE=0; shift ;;
        --compile-only) COMPILE_ONLY=1; shift ;;
        -f|--filter) FILTER="$2"; shift 2 ;;
        -v|--verbose) VERBOSE=1; shift ;;
        -h|--help) sed -n '3,26p' "$0"; exit 0 ;;
        *) echo "未知参数：$1（-h 看用法）"; exit 2 ;;
    esac
done

cd "$HERE" || exit 1
mkdir -p out
TOTAL_FAIL=0
declare -a SUMMARY=()

note() { SUMMARY+=("$1"); }

say() { printf '%s\n' "$*"; }
hr()  { printf '%s\n' "------------------------------------------------------------------"; }

show_log() {
    local f="$1"
    if [ "$VERBOSE" -eq 1 ]; then cat "$f"; else tail -n 40 "$f"; fi
}

# ---------------------------------------------------------------------
# 0. 生成头文件
# ---------------------------------------------------------------------
step_gen() {
    hr; say "== 0) 生成布局头文件 =="
    if python3 gen_layout.py > out/gen.log 2>&1; then
        say "[PASS] gen  LAYOUT_ansi_84 / 原厂层表已生成"
        note "gen            PASS"
    else
        say "[FAIL] gen 生成失败："; show_log out/gen.log
        note "gen            FAIL"
        TOTAL_FAIL=$((TOTAL_FAIL + 1))
    fi
}

# ---------------------------------------------------------------------
# 1. 静态检查（每个目标各一份：keymap 目录不同）
# ---------------------------------------------------------------------
step_static() {
    local t="$1"
    hr; say "== 1) 静态检查：$t =="
    python3 tools/static_check.py --keymap-dir "$KEYMAPS/$t" --keyboard-dir "$KB" \
        > "out/static-$t.log" 2>&1
    local rc=$?
    cat "out/static-$t.log"
    if [ $rc -eq 0 ]; then note "static[$t]      PASS"; else note "static[$t]      FAIL"; TOTAL_FAIL=$((TOTAL_FAIL + 1)); fi
}

# ---------------------------------------------------------------------
# 2. 夹具自检
# ---------------------------------------------------------------------
step_selftest() {
    hr; say "== 2) 夹具自检（stub / 帧模型） =="
    if [ "$VERBOSE" -eq 1 ]; then
        gcc "${CFLAGS[@]}" tests/selftest_keymap.c tests/selftest.c tests/selftest_main.c \
            stub/qmk_stub.c stub/weak.c stub/host.c -o out/selftest 2>&1 | tee out/selftest-build.log
    else
        gcc "${CFLAGS[@]}" tests/selftest_keymap.c tests/selftest.c tests/selftest_main.c \
            stub/qmk_stub.c stub/weak.c stub/host.c -o out/selftest > out/selftest-build.log 2>&1
    fi
    if [ $? -ne 0 ]; then
        say "[FAIL] selftest 编译失败："; show_log out/selftest-build.log
        note "selftest       FAIL(编译)"; TOTAL_FAIL=$((TOTAL_FAIL + 1)); return
    fi
    timeout 120 ./out/selftest ${FILTER:+"$FILTER"} > out/selftest.log 2>&1
    local rc=$?
    tail -n 3 out/selftest.log
    if [ $rc -eq 0 ]; then say "[PASS] selftest（夹具自检全绿）"; note "selftest       PASS";
    else say "[FAIL] selftest（夹具自身有问题，先修夹具）"; grep -E '^\[FAIL\]' out/selftest.log | head -20; note "selftest       FAIL"; TOTAL_FAIL=$((TOTAL_FAIL + 1)); fi
}

# ---------------------------------------------------------------------
# 生成 keymap_probe.c（把目标 keymap.c 包进来，得到 keymaps 完整类型）
# ---------------------------------------------------------------------
gen_probe() {
    local t="$1" km="$KEYMAPS/$1" out="out/$1"
    mkdir -p "$out"
    if [ ! -f "$km/keymap.c" ]; then return 1; fi
    local abs
    abs="$(readlink -f "$km/keymap.c")"
    cat > "$out/probe.c" <<EOF
/* 自动生成（run-all.sh）：包入目标 keymap.c，取得 keymaps 的完整数组类型 */
#include "qmk_stub.h"
#if __has_include("$(dirname "$abs")/config.h")
#    include "$(dirname "$abs")/config.h"
#endif
#include "$abs"
const uint8_t test_keymap_layer_count = sizeof(keymaps) / sizeof(keymaps[0]);
EOF
    return 0
}

# ---------------------------------------------------------------------
# 3. 静态逐格断言：只链接 keymap.c（宽松链接，避免依赖 glue 符号）
# ---------------------------------------------------------------------
step_table() {
    local t="$1"
    hr; say "== 3) 静态逐格断言：$t =="
    local km="$KEYMAPS/$t" out="out/$t"
    if ! gen_probe "$t"; then
        say "[FAIL] 目标 $t 没有 keymap.c（功能未实现）"
        note "table[$t]      FAIL(无实现)"; TOTAL_FAIL=$((TOTAL_FAIL + 1)); return
    fi
    mapfile -t TCF < <(target_cflags "$t")
    if ! gcc "${CFLAGS[@]}" "${TCF[@]}" -no-pie "$out/probe.c" \
            stub/qmk_stub.c stub/weak.c stub/host.c tests/test_table.c tests/table_main.c \
            -Wl,--unresolved-symbols=ignore-all -o "$out/table" > "$out/table-build.log" 2>&1; then
        say "[FAIL] 表测试编译失败（keymap.c 无法用 QMK stub 编译）："
        show_log "$out/table-build.log"
        note "table[$t]      FAIL(编译)"; TOTAL_FAIL=$((TOTAL_FAIL + 1)); return
    fi
    timeout 120 "./$out/table" ${FILTER:+"$FILTER"} > "$out/table.log" 2>&1
    local rc=$?
    if [ $rc -eq 0 ]; then
        tail -n 2 "$out/table.log"
        say "[PASS] table[$t]"; note "table[$t]      PASS"
    else
        grep -E '^\[FAIL\]' "$out/table.log" | head -30
        tail -n 2 "$out/table.log"
        say "[FAIL] table[$t]（静态逐格断言不达标）"; note "table[$t]      FAIL"
        TOTAL_FAIL=$((TOTAL_FAIL + 1))
    fi
}

# ---------------------------------------------------------------------
# 4. 主机行为套件：目标全部 .c + stub
# ---------------------------------------------------------------------
step_host() {
    local t="$1"
    hr; say "== 4) 主机行为套件：$t =="
    local km="$KEYMAPS/$t" out="out/$t"
    if [ ! -f "$km/keymap.c" ]; then
        say "[FAIL] 目标 $t 没有 keymap.c（功能未实现）"
        note "host[$t]       FAIL(无实现)"; TOTAL_FAIL=$((TOTAL_FAIL + 1)); return
    fi
    gen_probe "$t" || true
    local extra=()
    while IFS= read -r f; do extra+=("$f"); done < <(find "$km" -maxdepth 1 -name '*.c' ! -name 'keymap.c' ! -name 'vim_platform.c' | sort)
    mapfile -t TCF < <(target_cflags "$t")
    if ! gcc "${CFLAGS[@]}" "${TCF[@]}" "$out/probe.c" ${extra[@]+"${extra[@]}"} \
            stub/qmk_stub.c stub/weak.c stub/host.c \
            tests/test_table.c tests/test_esc_normal.c tests/test_ops_visual.c \
            tests/test_mouse_altfn_led.c tests/test_review.c tests/main.c \
            -o "$out/host" > "$out/host-build.log" 2>&1; then
        say "[FAIL] 主机套件编译/链接失败（实现无法用 QMK stub 编译，或缺少实现文件）："
        show_log "$out/host-build.log"
        note "host[$t]       FAIL(编译)"; TOTAL_FAIL=$((TOTAL_FAIL + 1)); return
    fi
    timeout 300 "./$out/host" ${FILTER:+"$FILTER"} > "$out/host.log" 2>&1
    local rc=$?
    grep -E '^\[FAIL\]' "$out/host.log" | head -40
    tail -n 2 "$out/host.log"
    if [ $rc -eq 0 ]; then
        say "[PASS] host[$t]"; note "host[$t]       PASS"
    else
        say "[FAIL] host[$t]（行为套件有失败）"; note "host[$t]       FAIL"
        TOTAL_FAIL=$((TOTAL_FAIL + 1))
    fi
}

# ---------------------------------------------------------------------
# 5. 编译门禁：真实 ARM 工具链
# ---------------------------------------------------------------------
step_compile() {
    local t="$1"
    hr; say "== 5) 编译门禁：$t =="
    local out="out/arm-$t"
    if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
        say "[SKIP] 编译门禁：宿主无 arm-none-eabi-gcc（请在容器 qmk-air75 内执行同一命令）"
        note "compile[$t]    SKIP(无工具链)"; return
    fi
    if [ ! -f "$KEYMAPS/$t/keymap.c" ]; then
        say "[FAIL] 编译门禁：目标 $t 不存在"
        note "compile[$t]    FAIL(无实现)"; TOTAL_FAIL=$((TOTAL_FAIL + 1)); return
    fi
    ( cd "$QMK" && timeout 900 make "nuphy/air75_v2/ansi:$t" SKIP_VERSION=yes -j"$(nproc)" \
        BUILD_DIR="$HERE/$out" ) > "out/compile-$t.log" 2>&1
    local rc=$?
    local bin="$HERE/$out/nuphy_air75_v2_ansi_$t.bin"
    if [ $rc -eq 0 ] && [ -f "$bin" ]; then
        say "[PASS] compile[$t] 产物 $(stat -c%s "$bin") B：$bin"
        note "compile[$t]    PASS"
    else
        say "[FAIL] compile[$t]（rc=$rc）："
        grep -E "error:|Error|错误|undefined reference" "out/compile-$t.log" | head -30
        tail -n 15 "out/compile-$t.log"
        note "compile[$t]    FAIL"
        TOTAL_FAIL=$((TOTAL_FAIL + 1))
    fi
}

# ---------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------
say "B 版测试门禁（qmk-vim-alt / NuPhy Air75 V2）"
say "测试目录：$HERE"
say "目标：${TARGETS[*]}；编译门禁：$([ $DO_COMPILE -eq 1 ] && echo 开 || echo 关)"

step_gen

if [ "$COMPILE_ONLY" -eq 0 ]; then
    for t in "${TARGETS[@]}"; do step_static "$t"; done
    step_selftest
    for t in "${TARGETS[@]}"; do step_table "$t"; done
    for t in "${TARGETS[@]}"; do step_host "$t"; done
fi
if [ $DO_COMPILE -eq 1 ]; then
    for t in "${TARGETS[@]}"; do step_compile "$t"; done
fi

hr
say "===== 门禁汇总 ====="
for s in "${SUMMARY[@]}"; do printf '  %s\n' "$s"; done
hr
if [ "$TOTAL_FAIL" -eq 0 ]; then
    say "结果：全绿（0 FAIL）"
    exit 0
else
    say "结果：红灯（$TOTAL_FAIL 个门禁项 FAIL）—— 日志见 out/*.log"
    exit 1
fi
