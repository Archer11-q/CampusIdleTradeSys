#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
CampusIdleTradeSys 自动化测试驱动
================================
用法：
    python3 test/run_tests.py                  # 运行 cases/ 下全部用例
    python3 test/run_tests.py --case v10_smoke # 只运行指定用例集
    python3 test/run_tests.py --exe /path/to/exe  # 指定可执行文件

说明：
- 每个用例 = 一段输入序列 + 断言关键词（expect_contains / expect_not_contains）
- 用例运行在隔离数据目录 test/data（程序 --data-dir 参数），不污染正式 data/
- 运行前自动清理 test/data，保证用例幂等可重复
- 退出码：全部通过 0，有失败 1
"""
import json
import os
import subprocess
import sys
import glob

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEST_DIR = os.path.join(PROJECT_ROOT, "test")
CASES_DIR = os.path.join(TEST_DIR, "cases")
TEST_DATA_DIR = os.path.join(TEST_DIR, "data")
DEFAULT_EXE = os.path.join(PROJECT_ROOT, "build", "CampusIdleTradeSys")


def find_exe(explicit):
    if explicit:
        if not os.path.isfile(explicit):
            sys.exit(f"[错误] 找不到可执行文件: {explicit}")
        return explicit
    candidates = [DEFAULT_EXE, DEFAULT_EXE + ".exe"]
    for c in candidates:
        if os.path.isfile(c):
            return c
    sys.exit(
        "[错误] 未找到可执行文件。请先构建：\n"
        "    cmake -S . -B build && cmake --build build -j\n"
        "或使用 --exe 指定路径。"
    )


def load_cases(pattern):
    files = sorted(glob.glob(os.path.join(CASES_DIR, "*.json")))
    if pattern:
        files = [f for f in files if pattern in os.path.basename(f)]
    if not files:
        sys.exit(f"[错误] 未找到匹配的用例文件（pattern={pattern}）")
    cases = []
    for f in files:
        with open(f, "r", encoding="utf-8") as fh:
            data = json.load(fh)
        for case in data.get("cases", []):
            case["_file"] = os.path.basename(f)
            cases.append(case)
    return cases


def run_one(exe, case):
    """运行单个用例，返回 (通过, 失败原因列表)"""
    # 每次运行前清空隔离数据目录，保证用例独立
    if os.path.isdir(TEST_DATA_DIR):
        for name in os.listdir(TEST_DATA_DIR):
            p = os.path.join(TEST_DATA_DIR, name)
            if os.path.isfile(p):
                os.remove(p)
    os.makedirs(TEST_DATA_DIR, exist_ok=True)

    # 写入预置数据文件（fixtures），用于查询类用例构造数据
    for fname, content in case.get("fixtures", {}).items():
        with open(os.path.join(TEST_DATA_DIR, fname), "w", encoding="utf-8") as fh:
            fh.write(content)

    input_seq = case.get("input", "")
    timeout = case.get("timeout", 20)
    try:
        proc = subprocess.run(
            [exe, "--data-dir", TEST_DATA_DIR],
            input=input_seq,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
        )
    except subprocess.TimeoutExpired:
        return False, ["执行超时（可能死循环或输入序列不完整）"]
    except Exception as e:  # noqa: BLE001
        return False, [f"执行异常: {e}"]

    output = proc.stdout + "\n" + proc.stderr
    fails = []
    for kw in case.get("expect_contains", []):
        if kw not in output:
            fails.append(f"缺少期望内容: {kw!r}")
    for kw in case.get("expect_not_contains", []):
        if kw in output:
            fails.append(f"不应出现内容: {kw!r}")

    # 运行后检查生成的数据文件
    post = case.get("post_check")
    if post:
        fpath = os.path.join(PROJECT_ROOT, post.get("file", ""))
        if not os.path.isfile(fpath):
            fails.append(f"运行后未生成文件: {post.get('file')}")
        else:
            with open(fpath, "r", encoding="utf-8", errors="replace") as fh:
                content = fh.read()
            for kw in post.get("expect_contains", []):
                if kw not in content:
                    fails.append(f"文件缺少内容: {kw!r}")

    return (not fails), fails


def main():
    args = sys.argv[1:]
    exe_path = None
    case_pattern = None
    i = 0
    while i < len(args):
        if args[i] == "--exe" and i + 1 < len(args):
            exe_path = args[i + 1]
            i += 2
        elif args[i] == "--case" and i + 1 < len(args):
            case_pattern = args[i + 1]
            i += 2
        else:
            sys.exit(f"[错误] 未知参数: {args[i]}")
    exe = find_exe(exe_path)
    cases = load_cases(case_pattern)

    print(f"可执行文件: {exe}")
    print(f"用例数: {len(cases)}")
    print("-" * 70)

    passed = 0
    failed = 0
    for case in cases:
        name = f"[{case['_file']}] {case.get('name', '?')}"
        ok, reasons = run_one(exe, case)
        if ok:
            passed += 1
            print(f"  PASS  {name}")
        else:
            failed += 1
            print(f"  FAIL  {name}")
            for r in reasons:
                print(f"        - {r}")

    print("-" * 70)
    print(f"结果: {passed} 通过, {failed} 失败, 共 {len(cases)} 条")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
