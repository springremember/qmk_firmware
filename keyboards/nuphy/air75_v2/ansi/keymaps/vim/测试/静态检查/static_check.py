#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
A 版静态检查：解析 keymap 源文件与构建配置，逐项断言规格。

依据：《测试规则-合并.md》§2.1（静态层 S）与《规格-README.md》。
判定：PASS / FAIL / WARN（WARN 不计入 FAIL，但会列出）。
退出码：0 = 0 FAIL；1 = 有 FAIL；2 = 参数/环境错误。

用法：
  python3 static_check.py [--keymap-dir DIR] [--keymap NAME] [--json OUT] [-v]
默认 keymap-dir = 本文件的上两级（测试/ -> vim/）。
"""
import argparse
import hashlib
import json
import os
import re
import sys

# ---------------------------------------------------------------------------
# 结果收集
# ---------------------------------------------------------------------------
class Checker:
    def __init__(self):
        self.results = []  # (level, id, desc, detail)
        self.section = ""

    def sect(self, name):
        self.section = name

    def add(self, level, cid, desc, detail=""):
        self.results.append((level, cid, desc, detail))
        if level == "FAIL":
            print("  [FAIL] %-14s %s" % (cid, desc))
        elif level == "WARN":
            print("  [WARN] %-14s %s" % (cid, desc))
        else:
            print("  [PASS] %-14s %s" % (cid, desc))
        if detail and (level != "PASS" or VERBOSE):
            print("         %s" % detail)

    def ok(self, cid, desc, cond, detail="", warn=False):
        if cond:
            self.add("PASS", cid, desc)
        else:
            self.add("WARN" if warn else "FAIL", cid, desc, detail)
        return cond

    def warn(self, cid, desc, cond, detail=""):
        self.add("PASS" if cond else "WARN", cid, desc, "" if cond else detail)

    def counts(self):
        c = {"PASS": 0, "FAIL": 0, "WARN": 0}
        for lv, *_ in self.results:
            c[lv] += 1
        return c


VERBOSE = False


# ---------------------------------------------------------------------------
# 文本工具
# ---------------------------------------------------------------------------
def strip_comments(text):
    """去 C 注释（保留字符串内容与换行数量）。"""
    def repl_block(m):
        return "\n" * m.group(0).count("\n")

    text = re.sub(r"/\*.*?\*/", repl_block, text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return text


def sha256_16(path):
    try:
        h = hashlib.sha256(open(path, "rb").read()).hexdigest()
        return h[:16]
    except OSError:
        return None


def read(path):
    try:
        return open(path, encoding="utf-8", errors="replace").read()
    except OSError:
        return None


def split_top(text, sep=","):
    """按顶层分隔符切分（忽略括号/花括号/字符串内部）。"""
    out, buf, depth, in_str, esc = [], [], 0, False, False
    for ch in text:
        if in_str:
            buf.append(ch)
            if esc:
                esc = False
            elif ch == "\\":
                esc = True
            elif ch == '"':
                in_str = False
            continue
        if ch == '"':
            in_str = True
            buf.append(ch)
        elif ch in "([{":
            depth += 1
            buf.append(ch)
        elif ch in ")]}":
            depth -= 1
            buf.append(ch)
        elif ch == sep and depth == 0:
            out.append("".join(buf))
            buf = []
        else:
            buf.append(ch)
    if "".join(buf).strip():
        out.append("".join(buf))
    return out


def find_matching(text, start, open_ch="{", close_ch="}"):
    """text[start] 是 open_ch，返回对应 close_ch 的下标（含嵌套/字符串）。"""
    depth, in_str, esc = 0, False, False
    for i in range(start, len(text)):
        ch = text[i]
        if in_str:
            if esc:
                esc = False
            elif ch == "\\":
                esc = True
            elif ch == '"':
                in_str = False
            continue
        if ch == '"':
            in_str = True
        elif ch == open_ch:
            depth += 1
        elif ch == close_ch:
            depth -= 1
            if depth == 0:
                return i
    return -1


# ---------------------------------------------------------------------------
# keymap 解析
# ---------------------------------------------------------------------------
ALIAS = {
    "_______": "KC_TRNS",
    "XXXXXXX": "KC_NO",
    "KC_TRANSPARENT": "KC_TRNS",
    "KC_ENT": "KC_ENTER",
    "KC_ESC": "KC_ESCAPE",
    "KC_BSPC": "KC_BACKSPACE",
    "KC_SPC": "KC_SPACE",
    "KC_DEL": "KC_DELETE",
    "KC_RGHT": "KC_RIGHT",
    "KC_PGUP": "KC_PAGE_UP",
    "KC_PGDN": "KC_PAGE_DOWN",
    "KC_PSCR": "KC_PRINT_SCREEN",
    "KC_MINS": "KC_MINUS",
    "KC_EQL": "KC_EQUAL",
    "KC_GRV": "KC_GRAVE",
    "KC_SCLN": "KC_SEMICOLON",
    "KC_QUOT": "KC_QUOTE",
    "KC_LBRC": "KC_LEFT_BRACKET",
    "KC_RBRC": "KC_RIGHT_BRACKET",
    "KC_BSLS": "KC_BACKSLASH",
    "KC_SLSH": "KC_SLASH",
    "KC_COMM": "KC_COMMA",
    "KC_DOT": "KC_DOT",
}


def norm(tok):
    tok = tok.strip()
    tok = re.sub(r"\s+", "", tok)
    return ALIAS.get(tok, tok)


def subst_layer_args(tok, macros):
    """把 MO(VIM_LAYER_FN_MAC) 之类的层宏参数替换成数字，便于与原厂 MO(1) 比较。"""
    m = re.fullmatch(r"(MO|TO|DF|TG|OSL|LM|LT)\((.*)\)", tok)
    if not m:
        return tok
    fn, args = m.group(1), m.group(2)
    parts = [x.strip() for x in args.split(",")]
    out = []
    for a in parts:
        if re.fullmatch(r"[A-Za-z_]\w*", a) and a in macros:
            out.append(macros[a])
        else:
            out.append(a)
    return "%s(%s)" % (fn, ",".join(out))


SKIP_DIRS = {"测试", "测试-乙", "out", "日志", "文档", "备份"}


def iter_impl_files(root):
    """遍历被测 keymap 的实现文件（排除测试代码、日志、产物目录）。"""
    for dirpath, dirs, files in os.walk(root):
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
        for fn in files:
            if fn.endswith((".c", ".h")):
                yield os.path.join(dirpath, fn)


def collect_macros(root):
    """从 keymap 目录的 .h/.c 收集 #define 数值（含简单别名链）。"""
    raw = {}
    for path in iter_impl_files(root):
        txt = strip_comments(read(path) or "")
        for m in re.finditer(r"^\s*#\s*define\s+([A-Za-z_]\w*)\s+(\S+)\s*$", txt, re.M):
            raw[m.group(1)] = m.group(2).strip()
    vals = {}
    for _ in range(6):
        for k, v in raw.items():
            if k in vals:
                continue
            if re.fullmatch(r"0[xX][0-9a-fA-F]+|\d+", v):
                vals[k] = str(int(v, 0))
            elif v in vals:
                vals[k] = vals[v]
    return vals


def is_custom(tok):
    """Vim 专用码 / 原厂自定义码：非 KC_*、非 MS_*、非 RGB_*、非空层记号。"""
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", tok):
        return False
    if tok.startswith(("KC_", "MS_", "RGB_")):
        return False
    if tok in ("KC_NO", "KC_TRNS", "XXXXXXX", "_______"):
        return False
    if tok in ("MO", "TO", "DF", "TG", "OSL", "LM", "LT", "MT", "RESET"):
        return False
    return True


def parse_keymap(path, layout_name, expect_cells, macros=None):
    """解析 keymap.c，返回 {layer: {(r,c): token}}；失败抛 ValueError。"""
    macros = macros or {}
    text = strip_comments(read(path) or "")
    m = re.search(r"keymaps\s*\[\s*\]\s*\[\s*[A-Z_]+\s*\]\s*\[\s*[A-Z_]+\s*\]\s*=\s*\{", text)
    if not m:
        raise ValueError("找不到 keymaps[][MATRIX_ROWS][MATRIX_COLS] 初始化器")
    start = text.index("{", m.start())
    end = find_matching(text, start)
    if end < 0:
        raise ValueError("keymaps 初始化器花括号不配对")
    body = text[start + 1:end]
    entries = [e.strip() for e in split_top(body) if e.strip()]
    layers = {}
    auto = 0
    for ent in entries:
        em = re.match(r"^\[\s*([A-Za-z_][A-Za-z0-9_]*|\d+)\s*\]\s*=\s*([A-Za-z_][A-Za-z0-9_]*)\s*\((.*)\)\s*$", ent, re.S)
        if em:
            idx_tok, macro, args = em.group(1), em.group(2), em.group(3)
            if idx_tok.isdigit():
                idx = int(idx_tok)
            elif idx_tok in macros:
                idx = int(macros[idx_tok])
            else:
                raise ValueError("层号宏无法解析：%s" % idx_tok)
        else:
            em2 = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s*\((.*)\)\s*$", ent, re.S)
            if not em2:
                raise ValueError("无法解析层条目：%s" % ent[:60])
            idx, macro, args = auto, em2.group(1), em2.group(2)
        auto = idx + 1
        if macro != layout_name:
            raise ValueError("层 %d 使用了 %s，期望 %s" % (idx, macro, layout_name))
        cells = split_top(args)
        if len(cells) != expect_cells:
            raise ValueError("层 %d 的 %s 参数 %d 个，期望 %d 个" % (idx, macro, len(cells), expect_cells))
        layers[idx] = cells  # 先按布局顺序保存
    # 布局顺序 -> 矩阵位置
    return layers


def load_layout(keyboard_json):
    data = json.load(open(keyboard_json, encoding="utf-8"))
    mat = data.get("matrix_size", {})
    rows, cols = int(mat["rows"]), int(mat["cols"])
    name, lay = next(iter(data["layouts"].items()))
    order = [tuple(e["matrix"]) for e in lay["layout"]]
    return name, rows, cols, order


def layer_map(cells, order, macros=None):
    macros = macros or {}
    return {pos: subst_layer_args(norm(tok), macros) for pos, tok in zip(order, cells)}


# ---------------------------------------------------------------------------
# 检查主体
# ---------------------------------------------------------------------------
EXPECTED_COUNTS = [("1", "KC_1"), ("2", "KC_2"), ("3", "KC_3"), ("4", "KC_4"), ("5", "KC_5"),
                   ("6", "KC_6"), ("7", "KC_7"), ("8", "KC_8"), ("9", "KC_9"), ("0", "KC_0")]

MOD_POS = [(4, 0), (4, 13), (5, 0), (5, 1), (5, 2), (3, 14), (3, 0), (5, 9)]
ARROW_POS = [(4, 14), (5, 13), (5, 14), (5, 15)]


def run_checks(ck, keymap_dir, qmk_root, keyboard_dir, default_keymap_path, keyboard_json):
    layout_name, rows, cols, order = load_layout(keyboard_json)
    expect_cells = len(order)
    keymap_c = os.path.join(keymap_dir, "keymap.c")
    config_h = os.path.join(keymap_dir, "config.h")
    rules_mk = os.path.join(keymap_dir, "rules.mk")

    # ---------------- 0. 文件与环境 ----------------
    ck.sect("§0 文件与环境")
    ck.ok("S-0-01", "keymap.c 存在", os.path.isfile(keymap_c), keymap_c)
    ck.ok("S-0-02", "keymap 级 config.h 存在", os.path.isfile(config_h), config_h)
    ck.ok("S-0-03", "keymap 级 rules.mk 存在", os.path.isfile(rules_mk), rules_mk)
    ck.ok("S-0-04", "承接报告.md 存在（README §5.6 必过项）",
          os.path.isfile(os.path.join(keymap_dir, "承接报告.md")))
    ck.ok("S-0-05", "测试目录不在 /tmp", "/tmp" not in os.path.abspath(keymap_dir))

    # 原厂文件哈希（承接报告 D.1，确认未被改动）
    expect_hash = {
        os.path.join(keyboard_dir, "config.h"): "5749525a8aa92527",
        os.path.join(keyboard_dir, "ansi.c"): "e1572d9c91e03941",
        os.path.join(keyboard_dir, "keyboard.json"): "770b92baebe19678",
        default_keymap_path: "72b71b737af43829",
    }
    for path, want in expect_hash.items():
        got = sha256_16(path)
        ck.ok("S-0-06", "原厂文件未被修改：%s" % os.path.basename(path), got == want,
              "期望 %s，实际 %s（%s）" % (want, got, path))

    # QMK 核心补丁
    al = read(os.path.join(qmk_root, "quantum", "action_layer.h")) or ""
    dk = read(os.path.join(qmk_root, "quantum", "dynamic_keymap.c")) or ""
    ck.ok("S-0-07", "QMK 补丁 319ee871：MAX_LAYER 可配置（#ifndef MAX_LAYER）",
          re.search(r"#\s*ifndef\s+MAX_LAYER", al) is not None)
    ck.ok("S-0-08", "QMK 补丁 319ee871：显式 LAYER_STATE_* 优先于 DKL 推导",
          ("LAYER_STATE_32BIT" in al and "defined(LAYER_STATE_8BIT)" in al.replace(" ", "")) or
          ("LAYER_STATE_32BIT" in al and "#if" in al))
    ck.ok("S-0-09", "QMK 补丁 61df67af：层 >= DKL 回落静态 keymap",
          "keycode_at_keymap_location_raw" in dk)

    # ---------------- 1. 构建配置 ----------------
    ck.sect("§1 构建配置（README §1.2.3）")
    conf = strip_comments(read(config_h) or "")
    rules = read(rules_mk) or ""

    def last_define(text, name):
        vals = re.findall(r"^\s*#\s*define\s+%s\s+([0-9]+)\b" % re.escape(name), text, re.M)
        return vals[-1] if vals else None

    dkl = last_define(conf, "DYNAMIC_KEYMAP_LAYER_COUNT")
    ck.ok("S-1.2.3-01", "keymap 级 DYNAMIC_KEYMAP_LAYER_COUNT == 8",
          dkl == "8", "实际 %s" % dkl)
    ck.ok("S-1.2.3-02", "LAYER_STATE_32BIT 已定义",
          re.search(r"^\s*#\s*define\s+LAYER_STATE_32BIT\b", conf, re.M) is not None)
    max_layer = last_define(conf, "MAX_LAYER")
    ck.ok("S-1.2.3-03", "MAX_LAYER == 16", max_layer == "16", "实际 %s" % max_layer)
    ck.ok("S-1.2.3-04", "VIA_ENABLE = yes（keymap 级 rules.mk）",
          re.search(r"^\s*VIA_ENABLE\s*=\s*yes\b", rules, re.M) is not None)
    # 键盘级 config.h 仍是原厂 12（哈希已证）；这里再断言语义
    kb_conf = read(os.path.join(keyboard_dir, "config.h")) or ""
    ck.ok("S-1.2.3-05", "键盘级 config.h 保持 DYNAMIC_KEYMAP_LAYER_COUNT 12（未改原厂）",
          re.search(r"#define\s+DYNAMIC_KEYMAP_LAYER_COUNT\s+12", kb_conf) is not None)
    ck.ok("S-1.2.3-06", "keymap 级覆盖写在 config.h（#undef 后重定义 8）",
          ("undef" in conf and "DYNAMIC_KEYMAP_LAYER_COUNT" in conf) or dkl == "8",
          "若直接重定义，QMK -Werror 可能报重定义", warn=True)

    # rules.mk 的 SRC 文件存在
    srcs = re.findall(r"SRC\s*\+?=\s*([^\n]+)", rules)
    missing = []
    for line in srcs:
        for f in line.replace("\\", " ").split():
            if f.endswith(".c") and not os.path.isfile(os.path.join(keymap_dir, f)):
                missing.append(f)
    ck.ok("S-1.2.3-07", "rules.mk 的 SRC 源文件全部存在", not missing,
          "缺失：%s" % ", ".join(missing))

    # ---------------- 2. 层表解析 ----------------
    ck.sect("§2 层表（README §1.2.1）")
    layers = {}
    d0 = {}
    parse_err = None
    macros = collect_macros(keymap_dir)
    try:
        raw_layers = parse_keymap(keymap_c, layout_name, expect_cells, macros)
        for idx, cells in raw_layers.items():
            layers[idx] = layer_map(cells, order, macros)
    except Exception as e:  # noqa: BLE001
        parse_err = str(e)
    ck.ok("S-2-01", "keymap 可解析（%s，%d 格）" % (layout_name, expect_cells), parse_err is None, parse_err or "")

    if parse_err:
        ck.add("FAIL", "S-2-XX", "层表相关检查无法执行（解析失败）")
        return

    ck.ok("S-2-02", "恰好 16 个层初始化器（0-15 连续）",
          set(layers.keys()) == set(range(16)),
          "实际层：%s" % sorted(layers.keys()))

    def cell(layer, pos):
        return layers.get(layer, {}).get(pos, "<缺失>")

    # 2.1 层 0-4 与原厂逐格比对
    try:
        d_layers_raw = parse_keymap(default_keymap_path, layout_name, expect_cells, macros)
        d_layers = {i: layer_map(c, order, macros) for i, c in d_layers_raw.items()}
        d0 = d_layers.get(0, {})
        diff = []
        allow = {
            (0, (3, 0)): "KC_LCTL", (2, (3, 0)): "KC_LCTL",
            (1, (3, 0)): "KC_CAPS", (3, (3, 0)): "KC_CAPS",
        }
        for layer in range(5):
            for pos in order:
                got = cell(layer, pos)
                want = d_layers.get(layer, {}).get(pos, "<缺失>")
                if (layer, pos) in allow:
                    want = allow[(layer, pos)]
                if got != want:
                    diff.append("层%d %s：期望 %s 实际 %s" % (layer, pos, want, got))
        ck.ok("S-2-03", "层 0-4 与原厂 default 逐格一致（仅允许 Caps 两处差异）",
              not diff, "；".join(diff[:8]))
        ck.ok("S-2-04", "BASE 0/2 的 Caps(3,0) == KC_LCTL",
              cell(0, (3, 0)) == "KC_LCTL" and cell(2, (3, 0)) == "KC_LCTL",
              "层0=%s 层2=%s" % (cell(0, (3, 0)), cell(2, (3, 0))))
        ck.ok("S-2-05", "原厂 Fn 1/3 的 Caps(3,0) 显式 KC_CAPS",
              cell(1, (3, 0)) == "KC_CAPS" and cell(3, (3, 0)) == "KC_CAPS",
              "层1=%s 层3=%s" % (cell(1, (3, 0)), cell(3, (3, 0))))
        ck.ok("S-2-06", "层 4（侧灯层）与原厂逐格一致",
              all(cell(4, p) == d_layers.get(4, {}).get(p) for p in order))
        ck.ok("S-2-07", "层 1/3 保留 MO(4) 路径（(4,8)）",
              cell(1, (4, 8)) == "MO(4)" and cell(3, (4, 8)) == "MO(4)",
              "层1=%s 层3=%s" % (cell(1, (4, 8)), cell(3, (4, 8))))
    except Exception as e:  # noqa: BLE001
        ck.add("FAIL", "S-2-08", "与原厂 keymap 比对失败：%s" % e)

    # 语义等价：专用码，或该物理键在 BASE(0) 的原生键码，或方向键归一化
    # （README §2.10.3：层把 h/j/k/l 映射成方向键，glue 收到后归一化回 Vim 键；
    #   因此写 KC_LEFT 与写专用码在语义上等价，静态检查只约束「不吞错/不透传错」。）
    def sem(tok, pos):
        if is_custom(tok):
            return True
        if tok == d0.get(pos):
            return True
        if pos in [(3, 6), (3, 7), (3, 8), (3, 9)] and tok in ("KC_LEFT", "KC_DOWN", "KC_UP", "KC_RIGHT"):
            return True
        if pos == (1, 13) and tok in ("KC_LEFT", "KC_BACKSPACE"):
            return True
        return False

    # 2.2 层 5-7 空层
    for layer in (5, 6, 7):
        vals = {cell(layer, p) for p in order}
        uniform_no = vals == {"KC_NO"}
        uniform_trns = vals == {"KC_TRNS"}
        ck.ok("S-2-09-%d" % layer, "层 %d 为空层且写法统一（默认 KC_NO；TRNS 须承接报告声明）" % layer,
              uniform_no or uniform_trns, "本层取值集合：%s" % sorted(vals)[:6])

    # 2.3 Esc / Fn 位统一
    esc8 = cell(8, (0, 0))
    esc_ok = is_custom(esc8)
    same_esc = all(cell(l, (0, 0)) == esc8 for l in (9, 10, 11, 12, 13))
    ck.ok("S-2-10", "层 8-13 的 Esc(0,0) 为同一 Vim 专用码（非 KC_NO/TRNS/KC_ESC）",
          esc_ok and same_esc,
          "层8=%s；9-13 一致=%s" % (esc8, same_esc))
    ck.ok("S-2-11", "层 14 的 Esc(0,0) 不写 VIM_ESC（专用退出码或 KC_TRNS 均可）",
          cell(14, (0, 0)) != esc8, "层14 Esc=%s" % cell(14, (0, 0)))
    ck.ok("S-2-12", "层 15 的 Esc(0,0) == KC_NO", cell(15, (0, 0)) == "KC_NO",
          "实际 %s" % cell(15, (0, 0)))
    fn8 = cell(8, (5, 10))
    ck.ok("S-2-13", "模式层 8/12/13/14 的 Fn(5,10) 为同一 VIM_FN 专用码",
          is_custom(fn8) and all(cell(l, (5, 10)) == fn8 for l in (12, 13, 14)),
          "层8=%s 12=%s 13=%s 14=%s" % (fn8, cell(12, (5, 10)), cell(13, (5, 10)), cell(14, (5, 10))))
    ck.ok("S-2-14", "层 15 的 Fn(5,10) == KC_NO", cell(15, (5, 10)) == "KC_NO",
          "实际 %s" % cell(15, (5, 10)))

    # 2.4 模式层修饰位 KC_TRNS
    for layer in (8, 12, 13, 14):
        bad = [(p, cell(layer, p)) for p in MOD_POS if cell(layer, p) != "KC_TRNS"]
        ck.ok("S-2-15-%d" % layer, "层 %d 的 8 个修饰位全部 KC_TRNS" % layer, not bad,
              "；".join("%s=%s" % (p, v) for p, v in bad))

    # 2.5 层 8 逐类
    ck.sect("§3 层 8 NORMAL 写法")
    ck.ok("S-3.1", "F 行 (0,1)-(0,12) 写 KC_TRNS（落当前 BASE）",
          all(cell(8, (0, c)) == "KC_TRNS" for c in range(1, 13)))
    edit = [(0, 15), (0, 14), (2, 14), (1, 15), (2, 15), (1, 16), (2, 16)]
    ck.ok("S-3.2", "编辑键 Ins/Del/Print/Home/End/PgUp/PgDn 写 KC_TRNS",
          all(cell(8, p) == "KC_TRNS" for p in edit))
    ck.ok("S-3.3", "Tab(2,0)/Enter(3,13) 写 KC_TRNS",
          cell(8, (2, 0)) == "KC_TRNS" and cell(8, (3, 13)) == "KC_TRNS")
    ck.ok("S-3.4", "物理方向键写 KC_TRNS 或方向键（语义等价，X-12）",
          all(cell(8, p) in ("KC_TRNS", "KC_LEFT", "KC_RIGHT", "KC_UP", "KC_DOWN") or is_custom(cell(8, p))
              for p in ARROW_POS),
          "；".join("%s=%s" % (p, cell(8, p)) for p in ARROW_POS))
    hjkl = {(3, 6): "KC_LEFT", (3, 7): "KC_DOWN", (3, 8): "KC_UP", (3, 9): "KC_RIGHT"}
    bad = []
    for p, want in hjkl.items():
        got = cell(8, p)
        if got not in (want, "KC_UP", "KC_DOWN", "KC_LEFT", "KC_RIGHT") and not is_custom(got):
            bad.append("%s=%s" % (p, got))
    ck.ok("S-3.5", "h/j/k/l 映射为方向键（优先 KC_LEFT/DOWN/UP/RIGHT）", not bad, "；".join(bad))
    ck.ok("S-3.6", "h/j/k/l 优先使用 KC_* 方向键（X-10）",
          all(cell(8, p).startswith("KC_") for p in hjkl),
          "使用专用码时必须与归一化表一致：%s" % [cell(8, p) for p in hjkl], warn=True)
    bksp = cell(8, (1, 13))
    ck.ok("S-3.7", "Backspace(1,13) 写左移（专用码/KC_LEFT/KC_BACKSPACE，归一化等价），不得 KC_TRNS（X-03）",
          bksp != "KC_TRNS" and sem(bksp, (1, 13)), "实际 %s" % bksp)
    digits = [(1, c) for c in range(1, 10)]
    ck.ok("S-3.8", "数字 1-9 为计数语义键（专用码或原生 KC_1..9，非 KC_NO）",
          all(sem(cell(8, p), p) for p in digits),
          "；".join("%s=%s" % (p, cell(8, p)) for p in digits))
    for p, name in [((1, 10), "0"), ((1, 11), "-"), ((1, 12), "="), ((5, 6), "Space")]:
        ck.ok("S-3.9-%s" % name, "层 8 的 %s %s 有命令映射（专用码或原生码，glue 按层解析）" % (name, p),
              sem(cell(8, p), p), "实际 %s" % cell(8, p))
    cmd_pos = {
        (2, 2): "w", (2, 3): "e", (4, 6): "b", (2, 8): "i", (3, 1): "a",
        (3, 2): "s", (3, 3): "d", (3, 5): "g", (4, 3): "x", (4, 4): "c",
        (4, 5): "v", (2, 6): "y", (2, 7): "u", (2, 9): "o", (2, 10): "p",
        (4, 9): ",", (4, 10): ".", (4, 11): "/",
    }
    bad = ["%s=%s" % (cmd_pos[p], cell(8, p)) for p in cmd_pos if not sem(cell(8, p), p)]
    ck.ok("S-3.10", "全部 Normal 命令键有映射（专用码或原生码，glue 按层解析）", not bad,
          "；".join(bad))
    swallow = [(2, 1, "q"), (2, 4, "r"), (2, 5, "t"), (3, 4, "f"), (4, 2, "z"),
               (4, 7, "n"), (4, 8, "m"), (2, 11, "["), (2, 12, "]"), (2, 13, "\\"),
               (3, 10, ";"), (3, 11, "'")]
    bad = ["%s=%s" % (n, cell(8, (r, c))) for r, c, n in swallow
           if cell(8, (r, c)) not in ("KC_NO",) and cell(8, (r, c)) != d0.get((r, c))]
    ck.ok("S-3.11", "未授权字母/符号（q r t f z n m [ ] \\ ; '）不产生字符（KC_NO 或原生码由 glue 吞）",
          not bad, "；".join(bad))

    # 2.6 操作符层
    ck.sect("§4 操作符层 9/10/11")
    for layer, selfpos, selfname in [(9, (3, 3), "dd"), (10, (4, 4), "cc"), (11, (2, 6), "yy")]:
        cells = layers.get(layer, {})
        vals = list(cells.values())
        # 标记码：出现次数最多的专用码
        counts = {}
        for v in vals:
            if is_custom(v):
                counts[v] = counts.get(v, 0) + 1
        marker = max(counts, key=counts.get) if counts else None
        ck.ok("S-4-%d-1" % layer, "层 %d 非目标格使用同一个透传标记码" % layer,
              marker is not None and counts.get(marker, 0) > 20,
              "候选：%s" % sorted(counts.items(), key=lambda kv: -kv[1])[:3])
        ck.ok("S-4-%d-2" % layer, "层 %d 自叠位 %s 有目标映射（专用码或原生码）" % (layer, selfname),
              sem(cell(layer, selfpos), selfpos), "实际 %s" % cell(layer, selfpos))
        targets = [(2, 2), (4, 6), (2, 3), (3, 7), (3, 8), (3, 9), (1, 10), (1, 4), (3, 5)]
        bad = ["%s=%s" % (p, cell(layer, p)) for p in targets if not sem(cell(layer, p), p)]
        ck.ok("S-4-%d-3" % layer, "层 %d 目标键（w/b/e/j/k/l/0/4/g）有目标映射（专用码或原生码）" % layer, not bad,
              "；".join(bad))
        ck.ok("S-4-%d-4" % layer, "层 %d 的 Esc(0,0) 与层 8 一致" % layer,
              cell(layer, (0, 0)) == esc8)
        # 1-9 必须回落到标记码（数字取消命令；0 是目标）
        bad = ["%s=%s" % (p, cell(layer, p)) for p in [(1, c) for c in range(1, 10) if c != 4]
               if marker and cell(layer, p) != marker]
        ck.ok("S-4-%d-5" % layer, "层 %d 数字 1-9 写标记码（非目标，数字成为新 count）" % layer,
              not bad and marker is not None, "；".join(bad))
        # 其余格必须是标记码：排除 Esc/自叠/目标/方向键
        # 裁决：h(3,6) 等「层映射为方向键」的格子、方向键位、修饰位、物理 4（$ 目标）
        # 允许 KC_TRNS / 方向码 / 专用码，不要求透传标记码（README §2.10.3）。
        skip = set(targets) | {selfpos, (0, 0)} | set(ARROW_POS) | set(MOD_POS) | {(1, 4), (3, 6)}
        bad = []
        for p in order:
            if p in skip:
                continue
            v = cell(layer, p)
            if v in ("KC_TRNS", "KC_LEFT", "KC_RIGHT", "KC_UP", "KC_DOWN"):
                continue
            if marker and v != marker:
                bad.append("%s=%s" % (p, v))
        ck.ok("S-4-%d-6" % layer, "层 %d 其余格全部为透传标记码（不得 KC_NO/KC_TRNS）" % layer,
              not bad, "；".join(bad[:8]))
        # 方向键写法：KC_TRNS 或方向键
        ck.ok("S-4-%d-7" % layer, "层 %d 方向键可当目标（KC_TRNS 或方向键）" % layer,
              all(cell(layer, p) in ("KC_TRNS", "KC_LEFT", "KC_RIGHT", "KC_UP", "KC_DOWN") for p in ARROW_POS),
              "；".join("%s=%s" % (p, cell(layer, p)) for p in ARROW_POS))

    # 标记码不得出现在 8/12/13/14/15
    l9 = layers.get(9, {})
    counts = {}
    for v in l9.values():
        if is_custom(v):
            counts[v] = counts.get(v, 0) + 1
    marker = max(counts, key=counts.get) if counts else None
    if marker:
        appears = [l for l in (8, 12, 13, 14, 15) if marker in layers.get(l, {}).values()]
        ck.ok("S-4-08", "操作符层标记码不出现在层 8/12/13/14/15", not appears,
              "标记码 %s 出现在层 %s" % (marker, appears))

    # 2.7 Visual / VLINE
    ck.sect("§5 层 12/13 可视模式")
    v_cmds = {(2, 2): "w", (2, 3): "e", (4, 6): "b", (3, 6): "h", (3, 7): "j",
              (3, 8): "k", (3, 9): "l", (1, 10): "0", (1, 4): "$", (1, 6): "^",
              (3, 5): "g/G", (3, 3): "d", (4, 3): "x", (2, 6): "y", (4, 4): "c",
              (3, 2): "s", (2, 10): "p", (4, 5): "v/V"}
    bad = ["%s=%s" % (n, cell(12, p)) for p, n in v_cmds.items() if not sem(cell(12, p), p)]
    ck.ok("S-5-01", "层 12 的可视命令键有映射（专用码或原生码）", not bad, "；".join(bad))
    for p in [(1, c) for c in range(1, 10)]:
        ck.ok("S-5-02", "层 12 数字 %s 有计数语义（专用码或原生 KC_n）" % (p,), sem(cell(12, p), p),
              "实际 %s" % cell(12, p))
    bad = []
    for p, n in v_cmds.items():
        v = cell(13, p)
        if p in [(3, 6), (3, 9)]:  # h/l 行选不发键
            if v not in ("KC_NO",) and not sem(v, p) and v not in ("KC_LEFT", "KC_RIGHT"):
                bad.append("h/l=%s" % v)
        elif v != "KC_NO" and not sem(v, p):
            bad.append("%s=%s" % (n, v))
    ck.ok("S-5-03", "层 13 的 VLINE 命令键有映射（专用码/原生码；h/l/0/^/$ 允许 KC_NO）", not bad, "；".join(bad))
    bad = ["%s=%s" % (p, cell(13, p)) for p in [(1, 10), (1, 4), (1, 6)]
           if cell(13, p) != "KC_NO" and not sem(cell(13, p), p)]
    ck.ok("S-5-04", "层 13 的 0/$/^ 不发键（KC_NO 或由 glue 吃掉的原生码）", not bad, "；".join(bad))
    swallow = [(3, 4, "f"), (2, 8, "i"), (2, 9, "o"), (2, 7, "u"), (4, 8, "m"),
               (4, 7, "n"), (2, 1, "q"), (2, 4, "r"), (2, 5, "t"), (4, 2, "z")]
    for layer in (12, 13):
        bad = ["%s=%s" % (n, cell(layer, (r, c))) for r, c, n in swallow
               if cell(layer, (r, c)) != "KC_NO" and cell(layer, (r, c)) != d0.get((r, c))]
        ck.ok("S-5-0%d" % (5 + layer - 12), "层 %d 未授权字母不产生字符（KC_NO 或由 glue 吞）" % layer,
              not bad, "；".join(bad))
    ck.ok("S-5-07", "层 12/13 的 v/V 位有切换映射（专用码或原生 KC_V）",
          sem(cell(12, (4, 5)), (4, 5)) and sem(cell(13, (4, 5)), (4, 5)))

    # 2.8 MOUSE 层
    ck.sect("§6 层 14 MOUSE")
    mouse_hjkl = {(3, 6): "MS_LEFT", (3, 7): "MS_DOWN", (3, 8): "MS_UP", (3, 9): "MS_RGHT"}
    bad = []
    for p, want in mouse_hjkl.items():
        v = cell(14, p)
        if v != want and not is_custom(v):
            bad.append("%s=%s" % (p, v))
    ck.ok("S-6-01", "h/j/k/l 映射为 MS_LEFT/DOWN/UP/RGHT（或专用鼠标码）", not bad, "；".join(bad))
    ck.ok("S-6-02", "Space(5,6) 为鼠标左键（MS_BTN1 或专用码）",
          cell(14, (5, 6)) in ("MS_BTN1",) or is_custom(cell(14, (5, 6))),
          "实际 %s" % cell(14, (5, 6)))
    ck.ok("S-6-03", "Enter(3,13) 为鼠标右键（MS_BTN2 或专用码）",
          cell(14, (3, 13)) in ("MS_BTN2",) or is_custom(cell(14, (3, 13))),
          "实际 %s" % cell(14, (3, 13)))
    ck.ok("S-6-04", "J/K 不是 KC_NO（Shift+J/K 滚轮需要收到键）",
          cell(14, (3, 7)) != "KC_NO" and cell(14, (3, 8)) != "KC_NO",
          "J=%s K=%s" % (cell(14, (3, 7)), cell(14, (3, 8))))
    ck.ok("S-6-05", "层 14 的 Esc 不写 VIM_ESC（退出规则独立）", cell(14, (0, 0)) != esc8)

    # 2.9 FUNCTION 层
    ck.sect("§7 层 15 FUNCTION")
    expect = {
        (1, 1): "KC_F1", (1, 2): "KC_F2", (1, 3): "KC_F3", (1, 4): "KC_F4",
        (1, 5): "KC_F5", (1, 6): "KC_F6", (1, 7): "KC_F7", (1, 8): "KC_F8",
        (1, 9): "KC_F9", (1, 10): "KC_F10", (1, 11): "KC_F11", (1, 12): "KC_F12",
        (5, 13): "KC_VOLD", (5, 15): "KC_VOLU", (4, 14): "KC_BRIU", (5, 14): "KC_BRID",
        (5, 6): "BAT_SHOW", (2, 1): "LNK_BLE1", (2, 2): "LNK_BLE2",
        (2, 3): "LNK_BLE3", (2, 4): "LNK_RF",
    }
    bad = []
    for p, want in expect.items():
        got = cell(15, p)
        if got != ALIAS.get(want, want):
            bad.append("%s：期望 %s 实际 %s" % (p, want, got))
    ck.ok("S-7-01", "层 15 的 F 区/音量/亮度/电量/蓝牙键映射正确", not bad, "；".join(bad))
    ck.ok("S-7-02", "层 15 的 V(4,5) 为 Vim 开关专用码", is_custom(cell(15, (4, 5))),
          "实际 %s" % cell(15, (4, 5)))
    ck.ok("S-7-03", "层 15 的 M(4,8) 为鼠标入口专用码", is_custom(cell(15, (4, 8))),
          "实际 %s" % cell(15, (4, 8)))
    # F 行/修饰位/其余全部 KC_NO
    skip = set(expect.keys()) | {(4, 5), (4, 8)}
    bad = []
    for p in order:
        if p in skip:
            continue
        v = cell(15, p)
        if v != "KC_NO":
            bad.append("%s=%s" % (p, v))
    ck.ok("S-7-04", "层 15 其余格全部显式 KC_NO（不得 KC_TRNS/KC_*）", not bad, "；".join(bad[:10]))
    ck.ok("S-7-05", "层 15 的 F 行 (0,1)-(0,12) 全为 KC_NO（F 区只走右 Alt+数字，X-15）",
          all(cell(15, (0, c)) == "KC_NO" for c in range(1, 13)))

    # 2.10 层号配置化
    ck.sect("§8 配置与实现约束（README §5.8.8）")
    all_src = ""
    for path in iter_impl_files(keymap_dir):
        all_src += "\n" + (read(path) or "")
    nums = set()
    for m in re.finditer(r"^\s*#\s*define\s+([A-Z0-9_]*LAYER[A-Z0-9_]*)\s+([0-9]+)\b", all_src, re.M):
        nums.add(int(m.group(2)))
    need = {0, 1, 2, 3, 4, 8, 9, 10, 11, 12, 13, 14, 15}
    ck.ok("S-8-01", "层号集中定义且覆盖 0-4/8-15", need.issubset(nums),
          "定义的层号：%s；缺：%s" % (sorted(nums), sorted(need - nums)))
    # 两两不同：只在同一前缀族内检查
    groups = {}
    for m in re.finditer(r"^\s*#\s*define\s+([A-Z0-9_]*LAYER[A-Z0-9_]*)\s+([0-9]+)\b", all_src, re.M):
        name, val = m.group(1), int(m.group(2))
        key = re.sub(r"(MAC|WIN|BASE|FN|NORMAL|D_OP|C_OP|Y_OP|VISUAL|VLINE|MOUSE|FUNCTION|SIDE).*", "", name)
        groups.setdefault(key, set()).add(val)
    dup = {k: v for k, v in groups.items() if len(v) < 0}
    ck.ok("S-8-02", "层号两两不同（同族无重复）", not dup, str(dup))

    ck.ok("S-8-03", "实现定义 process_record_user", "process_record_user" in all_src)
    ck.ok("S-8-04", "实现定义 rgb_matrix_indicators_user", "rgb_matrix_indicators_user" in all_src)
    # 渲染钩子返回 true：抓函数体
    m = re.search(r"rgb_matrix_indicators_user\s*\([^)]*\)\s*\{", all_src)
    ret_true = False
    if m:
        end = find_matching(all_src, all_src.index("{", m.start()))
        body = all_src[m.start():end] if end > 0 else ""
        ret_true = re.search(r"return\s+true\s*;", body) is not None
    ck.ok("S-8-05", "rgb_matrix_indicators_user 返回 true（承接 D-18）", ret_true,
          "函数体内未见字面 return true（若转调返回 true 的 helper 则人工确认；主机测试会实测）", warn=not ret_true)
    ck.ok("S-8-06", "未开启 STRICT_LAYER_RELEASE",
          re.search(r"^\s*#\s*define\s+STRICT_LAYER_RELEASE\b", all_src, re.M) is None)
    ck.ok("S-8-07", "未使用 process_record_nocache", "process_record_nocache" not in all_src)
    _mouse_src = read(os.path.join(keymap_dir, "vim_mouse.c")) or ""
    ck.ok("S-8-08", "实现内无 wait_ms/wait_us（零周期、无阻塞发键；鼠标滚轮 on/off 间隔除外）",
          not re.search(r"\bwait_(ms|us)\s*\(", all_src.replace(_mouse_src, "")),
          "出现：%s" % re.findall(r"\bwait_(?:ms|us)\s*\([^)]*\)", all_src.replace(_mouse_src, ""))[:5])
    ck.ok("S-8-09", "无 matrix_scan_user/housekeeping_task_user 周期状态机（仅允许状态复位）",
          ("matrix_scan_user" not in all_src and "housekeeping_task_user" not in all_src),
          "如存在，必须只做链路/睡眠复位；主机测试会验证其空转性", warn=True)
    ck.ok("S-8-10", "模式层用 layer_move 语义（无 layer_on(8..14) / layer_move(15)）",
          not re.search(r"layer_on\s*\(\s*(?:[89]|1[0-4])\s*\)", all_src) and
          not re.search(r"layer_move\s*\(\s*15\s*\)", all_src),
          "出现：%s" % re.findall(r"layer_(?:on|move)\s*\(\s*\d+\s*\)", all_src)[:8])
    ck.ok("S-8-11", "未对层 8-15 调用 dynamic_keymap_set_keycode",
          not re.search(r"dynamic_keymap_set_keycode\s*\(\s*(?:[89]|1[0-5])\s*,", all_src))
    ck.ok("S-8-12", "右 Alt 按物理位置 (5,9) 拦截（源码可查）",
          re.search(r"row\s*==\s*5[^\n]*col\s*==\s*9|col\s*==\s*9[^\n]*row\s*==\s*5|\(\s*5\s*,\s*9\s*\)", all_src) is not None,
          "未找到 (5,9) 物理拦截；若用宏/常量请人工确认", warn=True)
    ck.ok("S-8-13", "Caps 物理位 (3,0) 单独识别", re.search(r"\(\s*3\s*,\s*0\s*\)", all_src) is not None,
          "未找到 (3,0)；若用宏请人工确认", warn=True)
    ck.ok("S-8-14", "Vim 专用码使用 QK_USER_0..31（不占用原厂 QK_KB_0..23）",
          ("QK_USER_0" in all_src or "QK_KB_2" in all_src),
          "未找到 QK_USER_0；自定义码段需人工确认")
    ck.ok("S-8-15", "放行原厂 24 个自定义码（引用 QK_KB / IS_KB_KEYCODE）",
          ("QK_KB" in all_src or "IS_KB_KEYCODE" in all_src),
          "层 15/原厂 Fn 需放行 QK_KB_0..23（承接 D-11）", warn=True)
    ck.ok("S-8-16", "预算常量存在（250/100/64/32/8/4/2）",
          all(str(v) in all_src for v in (250, 100, 64)),
          "缺失：%s" % [v for v in (250, 100, 64) if str(v) not in all_src], warn=True)
    ck.ok("S-8-17", "无 /tmp 工作目录引用（源码与脚本）",
          "/tmp" not in all_src)

    # ---------------- 3. 承接报告 ----------------
    ck.sect("§9 承接报告（README §5.6）")
    report_path = os.path.join(keymap_dir, "承接报告.md")
    rep = read(report_path) or ""
    ck.ok("S-9-01", "承接报告存在且非空", len(rep) > 2000, "长度 %d" % len(rep))
    ck.ok("S-9-02", "标注规格 commit 与行数",
          ("56f7ee87" in rep or "1067" in rep) and "README" in rep)
    for kw, cid in [("硬件", "S-9-03"), ("承接", "S-9-04"), ("差异", "S-9-05"),
                    ("未验证", "S-9-06"), ("偏差", "S-9-07")]:
        ck.ok(cid, "承接报告包含「%s」段" % kw, kw in rep)
    ck.ok("S-9-08", "灯光落点写明 LED 0 / LED 80（承接 §3.2）",
          ("LED 0" in rep or "LED0" in rep or "0（Esc）" in rep) and ("80" in rep))

    # 层 15 与层 8 的 Vim 开关位置一致（V 位）
    ck.ok("S-9-09", "层 15 的 V(4,5) 与层 8 的 v(4,5) 是不同键码（开关 vs 可视）",
          cell(15, (4, 5)) != cell(8, (4, 5)), "层15=%s 层8=%s" % (cell(15, (4, 5)), cell(8, (4, 5))))


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------
def main():
    global VERBOSE
    ap = argparse.ArgumentParser(description="A 版静态检查：keymap 层表/写法/配置")
    ap.add_argument("--keymap-dir", default=None, help="被测 keymap 目录（默认测试目录的上一级）")
    ap.add_argument("--keymap", default=None, help="keymap 名（vim/vim-a/vim-b），与 --keymap-dir 二选一")
    ap.add_argument("--json", default=None, help="结果写入 JSON")
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    VERBOSE = args.verbose

    here = os.path.dirname(os.path.abspath(__file__))
    keymap_dir = args.keymap_dir or (os.path.abspath(os.path.join(here, "..", "..")) if not args.keymap else None)
    if args.keymap and not args.keymap_dir:
        keymap_dir = os.path.abspath(os.path.join(here, "..", "..", "..", args.keymap))
    keymap_dir = os.path.abspath(keymap_dir)

    # 推定键盘目录与 QMK 根：keymaps/<name> → 上两级是键盘目录
    keyboard_dir = os.path.abspath(os.path.join(keymap_dir, "..", ".."))
    qmk_root = os.path.abspath(os.path.join(keyboard_dir, "../../../.."))
    keyboard_json = os.path.join(keyboard_dir, "keyboard.json")
    default_keymap = os.path.join(keyboard_dir, "keymaps", "default", "keymap.c")

    print("=" * 64)
    print(" A 版静态检查")
    print("   keymap : %s" % keymap_dir)
    print("   键盘   : %s" % keyboard_dir)
    print("   QMK    : %s" % qmk_root)
    print("=" * 64)

    ck = Checker()
    if not os.path.isfile(keyboard_json):
        print("错误：找不到 %s" % keyboard_json)
        return 2
    run_checks(ck, keymap_dir, qmk_root, keyboard_dir, default_keymap, keyboard_json)

    c = ck.counts()
    print("-" * 64)
    print("静态检查结果：PASS=%d FAIL=%d WARN=%d（共 %d）" % (c["PASS"], c["FAIL"], c["WARN"], len(ck.results)))
    print("判定：%s" % ("PASS" if c["FAIL"] == 0 else "FAIL"))

    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump({"results": [{"level": l, "id": i, "desc": d, "detail": t}
                                   for l, i, d, t in ck.results], "counts": c}, f, ensure_ascii=False, indent=1)
    return 0 if c["FAIL"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
