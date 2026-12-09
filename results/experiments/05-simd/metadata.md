# C0-H04 测量条件（metadata）

- 日期：2026-12-08（测量在本文件写入前完成）
- 机器：Intel(R) Core(TM) Ultra 7 255HX（20 逻辑处理器，Coreinfo v4.02 查得 P 核位于逻辑处理器 0、1、6、7、8、9 等）
- 编译器：Microsoft (R) C/C++ Optimizing Compiler Version 19.51.36260 for x64（Visual Studio 2026 Developer Command Prompt v18.11.1，vcvars64.bat 初始化 x64 环境）

## 构建命令（results/harness/scale-sweep.cpp，经 run-scale-sweep.bat）

- default 构建：`cl /nologo /std:c++17 /O2 /EHsc /utf-8 results\harness\scale-sweep.cpp /Fe:build\scale-sweep-default.exe`
- avx2 构建：`cl /nologo /std:c++17 /O2 /EHsc /utf-8 /arch:AVX2 results\harness\scale-sweep.cpp /Fe:build\scale-sweep-avx2.exe`

## 运行命令

- 第 1 次：环境变量 `ALGOS=ikj`、`BUILDS=default avx2`、`N_LIST=512 1024 2048`、`RUNS=5`，执行 `results\scripts\run-scale-sweep.bat results\experiments\05-simd\scale-sweep.csv 1`
- 第 2 次：环境变量 `ALGOS=ikj_avx2`、`BUILDS=avx2`、其余相同，执行同一脚本、同一 CSV（追加）
- 每个配置单独进程：`start /b /wait /high /affinity 1`（掩码 1 = 逻辑处理器 0，Coreinfo 标为 P-CORE）

## 测量条件与口径（campaign.md 统一约定）

- 电源：已接电源（PowerLine=Online），Windows 电源方案「高性能」（GUID 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c）
- 电源模式：测量时只记录了电源方案，没有记录电源模式。19:07–19:17 在同一「高性能」方案下复查：PowerGetEffectiveOverlayScheme 返回全 0（生效的覆盖为无）；注册表 ActiveOverlayAcPowerScheme 里的 961cc777-2547-4f9d-8174-7d86181b8a7a（Microsoft Q&A 中对应「最佳能效」）只是保存值，没有生效。campaign 约定的「最佳性能」模式本次没有逐字执行
- Legion 散热模式（Fn+Q）：测量时未记录，事后无法确认。复查时临时切到「平衡」并设「最佳性能」，生效覆盖仍是「最佳能效」，原因未查明；已恢复原设置
- 补测：零醛决定不补测（2026-12-08）
- 绑核掩码：1（十六进制，逻辑处理器 0，P 核）
- 每配置：预热 1 次（框架内，不计时样本），正式 5 次，取中位数（作图脚本统计）
- 计时范围：只包一次 kernel 调用（kernel 内部清零 C 计入）；初始化、校验、写文件不计时
- 校验（每次进程只校验预热那一次）：n≤512 对照朴素 ijk（pass-vs-naive）；ikj_avx2 在 n>512 对照 ikj（pass-vs-ikj）；ikj 在 n>512 无独立参照记 self。本轮 9 个配置校验全部 ok
- GOPS = 2·n³ / 中位耗时（int 运算）
- 预测文件 results/experiments/05-simd/prediction.md 已于测量前单独提交（commit 16c8400）

## 数据核对（Claude，2026-12-08 19:07）

- 45 行、9 组，每组样本 1–5 连续，check 全部合法；每行 gops 与 2·n³/ms 一致；medians.csv 由 CSV 重新计算，逐项一致
- 样本离散 (max−min)/中位数：n ≤ 1024 各组 ≤ 7.8%；n = 2048 三组为 17.4%（ikj default）、44.7%（ikj avx2，第 5 个样本 2087.508 ms，其余 1419.866–1564.202 ms）、26.6%（ikj_avx2）
- 运行时的终端输出没有单独保存，原始数据以 scale-sweep.csv 为准

## 产物

- 原始数据：scale-sweep.csv（表头 + 45 行 = 9 配置 × 5 样本）
- 中位数表：medians.csv（9 行）
- 图：gops-vs-n.png（plot-scale-sweep.py 生成。第一次出图中文缺字；脚本在 e0e00d3 加了中文字体回退后，15:25 从同一 CSV 重新生成，中文正常，medians.csv 数值不变）
- 向量化报告：vec-report-o2.txt、vec-report-avx2.txt；汇编：asm/large-matrix-o2.asm、asm/large-matrix-avx2.asm
