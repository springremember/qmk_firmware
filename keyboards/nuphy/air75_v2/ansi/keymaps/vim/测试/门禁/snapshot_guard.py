#!/usr/bin/env python3
"""
评审快照守卫（P0-2）

用途：在评审开始前冻结「实现源码 + 交付 bin + 测试数字」，评审期间任何实现文件
      或交付 bin 变化都让报告失效；评审结束后再解冻。

用法：
  python3 门禁/snapshot_guard.py --create          # 生成 快照/HEAD.json
  python3 门禁/snapshot_guard.py --check           # 校验实现文件 + bin + commit
  python3 门禁/snapshot_guard.py --check --strict  # 另要求整个 keymap 目录干净
  python3 门禁/snapshot_guard.py --check --snapshot 快照/R7.json

为什么只默认校验实现文件：
  评审期间允许新增/修改测试与文档（例如补探针、补报告），但实现源码与交付 bin
  必须冻结；否则“报告判 A、交付是 B”。--strict 用于正式评审开始/结束的冻结检查。
"""
import argparse
import glob
import hashlib
import json
import os
import subprocess
import sys
from datetime import datetime, timezone, timedelta

HERE = os.path.dirname(os.path.abspath(__file__))
KEYMAP = os.path.abspath(os.path.join(HERE, "..", ".."))
DEFAULT_SNAPSHOT = os.path.join(HERE, "快照", "HEAD.json")
IMPL_FILES = [
    "keymap.c", "vim_core.c", "vim_emit.c", "vim_mouse.c",
    "vim_lights.c", "vim.h", "config.h", "rules.mk",
]
BIN_REL = os.path.join("交付", "nuphy_air75_v2_ansi_vim.bin")


def sh(cmd, cwd=None):
    return subprocess.run(cmd, cwd=cwd, text=True, capture_output=True)


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def source_sha256():
    """按固定顺序拼接实现文件内容后取 sha256（不受 mtime/路径影响）。"""
    h = hashlib.sha256()
    for name in IMPL_FILES:
        p = os.path.join(KEYMAP, name)
        if not os.path.exists(p):
            raise SystemExit(f"缺少实现文件: {p}")
        h.update(open(p, "rb").read())
    return h.hexdigest()


def git_head():
    r = sh(["git", "-C", KEYMAP, "rev-parse", "HEAD"])
    if r.returncode != 0:
        raise SystemExit(f"git rev-parse 失败: {r.stderr.strip()}")
    return r.stdout.strip()


def git_dirty(paths=None, strict=False):
    cmd = ["git", "-C", KEYMAP, "status", "--porcelain"]
    if strict:
        cmd += ["--", "."]
    elif paths:
        cmd += ["--"] + paths
    r = sh(cmd)
    if r.returncode != 0:
        raise SystemExit(f"git status 失败: {r.stderr.strip()}")
    return [ln for ln in r.stdout.splitlines() if ln.strip()]


def parse_a_count():
    logs = sorted(glob.glob(os.path.join(KEYMAP, "测试", "日志", "run-*-vim.log")),
                  key=os.path.getmtime, reverse=True)
    for path in logs:
        try:
            txt = open(path, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        import re
        m = re.findall(r"主机测试结果：PASS=(\d+) FAIL=(\d+)", txt)
        if m:
            # 同一次 run-all 里还有 raw 变体（PASS=2）与 selftest（PASS=7）；
            # 取用例数最大的那条，即主机行为套件。
            p, f = max(m, key=lambda x: int(x[0]))
            return {"source": os.path.relpath(path, KEYMAP), "pass": int(p), "fail": int(f)}
    return None


def parse_b_count():
    path = os.path.join(KEYMAP, "测试-乙", "out", "vim", "host.log")
    if not os.path.exists(path):
        return None
    import re
    txt = open(path, encoding="utf-8", errors="replace").read()
    m = re.findall(r"PASS\s+(\d+)\s*/\s*FAIL\s+(\d+)", txt)
    if not m:
        return None
    p, f = m[-1]
    return {"source": os.path.relpath(path, KEYMAP), "pass": int(p), "fail": int(f)}


def build_snapshot(note):
    bin_path = os.path.join(KEYMAP, BIN_REL)
    if not os.path.exists(bin_path):
        raise SystemExit(f"缺少交付 bin: {bin_path}")
    return {
        "schema": 1,
        "created_at": datetime.now(timezone(timedelta(hours=8))).isoformat(timespec="seconds"),
        "commit": git_head(),
        "keymap": os.path.relpath(KEYMAP, sh(["git", "-C", KEYMAP, "rev-parse", "--show-toplevel"]).stdout.strip()),
        "bin": BIN_REL,
        "bin_sha256": sha256_file(bin_path),
        "source_sha256": source_sha256(),
        "a_tests": parse_a_count(),
        "b_tests": parse_b_count(),
        "note": note,
    }


def cmd_create(args):
    snap = build_snapshot(args.note)
    os.makedirs(os.path.dirname(args.snapshot), exist_ok=True)
    with open(args.snapshot, "w", encoding="utf-8") as f:
        json.dump(snap, f, ensure_ascii=False, indent=2)
        f.write("\n")
    print(f"已写入快照: {args.snapshot}")
    print(json.dumps(snap, ensure_ascii=False, indent=2))
    return 0


def cmd_check(args):
    if not os.path.exists(args.snapshot):
        print(f"FAIL: 找不到快照 {args.snapshot}；先运行 --create")
        return 1
    snap = json.load(open(args.snapshot, encoding="utf-8"))
    errors = []

    head = git_head()
    head_moved = head != snap.get("commit")
    if head_moved and args.strict_commit:
        errors.append(f"HEAD {head[:12]} != 快照 commit {str(snap.get('commit'))[:12]}（--strict-commit）")

    try:
        src = source_sha256()
    except SystemExit as e:
        src = None
        errors.append(str(e))
    if src and src != snap.get("source_sha256"):
        errors.append("实现源码 sha256 与快照不一致")

    bin_path = os.path.join(KEYMAP, snap.get("bin", BIN_REL))
    if not os.path.exists(bin_path):
        errors.append(f"交付 bin 不存在: {bin_path}")
    elif sha256_file(bin_path) != snap.get("bin_sha256"):
        errors.append("交付 bin sha256 与快照不一致")

    dirty = git_dirty(IMPL_FILES)
    if dirty:
        errors.append("实现文件有未冻结改动: " + "; ".join(dirty))

    if args.strict:
        dirty_all = git_dirty(strict=True)
        if dirty_all:
            errors.append("严格模式：keymap 目录不干净: " + "; ".join(dirty_all[:8]) +
                          (" ..." if len(dirty_all) > 8 else ""))

    print("=" * 60)
    print("评审快照守卫（P0-2）")
    print(f"快照      : {args.snapshot}")
    print(f"commit    : {snap.get('commit')}")
    print(f"bin sha256: {snap.get('bin_sha256')}")
    print(f"源 sha256 : {snap.get('source_sha256')}")
    print(f"模式      : {'strict' if args.strict else '实现文件 + bin'}" + (' + strict-commit' if args.strict_commit else ''))
    if head_moved and not args.strict_commit:
        print(f"INFO      : HEAD 已前进到 {head[:12]}（实现文件未变；commit 仅作来源记录）")
    print("-" * 60)
    if errors:
        for e in errors:
            print(f"FAIL: {e}")
        print("判定：FAIL（快照已漂移，评审报告失效；重新冻结或回退改动）")
        return 1
    print("判定：PASS（实现源码与交付 bin 仍与快照一致）")
    return 0


def main():
    ap = argparse.ArgumentParser(description="评审快照守卫")
    ap.add_argument("--create", action="store_true", help="创建快照")
    ap.add_argument("--check", action="store_true", help="校验快照")
    ap.add_argument("--strict", action="store_true", help="另要求整个 keymap 目录干净")
    ap.add_argument("--strict-commit", action="store_true", help="另要求 HEAD 精确等于快照 commit")
    ap.add_argument("--snapshot", default=DEFAULT_SNAPSHOT, help="快照路径")
    ap.add_argument("--note", default="评审冻结快照", help="创建时的备注")
    args = ap.parse_args()
    if not args.create and not args.check:
        ap.print_help()
        return 2
    return cmd_create(args) if args.create else cmd_check(args)


if __name__ == "__main__":
    sys.exit(main())
