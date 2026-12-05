# qmk-vim-alt / NuPhy Air75 V2
# VIA 只编辑 0-7 层（层 8-15 为静态 Vim 层，见 config.h）
VIA_ENABLE = yes

# Vim 实现（键码/状态机/发键/修饰影子/消费栈/同 scan/鼠标/灯光）
SRC += vim_core.c \
       vim_emit.c \
       vim_mouse.c \
       vim_lights.c \
       vim_platform.c
