# 学习成果

<!-- results:start -->
| # | 做了什么 | 结论 | 目录 |
|---|---|---|---|
| 01 | 循环顺序 ijk vs ikj | `ikj` 快 6.85–9.38 倍（n = 64–256，中位数） | [experiments/01-loop-order](experiments/01-loop-order/) |
| 02 | 分块 b = 16 / 32 / 64 | n = 128、256 时分块比 `ikj` 慢 11–60%；n = 64、b = 64 基本持平 | [experiments/02-blocking](experiments/02-blocking/) |
| 03 | 编译选项 /O2 vs /Od | `/O2` 下分块仍慢于 `ikj`；`/Od` 下 n = 256 的 `ikj` 从约 1.3 ms 变为 22.8–24.8 ms | [experiments/03-compiler-flags](experiments/03-compiler-flags/) |
| 05 | SIMD：ikj `/O2`、`/O2 /arch:AVX2` 与手写 AVX2（n = 512–2048） | 手写版 ÷ `/O2` 版实测为 1.20x（512）、1.18x（1024）、1.12x（2048），远低于 8 倍，且三档均慢于编译器自动向量化的 `ikj (/O2 /arch:AVX2)` | [experiments/05-simd](experiments/05-simd/) |
<!-- results:end -->

进行中：04 规模扫描（n 到 2048），见 [战役 C0](../start/campaigns/c0-cpp-wrapup/campaign.md)。

## 复现
```bash
bash results/tests/smoke.sh
```
编译全部程序并运行分块正确性测试（不运行计时）。中位数可以用 `python3 results/scripts/summarize-medians.py` 从 CSV 重算。

## 目录
- `src/`：矩阵乘法程序
- `tests/`：正确性测试
- `experiments/`：一个实验一个目录（README + data/ + 图）
- `scripts/`：汇总、作图脚本和向量化报告脚本（`vec-report.bat`）
