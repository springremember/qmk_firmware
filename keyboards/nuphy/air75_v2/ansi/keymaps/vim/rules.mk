# 32 层静态键图（README §2.0.0）：config.h 定义 LAYER_STATE_32BIT。
# 动态键图/VIA 与 32 层冲突（EEPROM 只有 4 KB，32 层需 6528 B），
# 因此 vim 固件放弃 VIA；原厂 via keymap 另编一版。
VIA_ENABLE = no

# --- qmk-vim-fn ---
SRC += qmk-vim-fn/engine/src/common.c
SRC += qmk-vim-fn/engine/src/classify.c
SRC += qmk-vim-fn/engine/src/ctx.c
SRC += qmk-vim-fn/engine/src/emit.c
SRC += qmk-vim-fn/engine/src/command.c
SRC += qmk-vim-fn/engine/src/engine.c
SRC += qmk-vim-fn/engine/src/normal.c
SRC += qmk-vim-fn/engine/src/rec.c
SRC += qmk-vim-fn/engine/src/visual.c
SRC += qmk-vim-fn/qmk/vim_glue.c
SRC += qmk-vim-fn/qmk/vim_keymap_common.c
SRC += vim_normalizer.c
