#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
批量运行 PC 模拟器里的所有示例，并把日志保存到 logs/ 目录。

用法（在仓库根目录执行）：

    python tools/run_examples.py --list          # 列出所有可用的示例
    python tools/run_examples.py                 # 依次运行全部示例
    python tools/run_examples.py 07 09 15        # 只运行编号 07 / 09 / 15
    python tools/run_examples.py --no-log        # 只在屏幕上打印，不写文件

说明：
  * 可执行文件在 pc_sim/bin/ 下，先运行 pc_sim/build.bat 或 CMake 生成它们；
  * 每个示例会自己跑满设定的模拟时长并退出，这里再额外加一个超时保护；
  * 依赖只有 Python 标准库，不需要 pip 安装任何东西。
"""

import argparse
import subprocess
import sys
import time
from pathlib import Path

# 仓库根目录 = 本文件所在目录的上一级
ROOT = Path(__file__).resolve().parent.parent
BIN_DIR = ROOT / "pc_sim" / "bin"
LOG_DIR = ROOT / "logs"

# 单个示例最多允许跑多少真实秒（模拟器自带退出机制，这只是兜底）
DEFAULT_TIMEOUT_S = 60


def find_examples():
    """返回 [(编号, 名称, 路径)]，按编号排序。"""
    if not BIN_DIR.is_dir():
        return []

    result = []
    for path in sorted(BIN_DIR.glob("*.exe")):
        stem = path.stem
        # 目录命名形如 02_hello / 15_robot_controller
        parts = stem.split("_", 1)
        number = parts[0] if parts and parts[0].isdigit() else "zz"
        result.append((number, stem, path))
    return sorted(result, key=lambda item: (item[0], item[1]))


def run_one(number, name, path, save_log, timeout_s):
    """运行一个示例，返回 (是否成功, 耗时秒, 输出文本)。"""
    print(f"\n{'=' * 72}\n  [{number}] {name}\n{'=' * 72}")

    started = time.time()
    try:
        proc = subprocess.run(
            [str(path)],
            cwd=str(BIN_DIR),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=timeout_s,
            check=False,
        )
        # 示例是英文字符串输出，用 utf-8 解码并容忍少量非法字节
        text = proc.stdout.decode("utf-8", errors="replace")
        ok = proc.returncode == 0
    except subprocess.TimeoutExpired as exc:
        text = (exc.stdout or b"").decode("utf-8", errors="replace")
        text += f"\n[TOOLS] TIMEOUT after {timeout_s}s\n"
        ok = False
    except OSError as exc:
        text = f"[TOOLS] failed to start: {exc}\n"
        ok = False

    elapsed = time.time() - started
    print(text, end="" if text.endswith("\n") else "\n")
    print(f"  -> {'OK' if ok else 'FAILED'}, wall time {elapsed:.1f}s")

    if save_log:
        LOG_DIR.mkdir(parents=True, exist_ok=True)
        log_file = LOG_DIR / f"{name}.log"
        log_file.write_text(text, encoding="utf-8")
        print(f"  -> log saved to {log_file.relative_to(ROOT)}")

    return ok, elapsed, text


def main():
    parser = argparse.ArgumentParser(
        description="Run FreeRTOS tutorial examples and optionally save their logs."
    )
    parser.add_argument(
        "chapters", nargs="*", help="chapter numbers to run, e.g. 07 09 15 (default: all)"
    )
    parser.add_argument("--list", action="store_true", help="list examples and exit")
    parser.add_argument("--no-log", action="store_true", help="do not write logs/ files")
    parser.add_argument(
        "--timeout", type=int, default=DEFAULT_TIMEOUT_S,
        help=f"per-example timeout in seconds (default {DEFAULT_TIMEOUT_S})",
    )
    args = parser.parse_args()

    examples = find_examples()
    if not examples:
        print(f"[TOOLS] No exe found in {BIN_DIR}.")
        print("[TOOLS] Build them first:  cd pc_sim && build.bat")
        return 1

    if args.list:
        print(f"Found {len(examples)} example(s) in {BIN_DIR}:")
        for number, name, _ in examples:
            print(f"  [{number}] {name}")
        return 0

    if args.chapters:
        wanted = {c.zfill(2) for c in args.chapters}
        selected = [e for e in examples if e[0] in wanted]
        missing = wanted - {e[0] for e in selected}
        if missing:
            print(f"[TOOLS] WARNING: chapter(s) not found: {', '.join(sorted(missing))}")
    else:
        selected = examples

    if not selected:
        print("[TOOLS] Nothing to run.")
        return 1

    print(f"[TOOLS] Running {len(selected)} example(s); logs -> {LOG_DIR if not args.no_log else 'disabled'}")
    failed = []
    for number, name, path in selected:
        ok, _, _ = run_one(number, name, path, not args.no_log, args.timeout)
        if not ok:
            failed.append(name)

    print(f"\n[TOOLS] Done: {len(selected) - len(failed)}/{len(selected)} succeeded.")
    if failed:
        print("[TOOLS] Failed: " + ", ".join(failed))
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
