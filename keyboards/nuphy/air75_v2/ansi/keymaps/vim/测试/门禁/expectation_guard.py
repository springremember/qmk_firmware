#!/usr/bin/env python3
"""
测试期望变更守卫（P0-3）

规则：修改既有测试用例文件（cases/tests）里的期望，必须带一份独立审批记录；
      新增测试文件（只加覆盖）默认放行；删除测试文件按修改处理。

为什么：3dl 事件里，11:19 严格断言 FAIL，11:22 用例标题被改成“含操作符取消→
裸 RIGHT×3”后 PASS，裁决文件里没有这一条。本守卫让这种改动在提交前被拦住。

用法：
  python3 门禁/expectation_guard.py             # 检查工作区 vs HEAD
  python3 门禁/expectation_guard.py --staged    # 检查暂存区 vs HEAD（pre-commit）
  python3 门禁/expectation_guard.py --diff <patch>  # 检查外部 patch

审批记录：测试/门禁/审批/*.json
  {
    "adjudication": "裁决-007",
    "approved_by": "非实现方（姓名/角色）",
    "files": ["测试/主机测试/cases/cases_operator.c"],
    "test_ids": ["H-2.7.4-01"],
    "reason": "README §2.7.4 行级 p 语义澄清：...",
    "date": "2026-12-05"
  }
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
KEYMAP = os.path.abspath(os.path.join(HERE, "..", ".."))
APPROVAL_DIR = os.path.join(HERE, "审批")
TEST_PATHS = [
    "测试/主机测试/cases",
    "测试-乙/tests",
]
EXPECT_RE = re.compile(r"TEST\s*\(\s*\"([^\"]+)\"|EXPECT_[A-Z_]+|hk_expect_[a-z_]+|H_CHECK\s*\(")


def sh(cmd, cwd=None):
    return subprocess.run(cmd, cwd=cwd, text=True, capture_output=True)


def git_diff(args):
    cmd = ["git", "-C", KEYMAP, "diff", "--unified=3", "--diff-filter=AMDR"] + args + ["--"] + TEST_PATHS
    return sh(cmd)


def changed_files(args):
    cmd = ["git", "-C", KEYMAP, "diff", "--name-only", "--diff-filter=AMDR"] + args + ["--"] + TEST_PATHS
    r = sh(cmd)
    if r.returncode != 0:
        raise SystemExit(f"git diff 失败: {r.stderr.strip()}")
    return [ln.strip() for ln in r.stdout.splitlines() if ln.strip()]


def added_files(args):
    cmd = ["git", "-C", KEYMAP, "diff", "--name-only", "--diff-filter=A"] + args + ["--"] + TEST_PATHS
    r = sh(cmd)
    return [ln.strip() for ln in r.stdout.splitlines() if ln.strip()]


def test_ids_from_diff(diff_text):
    ids = []
    for m in re.finditer(r"TEST\s*\(\s*\"([^\"]+)\"", diff_text):
        if m.group(1) not in ids:
            ids.append(m.group(1))
    return ids


def load_approvals():
    out = []
    for path in sorted(glob.glob(os.path.join(APPROVAL_DIR, "*.json"))):
        try:
            data = json.load(open(path, encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as e:
            print(f"WARN: 审批文件无法解析: {path}: {e}")
            continue
        if not str(data.get("adjudication", "")).startswith("裁决-"):
            continue
        if not str(data.get("approved_by", "")).strip():
            continue
        out.append((path, data))
    return out


def covers(approval, path):
    files = approval.get("files") or []
    return any(path == f or path.endswith("/" + f) or f.endswith("/" + path) for f in files)


def main():
    ap = argparse.ArgumentParser(description="测试期望变更守卫")
    ap.add_argument("--staged", action="store_true", help="检查暂存区（默认工作区）")
    ap.add_argument("--diff", help="检查给定 patch 文件（用于回放历史事件）")
    args = ap.parse_args()

    if args.diff:
        diff_text = open(args.diff, encoding="utf-8", errors="replace").read()
        files = sorted(set(re.findall(r"^\+\+\+ b/(.+)$", diff_text, re.M)))
    else:
        diff_args = ["--cached"] if args.staged else []
        diff_text = git_diff(diff_args).stdout
        files = changed_files(diff_args)

    if not diff_text.strip():
        print("期望变更守卫：PASS（没有测试用例改动）")
        return 0

    added = [] if args.diff else added_files(["--cached"] if args.staged else [])
    modified = [f for f in files if f not in added]
    ids = test_ids_from_diff(diff_text)

    print("=" * 60)
    print("测试期望变更守卫（P0-3）")
    print(f"模式        : {'staged' if args.staged else ('patch' if args.diff else 'worktree')}")
    print(f"变更文件    : {len(files)}（新增 {len(added)} / 修改或删除 {len(modified)}）")
    if ids:
        print(f"涉及用例 ID : {', '.join(ids[:20])}{' ...' if len(ids) > 20 else ''}")

    if not modified:
        print("判定：PASS（只有新增测试，没有改既有期望）")
        return 0

    approvals = load_approvals()
    missing = []
    for path in modified:
        hit = [a for _, a in approvals if covers(a, path)]
        if not hit:
            missing.append(path)

    if missing:
        print("-" * 60)
        for path in missing:
            print(f"FAIL: 修改既有测试但没有审批: {path}")
        print("处理：")
        print("  1) 若确实是测试写错：在 测试/门禁/审批/ 下新增 JSON，")
        print("     写 adjudication、approved_by、files、test_ids、reason（引用 README 行号）。")
        print("  2) 若实现写错：不要改测试，改实现并让它变绿。")
        print("  3) 3dl 式“把红灯改成绿灯”的改动会被本守卫拒绝。")
        print("判定：FAIL")
        return 1

    print("-" * 60)
    for path in modified:
        hit = [a for _, a in approvals if covers(a, path)][0]
        print(f"OK: {path} ← {hit.get('adjudication')} / {hit.get('approved_by')}")
    print("判定：PASS（期望变更均有独立审批）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
