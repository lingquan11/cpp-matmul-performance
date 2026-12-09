# STATE（≤ 30 行；三个小节各自维护）

- 更新：2026-12-08
- 战役：C0 cpp-matmul 收尾（截止 2026-12-06）→ [campaign.md](campaigns/c0-cpp-wrapup/campaign.md)

## 阅读（Muse 记录）
- 当前阅读：无。C0-R03 SIMD Parallelism 已读完（2026-12-08）；本轮 SIMD 收尾计划里 R01、R02、R04 暂不读（主教材全程只用 Algorithmica）
- 下一步：按推荐顺序，下一篇未读是 C0-R01 External Memory；开始读时对 Muse 说"在读 C0-R01"

## 编程（GPT 维护）
- 当前编程任务：无。C0 编程栏 P01、P02 均已通过（2026-12-08，CI 绿）
- 上次停在哪：2026-12-08 P02 手写 AVX2 版 ikj 测试通过；计时框架已接上 `--algo ikj_avx2`，供 C0-H04 测量
- 下一步：C0 没有剩余编程任务；下一个编程任务是 C1-P01（AI-Infra-Learning 仓库）
- 卡点：—

## 动手（Muse 维护）
- 当前动手任务：C0-H04 向量化报告与 SIMD 测量（进行中：报告、汇编、测量数据已入库，待我写 README 解读）→ [h04-simd.md](campaigns/c0-cpp-wrapup/h04-simd.md)
- 环境：Windows，Core Ultra 7 255HX；L1D 48/32 KB、L2 3/4 MB、L3 30 MB（Coreinfo 实测）；VS 2026，MSVC 19.51（编译须加 `/utf-8`）；Python 3.13.5 + matplotlib（详见 `results/hw/environment.md`）
- 待解决：n ≤ 256 时分块为什么比 ikj 慢（H02 预测，H03 验证）；MSVC `/O2` 有没有自动向量化 ikj（H04）
