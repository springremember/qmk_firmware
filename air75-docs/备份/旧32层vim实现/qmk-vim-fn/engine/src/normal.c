/* feed.c — NORMAL-mode parser (all states in one place for now). */
#include "engine_internal.h"

void do_single(kv_token_t t, kv_keycode_t kc) {
    (void)kc;
    switch (t) {
        case T_X:      kv_emit_delete_char();    break;
        case T_XUP:    kv_emit_backspace_char(); break;
        case T_s:      kv_emit_substitute();     s_mode = KV_MODE_INSERT; break;
        case T_C_BIG:  kv_emit_change_to_eol();  s_mode = KV_MODE_INSERT; break;
        case T_D_BIG:  kv_emit_delete_to_eol();  break;
        case T_Y_BIG:  kv_emit_line_op(KV_Y, 1); break;  /* 真实 Vim 的 Y ≡ yy（行级） */
        case T_P:      kv_emit_paste(false);     break;
        case T_PUP:    kv_emit_paste(true);      break;
        case T_JOIN:   kv_emit_join();           break;
        case T_UNDO:   kv_emit_undo();           break;
        default: break;
    }
}

/* Single entry point for `v`/`V` (from ST_IDLE and from a pending count).
 * The host owns the selection: v selects the character under the cursor,
 * V selects the whole line.  Without this the following d/c/y would act on
 * an empty selection.
 *
 * Review E1 / audit P0-4: entering Visual must ALWAYS reset the offset model
 * first (a previous VLINE session can leave s_vl_off/s_vl_up behind; the next
 * `V k` then emits a re-anchor sequence instead of a simple one-line
 * extension).  The character model is re-seeded afterwards through
 * kv_visual_enter_state().  Keeping one helper stops the two entries from
 * drifting apart: the count path used to miss the reset, so `2V` inherited the
 * old VLINE anchor and the first j/k selected — and a following line-op deleted
 * — the wrong lines. */
static void enter_visual(kv_keycode_t kc) {
    kv_visual_reset_state();
    if (kc == KV_C_V) {
        kv_emit_tap(KV_HOME);
        kv_emit_tap(KV_LSFT_KC(KV_END));
        s_mode = KV_MODE_VISUAL_LINE;
    } else {
        kv_emit_tap(KV_LSFT_KC(KV_RGHT));
        s_mode = KV_MODE_VISUAL;
        kv_visual_enter_state();
    }
}

kv_feed_t feed_normal(kv_keycode_t kc) {
    kv_token_t t = (s_state == ST_CNT || s_state == ST_OPCNT || s_state == ST_ANGCnt)
                       ? kv_classify_digit(kc)
                       : kv_classify(kc);

    if (KV_BASIC(kc) == KV_ESC) {
        if (s_state != ST_IDLE) { reset_pending(); return R_CONSUMED; }
        return R_PASSTHROUGH; /* real Esc handled by the caller */
    }

    /* 真实 Vim：`.` 不是合法的 motion/文本对象 ⇒ 待决的操作符/前缀被**中止**，且这个 `.`
     * 被**丢弃**（不重复上一次修改）。若走 §4.5 的严格清空→在 IDLE 重新识别，`. ` 会被当成
     * 重复命令执行；D25 让插入类也能回放后，这会把缓冲区改坏（实测 `iAB<Esc>d.`：引擎
     * `AABB…`、Vim `AB…`；`y./g./>./<./Z./c./2d./d2.` 同类共 9 例）。
     * 纯计数态（ST_CNT）除外：`2.` 是合法的「带计数的重复」，必须继续走重新识别。 */
    /* 用 kv_classify（**不**经计数态的 digit 覆盖）判「是不是 `.`」：`>` 在 QMK 里是
     * Shift+`.`，KV_BASIC 会把它也认成 KV_DOT，用 KV_BASIC 会误伤 `>>`（实测）。 */
    if (kv_classify(kc) == T_REPEAT && s_state != ST_IDLE && s_state != ST_CNT) {
        reset_pending();
        return R_CONSUMED;
    }

    switch (s_state) {
        case ST_IDLE:
            switch (t) {
                case T_COUNT:  s_state = ST_CNT; s_ctx.count = digit_of(kc); return R_CONSUMED;
                case T_OP:     s_state = ST_OP;  s_ctx.op = kc; s_ctx.has_op = true; return R_CONSUMED;
                case T_INDENT: s_state = ST_ANG; s_ctx.ang = kc; s_ctx.has_ang = true; return R_CONSUMED;
                case T_g_LOWER: s_state = ST_GP; return R_CONSUMED;
                case T_Z_BIG:  s_state = ST_ZP; return R_CONSUMED;
                case T_MOTION: case T_ZERO: case T_CARET: case T_DOLLAR:
                    kv_emit_motion_mods(motion_of(kc), 1, KV_MODS(kc)); return R_CONSUMED;
                case T_G_BIG:  kv_emit_motion(M_G_BIG, 1); return R_CONSUMED;
                case T_S_BIG:  kv_emit_line_op(KV_C, 1); s_mode = KV_MODE_INSERT; return R_CONSUMED;
                case T_INSERT: kv_emit_enter_insert(kc); s_mode = KV_MODE_INSERT; s_ins_count = 1; return R_CONSUMED;
                case T_VISUAL:
                    enter_visual(kc);
                    return R_CONSUMED;
                case T_X: case T_XUP: case T_s: case T_C_BIG: case T_D_BIG:
                case T_Y_BIG: case T_P: case T_PUP: case T_JOIN: case T_UNDO:
                    do_single(t, kc); return R_CONSUMED;
                case T_REPEAT:
                    rec_replay(); return R_CONSUMED;
                default:
                    return R_PASSTHROUGH; /* not a vim keycode */
            }

        case ST_CNT: {
            int n = kv_ctx_n(&s_ctx);
            int i;
            switch (t) {
                case T_DIGIT:
                    /* README §3.2 / §3.3.7: counts are a SINGLE digit, and a
                     * later digit replaces the earlier one (3 then 5 then j
                     * moves 5, not 35). */
                    s_ctx.count = digit_of(kc);
                    return R_CONSUMED;
                case T_OP:     s_state = ST_OP; s_ctx.op = kc; s_ctx.has_op = true; return R_CONSUMED;
                case T_INDENT: s_state = ST_ANG; s_ctx.ang = kc; s_ctx.has_ang = true; return R_CONSUMED;
                case T_MOTION: case T_ZERO: case T_CARET: case T_DOLLAR:
                    kv_emit_motion_mods(motion_of(kc), n, KV_MODS(kc));
                    reset_pending(); return R_CONSUMED;
                case T_G_BIG:  kv_emit_motion(M_G_BIG, 1); reset_pending(); return R_CONSUMED;
                case T_g_LOWER: s_state = ST_GP; return R_CONSUMED;
                case T_Z_BIG:  s_state = ST_ZP; return R_CONSUMED;
                /* 先清 ctx 再回放：否则刚吃的计数会漏进被回放的命令（`3.` 会变成回放 `3dw`） */
                case T_REPEAT: reset_pending(); rec_replay_n(n); return R_CONSUMED; /* N. = 重复 N 次 */
                /* 计数作用于单键编辑命令（真实 Vim：3x 删 3 字符、3p 粘 3 次、3J 连 3 行…）。
                 * x/X/s 用**一次**选中 N 字符的版本：寄存器拿到全部 N 个（审查 P0-6），
                 * 键码 N+1 而非 3N（`99X` = 297 键会撑爆 256 格队列 = 静默丢键，审查 P0-1）。
                 * p/P 只定位一次再 Ctrl+V×N（逐个定位会把副本交错插入，审查 P0-5）。 */
                case T_X:     kv_emit_delete_char_n(n);    reset_pending(); return R_CONSUMED;
                case T_XUP:   kv_emit_backspace_char_n(n); reset_pending(); return R_CONSUMED;
                case T_s:     kv_emit_substitute_n(n);     s_mode = KV_MODE_INSERT; reset_pending(); return R_CONSUMED;
                case T_P:     kv_emit_paste_n(false, n);   reset_pending(); return R_CONSUMED;
                case T_PUP:   kv_emit_paste_n(true, n);    reset_pending(); return R_CONSUMED;
                case T_JOIN:  kv_emit_join_n(n);           reset_pending(); return R_CONSUMED; /* NJ 连 N-1 次 */
                case T_UNDO: { /* 每次 1 键；按剩余预算截断（design §4.4） */
                    n = kv_emit_clamp_n(n, 0, 1);
                    for (i = 0; i < n; i++) kv_emit_undo();
                    reset_pending(); return R_CONSUMED;
                }
                case T_D_BIG: kv_emit_delete_to_eol_n(n);                       reset_pending(); return R_CONSUMED;
                case T_C_BIG: kv_emit_change_to_eol_n(n); s_mode = KV_MODE_INSERT; reset_pending(); return R_CONSUMED;
                case T_Y_BIG: kv_emit_line_op(KV_Y, n);                         reset_pending(); return R_CONSUMED; /* Y ≡ yy */
                case T_S_BIG:  kv_emit_line_op(KV_C, n); s_mode = KV_MODE_INSERT; reset_pending(); return R_CONSUMED;
                /* P2-3/D28（design §4.16）：插入入口的计数 N ⇒ 键入文本重复 N 次。 */
                case T_INSERT: kv_emit_enter_insert(kc); s_mode = KV_MODE_INSERT; s_ins_count = n; reset_pending(); return R_CONSUMED;
                case T_VISUAL:
                    /* P0-4: the count path shares the single entry so it
                     * can never again miss the offset-model reset. */
                    enter_visual(kc);
                    reset_pending();
                    return R_CONSUMED;
                default: /* drop count, re-identify */
                    reset_pending();
                    return R_REIDENTIFY;
            }
        }

        case ST_OP: {
            int n = kv_ctx_n(&s_ctx);
            switch (t) {
                case T_OP:
                    if (kc == s_ctx.op) {
                        kv_emit_line_op(s_ctx.op, n);
                        if (s_ctx.op == KV_C) s_mode = KV_MODE_INSERT;
                        reset_pending();
                        return R_CONSUMED;
                    }
                    reset_pending();
                    return R_REIDENTIFY; /* operator mismatch: d y is not dy */
                case T_MOTION: case T_CARET: case T_DOLLAR:
                    kv_emit_op_motion(s_ctx.op, motion_of(kc), n);
                    if (s_ctx.op == KV_C) s_mode = KV_MODE_INSERT;
                    reset_pending(); return R_CONSUMED;
                case T_ZERO: /* d0: drop count */
                    kv_emit_op_motion(s_ctx.op, M_ZERO, 1);
                    if (s_ctx.op == KV_C) s_mode = KV_MODE_INSERT;
                    reset_pending(); return R_CONSUMED;
                case T_G_BIG:
                    kv_emit_op_motion(s_ctx.op, M_G_BIG, 1);
                    if (s_ctx.op == KV_C) s_mode = KV_MODE_INSERT;
                    reset_pending(); return R_CONSUMED;
                case T_g_LOWER: s_state = ST_GP; return R_CONSUMED;
                case T_COUNT:
                    /* README §2.10a / §3.3.7: a digit after the operator is
                     * NOT a target.  Cancel the operator and re-identify the
                     * digit in NORMAL, where it starts a fresh single-digit
                     * count: `d3j` == `3j` (never `dj`); `2d3w` == `3w` (the
                     * old prefix count is discarded, not multiplied). */
                    reset_pending();
                    return R_REIDENTIFY;
                default:
                    reset_pending();
                    return R_REIDENTIFY;
            }
        }

        case ST_OPCNT: {
            const int n = kv_ctx_n(&s_ctx);
            switch (t) {
                case T_DIGIT:
                    /* operator-side digits are swallowed (README §2.10a) */
                    return R_CONSUMED;
                case T_MOTION: case T_CARET: case T_DOLLAR:
                    kv_emit_op_motion(s_ctx.op, motion_of(kc), n);
                    if (s_ctx.op == KV_C) s_mode = KV_MODE_INSERT;
                    reset_pending(); return R_CONSUMED;
                case T_ZERO:
                    /* d0 is target 0 (handled in ST_OP); this state is only
                     * reachable from a swallowed digit, so stay swallowed. */
                    return R_CONSUMED;
                case T_G_BIG:
                    kv_emit_op_motion(s_ctx.op, M_G_BIG, 1);
                    if (s_ctx.op == KV_C) s_mode = KV_MODE_INSERT;
                    reset_pending(); return R_CONSUMED;
                case T_g_LOWER: s_state = ST_GP; return R_CONSUMED;
                default:
                    reset_pending();
                    return R_REIDENTIFY;
            }
        }

        case ST_ANG: {
            int n = kv_ctx_n(&s_ctx);
            switch (t) {
                case T_INDENT:
                    if (kc == s_ctx.ang) { kv_emit_indent_line(s_ctx.ang, n); reset_pending(); return R_CONSUMED; }
                    reset_pending();
                    return R_REIDENTIFY; /* > < is not >> */
                case T_MOTION: case T_CARET: case T_DOLLAR:
                    kv_emit_indent_motion(s_ctx.ang, motion_of(kc), n); reset_pending(); return R_CONSUMED;
                case T_ZERO: /* >0: drop count */
                    kv_emit_indent_motion(s_ctx.ang, M_ZERO, 1); reset_pending(); return R_CONSUMED;
                case T_G_BIG:  kv_emit_indent_motion(s_ctx.ang, M_G_BIG, 1); reset_pending(); return R_CONSUMED;
                case T_g_LOWER: s_state = ST_GP; return R_CONSUMED;
                case T_COUNT:
                    /* README §3.3.7: counts are only allowed before the
                     * indent operator (3>>).  A digit after `>`/`<` cancels
                     * it and starts a fresh NORMAL count: `>3j` == `3j`. */
                    reset_pending();
                    return R_REIDENTIFY;
                default:
                    reset_pending();
                    return R_REIDENTIFY;
            }
        }

        case ST_ANGCnt: {
            const int n = kv_ctx_n(&s_ctx);
            switch (t) {
                case T_DIGIT:
                    return R_CONSUMED;
                case T_MOTION: case T_CARET: case T_DOLLAR:
                    kv_emit_indent_motion(s_ctx.ang, motion_of(kc), n);
                    reset_pending(); return R_CONSUMED;
                case T_ZERO:
                    return R_CONSUMED;
                case T_G_BIG:  kv_emit_indent_motion(s_ctx.ang, M_G_BIG, 1); reset_pending(); return R_CONSUMED;
                case T_g_LOWER: s_state = ST_GP; return R_CONSUMED;
                default:
                    reset_pending();
                    return R_REIDENTIFY;
            }
        }

        case ST_GP:
            if (t == T_g_LOWER) {
                if (s_ctx.has_op) {
                    kv_emit_op_motion(s_ctx.op, M_GG, 1);
                    if (s_ctx.op == KV_C) s_mode = KV_MODE_INSERT;
                } else if (s_ctx.has_ang) {
                    kv_emit_indent_motion(s_ctx.ang, M_GG, 1);
                } else {
                    kv_emit_motion(M_GG, 1);
                }
                reset_pending();
                return R_CONSUMED;
            }
            reset_pending();
            return R_REIDENTIFY;

        case ST_ZP:
            if (t == T_Z_BIG) { kv_emit_save(); reset_pending(); return R_CONSUMED; }
            reset_pending();
            return R_REIDENTIFY;

        default:
            reset_pending();
            return R_REIDENTIFY;
    }
}
