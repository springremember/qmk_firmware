# qmk-vim-alt / NuPhy Air75 V2 / A 版实现（vim-a）
#
# VIA 可编辑 0-7 层（DYNAMIC_KEYMAP_LAYER_COUNT=8 在 config.h 中定义）；
# 8-15 层是静态 keymap，运行期由 QMK 核心补丁 61df67af 回落读取。
VIA_ENABLE = yes

# 实现文件：Vim 引擎（状态机 / 发键 / 修饰影子 / 消费栈 / 灯光状态）。
SRC += vim_engine.c

# 原厂 Fn / 侧灯 / 无线相关源码由键盘级 rules.mk 引入（side.c rf.c sleep.c 等），
# 这里不复制、不修改原厂驱动。
