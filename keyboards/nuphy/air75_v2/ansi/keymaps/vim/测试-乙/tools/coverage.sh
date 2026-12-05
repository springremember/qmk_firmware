#!/usr/bin/env bash
# coverage 子目标：gcc --coverage 构建 host 套件并出 gcov 报告
set -u
cd "$(dirname "$0")/.."
KM="$(cd .. && pwd)"
mkdir -p out/cov && rm -rf out/cov/*
CF=(-std=gnu11 -O0 -g --coverage -w -Istub -Igen -Itests -I"$KM" -include "$KM/config.h" -DQMK_KEYBOARD_H='"qmk_stub.h"')
cat > out/cov/probe.c <<P
#include "qmk_stub.h"
#include "$KM/config.h"
#include "$KM/keymap.c"
const uint8_t test_keymap_layer_count = sizeof(keymaps) / sizeof(keymaps[0]);
P
extra=(); while IFS= read -r f; do extra+=("$f"); done < <(find "$KM" -maxdepth 1 -name '*.c' ! -name keymap.c | sort)
gcc "${CF[@]}" -no-pie out/cov/probe.c ${extra[@]+"${extra[@]}"} stub/qmk_stub.c stub/weak.c stub/host.c \
  tests/test_table.c tests/test_esc_normal.c tests/test_ops_visual.c tests/test_mouse_altfn_led.c tests/test_review.c tests/main.c \
  -o out/cov/host-cov 2> out/cov/build.log || { echo "[FAIL] coverage 构建失败"; tail -5 out/cov/build.log; exit 1; }
(cd out/cov && ./host-cov >/dev/null 2>&1 || true)
echo "== gcov 覆盖率（keymap 源文件）=="
( cd out/cov && gcov -o . "$KM"/keymap.c "$KM"/vim_*.c 2>/dev/null | grep -A2 "File '" | head -40;
  ls *.gcov 2>/dev/null | head )
echo "报告文件：out/cov/*.gcov"
