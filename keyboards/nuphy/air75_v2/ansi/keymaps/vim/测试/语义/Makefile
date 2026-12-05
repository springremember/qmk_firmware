# 宿主语义回放（P0-1）
#
#   make semantic      编译追踪器 + 在 Chromium 中重放并断言宿主文本/选区
#   make trace         只编译追踪器
#   make list          列出场景
#   make clean
#
# 依赖：
#   - gcc（同 A 版主机测试）
#   - Node + Playwright（优先 require("playwright")，否则用 DSH profile 内的模块）
#   - 本机 Chromium / Google Chrome
#
# 输出全部写在本目录 out/（持久目录，不使用 /tmp）。

HERE         := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
KEYMAP_DIR   ?= $(abspath $(HERE)/../..)
KEYBOARD_DIR ?= $(abspath $(KEYMAP_DIR)/../..)
HARNESS_DIR  := $(abspath $(HERE)/../主机测试)
OUT          := $(HERE)/out

CC       ?= gcc
CFLAGS   ?= -std=gnu99 -O1 -g -Wall -Wextra \
            -Wno-unused-parameter -Wno-sign-compare -Wno-unused-function \
            -Wno-unknown-pragmas -Wno-missing-field-initializers
INCLUDES := -I$(HARNESS_DIR)/harness -I$(HARNESS_DIR)/stub -I$(HARNESS_DIR)/cases \
            -I$(KEYMAP_DIR) -I$(KEYBOARD_DIR)
DEFS     := -DQMK_KEYBOARD_H='"ansi.h"'

CONFIG_H := $(wildcard $(KEYMAP_DIR)/config.h)
ifneq ($(CONFIG_H),)
DEFS += -include $(CONFIG_H)
endif

IMPL_SRC := $(wildcard $(KEYMAP_DIR)/*.c)
TRACE_BIN := $(OUT)/trace_runner
TRACE_SRC := trace_runner.c $(HARNESS_DIR)/harness/harness.c

.PHONY: semantic trace list clean

semantic: $(TRACE_BIN)
	@mkdir -p $(OUT)
	@node run.js

trace: $(TRACE_BIN)

$(OUT):
	@mkdir -p $(OUT)

$(TRACE_BIN): $(TRACE_SRC) $(IMPL_SRC) | $(OUT)
	@echo "== 编译宿主语义追踪器：$(words $(IMPL_SRC)) 个实现源文件 =="
	$(CC) $(CFLAGS) $(INCLUDES) $(DEFS) $(TRACE_SRC) $(IMPL_SRC) -o $@

list: $(TRACE_BIN)
	@$(TRACE_BIN) --list

clean:
	@rm -rf $(OUT)
