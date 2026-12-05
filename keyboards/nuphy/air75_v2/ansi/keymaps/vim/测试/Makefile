# A 版测试总入口（等价 run-all.sh）
#
#   make all            README §5.2 规定的六件套：static / host / compile / selftest / device / coverage
#   make all-matrix     all + 组合矩阵基线（X-16）
#   make all-mutation   all + 变异门禁（≥5 处破坏→测试变红）
#   make all-full       all + matrix + mutation（最全）
#   make structure      P0 结构门禁：snapshot + expectation + semantic
#
#   单步：selftest / static / host / compile / device / coverage / matrix / mutation
#         snapshot / snapshot-create / expectation / semantic
#
# 变量：KEYMAP_NAME=vim（默认） / KEYMAP_NAME=vim-a 等

KEYMAP_NAME ?= vim
KEYMAP_DIR  ?= $(abspath $(CURDIR)/../../$(KEYMAP_NAME))
PYTHON      ?= python3

.PHONY: all all-matrix all-mutation all-full selftest static host compile device coverage matrix mutation list clean \
        snapshot snapshot-create expectation semantic structure

# README §5.2：make all 的子目标是 static / host / compile / selftest / device / coverage
all: selftest static host compile device coverage

all-matrix: all matrix
all-mutation: all mutation
all-full: all matrix mutation

selftest:
	$(MAKE) -C 主机测试 selftest

static:
	$(PYTHON) 静态检查/static_check.py --keymap-dir "$(KEYMAP_DIR)"

host:
	$(MAKE) -C 主机测试 host KEYMAP_DIR="$(KEYMAP_DIR)"

compile:
	./编译门禁/compile_gate.sh --keymap "$(KEYMAP_NAME)"

# 真机 V01-V20：只生成 UNVERIFIED 清单（不得当 PASS）
device:
	./门禁/真机清单.sh

# 主机测试覆盖率：gcc --coverage + gcov
coverage:
	./门禁/覆盖率.sh --keymap "$(KEYMAP_NAME)"

# 组合矩阵基线（X-16）：对基线无 NEW-FAIL
matrix:
	$(MAKE) -C 主机测试 matrix KEYMAP_DIR="$(KEYMAP_DIR)"

# 变异门禁：实现副本上 9 处破坏，要求全部被测试捕获
mutation:
	./门禁/变异测试.sh

list:
	$(MAKE) -C 主机测试 list KEYMAP_DIR="$(KEYMAP_DIR)"

clean:
	$(MAKE) -C 主机测试 clean
	rm -rf 覆盖率/gcov-work
	$(MAKE) -C 语义 clean

# ---- P0 结构门禁（2026-12-05） -------------------------------------------
# 评审快照：冻结实现源码 + 交付 bin；评审期间实现漂移则报告失效。
snapshot:
	$(PYTHON) 门禁/snapshot_guard.py --check

snapshot-create:
	$(PYTHON) 门禁/snapshot_guard.py --create

# 测试期望变更闸：改既有用例期望必须带 测试/门禁/审批/*.json。
expectation:
	$(PYTHON) 门禁/expectation_guard.py

# 宿主语义回放：真实固件帧 → Chromium 文本/选区断言。
semantic:
	$(MAKE) -C 语义 semantic

# 一条命令跑完三道 P0 闸；semantic 在 HEAD 上预期为红（见 语义/基线-HEAD.md）。
structure: snapshot expectation semantic

# 守卫自测：3dl 式“放宽断言转绿”必须被拒（期望退出 1）。
guard-selftest:
	@if $(PYTHON) 门禁/expectation_guard.py --diff 门禁/自测/3dl-relax.patch; then \
		echo "FAIL: expectation_guard 没有拦住 3dl 式放宽"; exit 1; \
	else \
		echo "PASS: expectation_guard 已拦住 3dl 式放宽"; \
	fi
