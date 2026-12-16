#!/usr/bin/env python3
"""[ai] 规模扫描 / SIMD 测量作图：读 scale-sweep 的 CSV，画 GOPS 随 n 变化的折线。

只读 CSV，不运行计时程序，不改原始数据。
按 (algorithm, build, block, n) 分组，取 ms 的中位数（campaign.md 约定：正式 5 次取中位数），
GOPS = 2·n³ / 中位耗时（int 运算，不叫 GFLOPS）。
check 列不是 pass-vs-naive / pass-vs-ikj / self 的行会被报告出来。

用法：python results/scripts/plot-scale-sweep.py <CSV> [--output-dir 目录] [--title 标题]
输出：<目录>/gops-vs-n.png 和 <目录>/medians.csv（目录默认是 CSV 所在目录）；终端打印中位数表。
"""

from __future__ import annotations

import argparse
import csv
import statistics
import sys
from collections import defaultdict
from pathlib import Path

OK_CHECKS = {"pass-vs-naive", "pass-vs-ikj", "self"}
FIELDS = ["n", "algorithm", "build", "block", "sample", "ms", "gops", "check"]
CJK_FONTS = ("Microsoft YaHei", "SimHei", "DengXian", "Noto Sans CJK SC", "Source Han Sans SC", "WenQuanYi Micro Hei")


def load(path: Path) -> dict[tuple[str, str, int, int], list[float]]:
    groups: dict[tuple[str, str, int, int], list[float]] = defaultdict(list)
    with path.open(newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        if reader.fieldnames != FIELDS:
            sys.exit(f"表头不对：{reader.fieldnames}，应为 {FIELDS}")
        for row in reader:
            if row["check"] not in OK_CHECKS:
                print(f"警告：check={row['check']}：{row}", file=sys.stderr)
            key = (row["algorithm"], row["build"], int(row["block"]), int(row["n"]))
            groups[key].append(float(row["ms"]))
    if not groups:
        sys.exit(f"{path} 里没有数据行")
    return groups


def label(algo: str, build: str, block: int) -> str:
    name = f"{algo} b={block}" if block else algo
    return f"{name} [{build}]"


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("csv", type=Path)
    ap.add_argument("--output-dir", type=Path, default=None)
    ap.add_argument("--title", default="GOPS vs n")
    args = ap.parse_args()

    groups = load(args.csv)
    out_dir = args.output_dir or args.csv.parent
    out_dir.mkdir(parents=True, exist_ok=True)

    rows = []
    for (algo, build, block, n), samples in sorted(groups.items(), key=lambda kv: (kv[0][0], kv[0][1], kv[0][2], kv[0][3])):
        med = statistics.median(samples)
        gops = 2.0 * n**3 / (med * 1e-3) / 1e9
        rows.append({"algorithm": algo, "build": build, "block": block, "n": n,
                     "samples": len(samples), "median_ms": f"{med:.3f}", "gops": f"{gops:.3f}"})

    with (out_dir / "medians.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(rows)

    print(f"{'algorithm':<10} {'build':<8} {'block':>5} {'n':>5} {'样本':>4} {'中位 ms':>12} {'GOPS':>9}")
    for r in rows:
        print(f"{r['algorithm']:<10} {r['build']:<8} {r['block']:>5} {r['n']:>5} {r['samples']:>4} {r['median_ms']:>12} {r['gops']:>9}")
        if r["samples"] != 5:
            print(f"  注意：这一组有 {r['samples']} 个样本，约定是 5 个", file=sys.stderr)

    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib import font_manager

    # 默认字体 DejaVu 没有中文字形；按官方文档的做法把系统里的中文字体排在 font.family 最前面，sans-serif 兜底
    available = set(font_manager.fontManager.get_font_names())
    cjk = [name for name in CJK_FONTS if name in available]
    if cjk:
        matplotlib.rcParams["font.family"] = [cjk[0], "sans-serif"]
    else:
        print(f"警告：没找到中文字体（{', '.join(CJK_FONTS)}），图中中文会缺字", file=sys.stderr)

    series: dict[str, list[tuple[int, float]]] = defaultdict(list)
    for r in rows:
        series[label(r["algorithm"], r["build"], r["block"])].append((r["n"], float(r["gops"])))
    fig, ax = plt.subplots(figsize=(7, 4.5))
    for name, pts in sorted(series.items()):
        pts.sort()
        ax.plot([p[0] for p in pts], [p[1] for p in pts], marker="o", label=name)
    ns = sorted({r["n"] for r in rows})
    ax.set_xscale("log", base=2)
    ax.set_xticks(ns)
    ax.set_xticklabels([str(n) for n in ns])
    ax.set_xlabel("n")
    ax.set_ylabel("Median GOPS")
    ax.set_title(args.title)
    ax.grid(True, alpha=0.3)
    ax.legend()
    fig.tight_layout()
    png = out_dir / "gops-vs-n.png"
    fig.savefig(png, dpi=150)
    print(f"图：{png}\n中位数表：{out_dir / 'medians.csv'}")


if __name__ == "__main__":
    main()
