#!/usr/bin/env bash
# 变异门禁：对 keymap 副本做 5 处破坏，要求测试变红（B 版自证灵敏度）
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; cd "$HERE"
KM="$HERE/../"; QMK="$(cd "$HERE/../../../../../../.." && pwd)"
CF=(-std=gnu11 -O1 -g -w -Istub -Igen -Itests -DQMK_KEYBOARD_H='"qmk_stub.h"')
mut() { # name, sed-script, file
  local name="$1" script="$2" file="$3" dir="out/mut/$1"
  rm -rf "$dir"; mkdir -p "$dir"; cp -r "$KM"/*.c "$KM"/*.h "$KM"/*.mk "$dir"/ 2>/dev/null
  sed -i "$script" "$dir/$file" || { echo "[SKIP] $name 无法注入"; return 2; }
  cat > "$dir/probe.c" <<P
#include "qmk_stub.h"
#include "$dir/config.h"
#include "$dir/keymap.c"
const uint8_t test_keymap_layer_count = sizeof(keymaps) / sizeof(keymaps[0]);
P
  local extra=(); while IFS= read -r f; do extra+=("$f"); done < <(find "$dir" -maxdepth 1 -name '*.c' ! -name keymap.c ! -name probe.c | sort)
  if ! gcc "${CF[@]}" -I"$dir" -include "$dir/config.h" "$dir/probe.c" ${extra[@]+"${extra[@]}"} \
      stub/qmk_stub.c stub/weak.c stub/host.c tests/test_table.c tests/test_esc_normal.c \
      tests/test_ops_visual.c tests/test_mouse_altfn_led.c tests/test_review.c tests/main.c \
      -o "$dir/host" > "$dir/build.log" 2>&1; then echo "[PASS] $name 编译期被捕获（红）"; return 0; fi
  if timeout 120 "$dir/host" > "$dir/run.log" 2>&1; then echo "[FAIL] $name 未被测试发现（绿灯）"; return 1; fi
  echo "[PASS] $name 测试变红（$(grep -cE '^\[FAIL\]' "$dir/run.log") 条）"; return 0
}
bad=0
mut M1-左键改右键 's/KC_LEFT/KC_RGHT/' keymap.c || bad=$((bad+1))
mut M2-层8-Esc清空 '0,/VIM_ESC,/s//KC_NO,/' keymap.c || bad=$((bad+1))
mut M3-MAX_LAYER改8 's/MAX_LAYER 16/MAX_LAYER 8/' config.h || bad=$((bad+1))
mut M4-DKL改12 's/DYNAMIC_KEYMAP_LAYER_COUNT 8/DYNAMIC_KEYMAP_LAYER_COUNT 12/' config.h || bad=$((bad+1))
mut M6-层9标记码改KC_NO '0,/VIM_PASS,/s//KC_NO,/' keymap.c || bad=$((bad+1))
mut M7-操作符Esc不处理 's/case VIM_ESC:/case KC_CAPS:/' vim_emit.c || bad=$((bad+1))
mut M5-VIA关闭 's/VIA_ENABLE = yes/VIA_ENABLE = no/' rules.mk || bad=$((bad+1))
echo "变异门禁：$((7-bad))/7 处被捕获"; [ $bad -eq 0 ]
