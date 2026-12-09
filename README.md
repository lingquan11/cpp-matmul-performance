# cpp-matmul-performance

Matrix multiplication in C++: loop order, blocking and SIMD, measured on a laptop CPU.

用 C++ 矩阵乘法学习访存与局部性：6 章从手算一个元素走到 SIMD，每一步都有正确性校验和计时数据。测量环境 Windows / Intel Core Ultra 7 255HX / Release x64，数字只代表这台机器；复现：`bash results/tests/smoke.sh`。学习方式见 [AGENTS.md](AGENTS.md)，当前位置见 [STATE](start/STATE.md)，学习过程见 [journey/](journey/README.md)。

## 章节总览
| 章节 | 主题 | 用时 | 难度 | 前置 | 成果 |
|---|---|---|---|---|---|
| [第 1 章](01-baseline/) | 正确性与测量 | 已记录 3h | ★☆☆ | C++ 基础 | 校验与计时方法 |
| [第 2 章](02-loop-order/) | 循环顺序与缓存局部性 | 已记录 1h | ★★☆ | 第 1 章 | [实验 01](results/experiments/01-loop-order/) |
| [第 3 章](03-blocking/) | 分块与编译选项 | 未记录 | ★★☆ | 第 2 章 | [实验 02](results/experiments/02-blocking/)、[03](results/experiments/03-compiler-flags/) |
| [第 4 章](04-perf-diagnosis/) | 性能诊断与规模扫描 | 已记录 5h + 计划 9.5h | ★★★ | 第 3 章 | 实验 04（C0 中产出） |
| [第 5 章](05-simd/) | SIMD 与向量化 | 计划 6h | ★★★ | 第 4 章 | 实验 05（C0 中产出） |
| [第 6 章](06-summary/) | 总结与 v1.0 | 计划 3h | ★★☆ | 第 4、5 章 | v1.0 Release |

## 学习进度
<!-- progress:start -->
```
当前战役 C0 cpp-matmul 收尾 v1.0 · 截止 2026-12-06
  阅读 ████░░░░░░░░░░░░░░░░  20%  1/4 项完成 · 已用 4h / 计划 5h
  编程 ████████████████████ 100%  2/2 项完成 · 已用 3h / 计划 5h
  动手 █████░░░░░░░░░░░░░░░  24%  2/5 项完成 · 已用 2.7h / 计划 8.5h
当前阅读 无。C0-R03 SIMD Parallelism 已读完（2026-12-08）；本轮 SIMD 收尾计划里 R01、R02、R04 暂不读（主教材全程只用 Algorithmica）
当前编程任务 无。C0 编程栏 P01、P02 均已通过（2026-12-08，CI 绿）
当前动手任务 无。C0-H04 已完成（2026-12-08，结果在 `results/experiments/05-simd/`）；本轮 SIMD 收尾计划里 H02、H03、H05 暂不做
最近学习 2026-12-08
```
<!-- progress:end -->

## 学习成果
<!-- results:start -->
| # | 做了什么 | 结论 | 目录 |
|---|---|---|---|
| 01 | 循环顺序 ijk vs ikj | `ikj` 快 6.85–9.38 倍（n = 64–256，中位数） | [experiments/01-loop-order](results/experiments/01-loop-order/) |
| 02 | 分块 b = 16 / 32 / 64 | n = 128、256 时分块比 `ikj` 慢 11–60%；n = 64、b = 64 基本持平 | [experiments/02-blocking](results/experiments/02-blocking/) |
| 03 | 编译选项 /O2 vs /Od | `/O2` 下分块仍慢于 `ikj`；`/Od` 下 n = 256 的 `ikj` 从约 1.3 ms 变为 22.8–24.8 ms | [experiments/03-compiler-flags](results/experiments/03-compiler-flags/) |
| 05 | SIMD：ikj `/O2`、`/O2 /arch:AVX2` 与手写 AVX2（n = 512–2048） | 手写版 ÷ `/O2` 版实测为 1.20x（512）、1.18x（1024）、1.12x（2048），远低于 8 倍，且三档均慢于编译器自动向量化的 `ikj (/O2 /arch:AVX2)` | [experiments/05-simd](results/experiments/05-simd/) |
<!-- results:end -->
