#!/usr/bin/env bash
# 变异门禁（README §5.4 第 7 步）：在实现副本上做 ≥5 处独立破坏，
# 要求每处都被测试捕获（预期规则 ID 必须变红），并记录「破坏点 → 红掉规则」。
#
# 实现原文不动：所有破坏只改 测试/变异/工作/<M>/ 下的副本。
# 记录：测试/变异/变异记录.md
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$(cd "$HERE/.." && pwd)"
KEYMAPS_DIR="$(cd "$TEST_DIR/../.." && pwd)"
IMPL="$KEYMAPS_DIR/vim"
HOST_DIR="$TEST_DIR/主机测试"
WORK="$TEST_DIR/变异/工作"
RECORD="$TEST_DIR/变异/变异记录.md"
mkdir -p "$WORK"

if [ ! -d "$IMPL" ]; then
    echo "错误：找不到被测实现 $IMPL" >&2
    exit 2
fi
ORIG_SUM="$(cd "$IMPL" && sha256sum *.c *.h rules.mk 2>/dev/null | sha256sum | cut -d' ' -f1)"

# 名称|文件|原文|替换|预期红掉的规则 ID（空格分隔）
MUTATIONS=(
"M1|keymap.c|KC_LCTL,    KC_A|KC_CAPS,    KC_A|H-2.1.3-01"
"M2|keymap.c|VIM_TOGGLE|KC_NO|H-2.1.4-02"
"M3|keymap.c|MS_LEFT|MS_RGHT|H-4.2-01"
"M4|keymap.c|KC_LEFT,    KC_DOWN,    KC_UP,      KC_RGHT|KC_RGHT,    KC_DOWN,    KC_UP,      KC_RGHT|H-2.2.1-01"
"M5|keymap.c|KC_D,       VIM_PASS,   KC_G|VIM_PASS,   VIM_PASS,   KC_G|H-2.5.2-01"
"M6-重识别截断|vim_core.c|void vim_reparse(uint8_t layer, uint8_t row, uint8_t col, keyrecord_t *record) {|void vim_reparse(uint8_t layer, uint8_t row, uint8_t col, keyrecord_t *record) { return;|H-2.5.3-03"
"M7-Esc长按判定|vim_core.c|if (esc_grace_at_press && duration < 200) {|if (esc_grace_at_press && duration < 50) {|H-2.1.2-02"
"M8-和弦丢修饰|vim_emit.c|void vim_emit_chord(uint8_t mods, uint16_t kc) {|void vim_emit_chord(uint8_t mods, uint16_t kc) { mods = 0;|H-2.2.1-04"
"M9-鼠标不重识别|vim_mouse.c|vim_mouse_exit(row, col, true, record);|vim_mouse_exit(row, col, false, record);|H-4.4-03"
)

echo "=================================================================="
echo " 变异门禁（≥5 处独立破坏；只改副本，实现原文不动）"
echo "   实现：$IMPL"
echo "   工作目录：$WORK"
echo "=================================================================="

PASS=0
FAIL=0
ROWS=()
RED_TOTAL=0

for entry in "${MUTATIONS[@]}"; do
    IFS='|' read -r name file old new expected <<<"$entry"
    dir="$WORK/$name"
    rm -rf "$dir"
    mkdir -p "$dir"
    cp "$IMPL"/*.c "$IMPL"/*.h "$IMPL"/rules.mk "$dir"/ 2>/dev/null
    python3 - "$dir/$file" "$old" "$new" <<'PYEOF'
import sys
path, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(path, encoding="utf-8").read()
if old not in s:
    print("MUTATION-NOT-FOUND"); sys.exit(3)
open(path, "w", encoding="utf-8").write(s.replace(old, new, 1))
print("MUTATION-APPLIED")
PYEOF
    if [ $? -ne 0 ]; then
        echo "▶ $name：破坏点未找到（实现已变化，需更新脚本）"
        ROWS+=("$name|-|未应用|FAIL")
        FAIL=$((FAIL + 1))
        continue
    fi

    bin="$HOST_DIR/产物/host-tests-$name"
    log="$TEST_DIR/日志/mutation-$name.log"
    if ! make -C "$HOST_DIR" -B "产物/host-tests-$name" KEYMAP_DIR="$dir" KEYBOARD_DIR="$KEYMAPS_DIR/.." >"$log.build" 2>&1; then
        echo "▶ $name：编译失败（破坏点导致编译不过也算被捕获，但记为 BUILD-FAIL）"
        ROWS+=("$name|$file|编译失败|BUILD-FAIL")
        FAIL=$((FAIL + 1))
        continue
    fi

    "$bin" >"$log" 2>&1
    reds=$(grep -E '^\[FAIL' "$log" | awk '{print $3}' | tr '\n' ' ')
    RED_TOTAL=$((RED_TOTAL + $(echo "$reds" | wc -w)))
    hit=1
    for want in $expected; do
        case " $reds " in
            *" $want "*) ;;
            *) hit=0 ;;
        esac
    done
    if [ "$hit" = "1" ]; then
        echo "▶ $name：命中预期（$expected） 红=${reds:-无}"
        ROWS+=("$name|$file|命中 $expected|PASS")
        PASS=$((PASS + 1))
    else
        echo "▶ $name：未命中预期（期望 $expected） 红=${reds:-无}"
        ROWS+=("$name|$file|未命中（期望 $expected）|FAIL")
        FAIL=$((FAIL + 1))
    fi
done

NEW_SUM="$(cd "$IMPL" && sha256sum *.c *.h rules.mk 2>/dev/null | sha256sum | cut -d' ' -f1)"

{
    echo "# 变异门禁记录（自动生成）"
    echo
    echo "- 时间：$(date '+%F %T %Z')"
    echo "- 被测实现：\`$IMPL\`（副本破坏，原文未改；破坏前后哈希一致=$([ "$ORIG_SUM" = "$NEW_SUM" ] && echo 是 || echo 否)）"
    echo "- 破坏处数：${#MUTATIONS[@]}；命中：$PASS；未命中/失败：$FAIL；累计红掉用例：$RED_TOTAL"
    echo
    echo "| 破坏点 | 文件 | 结果 | 判定 |"
    echo "|---|---|---|---|"
    for row in "${ROWS[@]}"; do
        IFS='|' read -r a b c d <<<"$row"
        echo "| $a | $b | $c | $d |"
    done
    echo
    echo "> 明细日志：\`测试/日志/mutation-*.log\`；工作副本：\`测试/变异/工作/\`（持久目录）。"
} >"$RECORD"

echo "------------------------------------------------------------------"
echo "变异门禁：命中 $PASS / ${#MUTATIONS[@]}，失败 $FAIL；累计红掉用例 $RED_TOTAL"
echo "实现原文未改：$([ "$ORIG_SUM" = "$NEW_SUM" ] && echo 是 || echo 否)"
echo "记录：$RECORD"
[ "$FAIL" = "0" ]
