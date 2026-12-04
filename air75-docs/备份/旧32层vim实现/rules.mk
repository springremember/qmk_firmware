# 8 层方案（README §2.0.0）：VIA 管 0-7（动态键图），vim 层 8-15 静态隔离。
# 注意：VIA 与 LAYER_STATE_32BIT 冲突（dynamic_keymap 强制 16 位），
# 必须先完成阶段 2（keymap.c 改成 8 层、LAYER_STATE_16BIT）再启用 VIA。
VIA_ENABLE = yes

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
