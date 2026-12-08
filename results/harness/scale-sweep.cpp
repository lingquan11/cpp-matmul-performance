// C0 规模扫描与 SIMD 测量的计时框架。[ai] 样板：本文件不含 kernel，kernel 来自零醛写的 results/src/large-matrix.hpp。
//
// 构建（x64 Native Tools Command Prompt，仓库根目录；平时用 results\scripts\run-scale-sweep.bat）：
//   cl /nologo /std:c++17 /O2 /EHsc /utf-8 results\harness\scale-sweep.cpp /Fe:build\scale-sweep-default.exe
//   cl /nologo /std:c++17 /O2 /EHsc /utf-8 /arch:AVX2 results\harness\scale-sweep.cpp /Fe:build\scale-sweep-avx2.exe
//   g++ -std=c++17 -O2 -mavx2 results/harness/scale-sweep.cpp -o scale-sweep    （CI 只编译、只测参数校验，不计时）
//   MSVC 不加 /arch:AVX2 也能编译 AVX2 intrinsic，所以 default 构建里的 ikj_avx2 照样跑 256 位指令；
//   default 与 avx2 两个构建的差别只在编译器自己生成的代码（ikj、blocked 的自动向量化）。
//
// 用法：scale-sweep --n N --algo {ikj,blocked,ikj_avx2} [--block B] [--runs R] --out CSV
//   --n      1..2048（large-matrix.hpp 的约定上限）
//   --block  只给 blocked，正整数；大于 n 时退化为单块（见 large-matrix.hpp 的前置条件）
//   --runs   正式样本数，默认 5（campaign.md 统一约定），1..100
//
// 计时口径（campaign.md 统一约定）：每次进程先预热 1 次，再正式计时 --runs 次。
//   计时只包住一次 kernel 调用；kernel 内部会清零 C，所以清零算进计时。初始化、校验、写文件都不计时。
// 校验：只用预热那次的结果校验一次。n ≤ 512 对照本文件里的朴素 ijk，更大时对照 matmul_ikj。
//   algo 本身是 ikj 且 n > 512 时没有独立参照，check 记为 self（ikj 的正确性由 large-matrix-correctness 覆盖）。
//   校验不通过：不写 CSV，退出码 3。
// CSV：n,algorithm,build,block,sample,ms,gops,check。文件不存在先写表头，存在就追加。
//   build：default = 没有 __AVX2__；avx2 = 编译器定义了 __AVX2__（MSVC /arch:AVX2 或 g++ -mavx2）。
//   block：非分块算法写 0。gops = 2·n³ / 耗时（int 运算，不叫 GFLOPS）。
// 退出码：0 成功；2 参数错误；3 校验失败；4 写文件失败。

#include "../src/large-matrix.hpp"

#include <chrono>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

#if defined(__AVX2__)
constexpr const char* kBuild = "avx2";
#else
constexpr const char* kBuild = "default";
#endif

constexpr int kMaxN = 2048;
constexpr int kNaiveRefMaxN = 512;

struct Options {
    int n = 0;
    std::string algo;
    int block = 0;
    int runs = 5;
    std::string out;
};

void usage() {
    std::cerr << "用法: scale-sweep --n N(1..2048) --algo {ikj,blocked,ikj_avx2} [--block B] [--runs R(1..100)] --out CSV\n";
}

bool parse_positive(const std::string& s, int& value) {
    if (s.empty() || s.size() > 9) return false;
    for (char ch : s) {
        if (ch < '0' || ch > '9') return false;
    }
    value = std::stoi(s);
    return value > 0;
}

// 返回 true 表示参数合法。任何错误都在分配内存和写文件之前发现。
bool parse_args(int argc, char** argv, Options& opt) {
    for (int i = 1; i < argc; ++i) {
        const std::string key = argv[i];
        if (i + 1 >= argc) return false;
        const std::string value = argv[++i];
        if (key == "--n") {
            if (!parse_positive(value, opt.n)) return false;
        } else if (key == "--algo") {
            opt.algo = value;
        } else if (key == "--block") {
            if (!parse_positive(value, opt.block)) return false;
        } else if (key == "--runs") {
            if (!parse_positive(value, opt.runs)) return false;
        } else if (key == "--out") {
            opt.out = value;
        } else {
            return false;
        }
    }
    if (opt.n < 1 || opt.n > kMaxN || opt.out.empty() || opt.runs > 100) return false;
    if (opt.algo == "blocked") return opt.block > 0;
    if (opt.algo == "ikj" || opt.algo == "ikj_avx2") return opt.block == 0;
    return false;
}

// 校验用的独立参照：朴素 ijk。只在 n ≤ 512 时使用。
void reference_naive_ijk(const std::vector<int>& A, const std::vector<int>& B, std::vector<int>& C, int n) {
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int sum = 0;
            for (int k = 0; k < n; ++k) sum += A[i * n + k] * B[k * n + j];
            C[i * n + j] = sum;
        }
    }
}

void run_kernel(const Options& opt, const std::vector<int>& A, const std::vector<int>& B, std::vector<int>& C) {
    if (opt.algo == "ikj") {
        matmul_ikj(A, B, C, opt.n);
    } else if (opt.algo == "ikj_avx2") {
        matmul_ikj_avx2(A, B, C, opt.n);
    } else {
        matmul_blocked(A, B, C, opt.n, opt.block);
    }
}

}  // namespace

int main(int argc, char** argv) {
    Options opt;
    if (!parse_args(argc, argv, opt)) {
        usage();
        return 2;
    }
    const int n = opt.n;
    const std::size_t total = static_cast<std::size_t>(n) * static_cast<std::size_t>(n);
    std::vector<int> A(total), B(total), C(total), ref(total);
    fill_inputs(A, B, n);

    // 预热 1 次，同时拿它的结果做唯一一次校验。
    run_kernel(opt, A, B, C);
    std::string check;
    if (n <= kNaiveRefMaxN) {
        reference_naive_ijk(A, B, ref, n);
        check = "pass-vs-naive";
    } else if (opt.algo != "ikj") {
        matmul_ikj(A, B, ref, n);
        check = "pass-vs-ikj";
    } else {
        ref = C;
        check = "self";
    }
    for (std::size_t idx = 0; idx < total; ++idx) {
        if (C[idx] != ref[idx]) {
            std::cerr << "校验失败: algo=" << opt.algo << " n=" << n << " 第一个不一致的位置 ("
                      << idx / static_cast<std::size_t>(n) << ", " << idx % static_cast<std::size_t>(n)
                      << ") 期望 " << ref[idx] << " 实际 " << C[idx] << "。不写 CSV。\n";
            return 3;
        }
    }

    // 正式计时。每个样本后读一次 C，避免编译器把结果当成没人用。
    std::vector<double> ms(static_cast<std::size_t>(opt.runs));
    long long sink = 0;
    for (int s = 0; s < opt.runs; ++s) {
        const auto t0 = std::chrono::steady_clock::now();
        run_kernel(opt, A, B, C);
        const auto t1 = std::chrono::steady_clock::now();
        ms[static_cast<std::size_t>(s)] = std::chrono::duration<double, std::milli>(t1 - t0).count();
        sink += C[static_cast<std::size_t>(s) % total];
    }

    bool need_header = true;
    {
        std::ifstream probe(opt.out);
        need_header = !probe.good();
    }
    std::ofstream csv(opt.out, std::ios::app);
    if (!csv) {
        std::cerr << "无法写入: " << opt.out << "\n";
        return 4;
    }
    if (need_header) csv << "n,algorithm,build,block,sample,ms,gops,check\n";
    const double ops = 2.0 * static_cast<double>(n) * static_cast<double>(n) * static_cast<double>(n);
    for (int s = 0; s < opt.runs; ++s) {
        const double t = ms[static_cast<std::size_t>(s)];
        char line[256];
        std::snprintf(line, sizeof line, "%d,%s,%s,%d,%d,%.3f,%.3f,%s\n", n, opt.algo.c_str(), kBuild, opt.block,
                      s + 1, t, ops / (t * 1e-3) / 1e9, check.c_str());
        csv << line;
    }
    if (!csv) {
        std::cerr << "写入失败: " << opt.out << "\n";
        return 4;
    }
    std::cout << "ok: n=" << n << " algo=" << opt.algo << " build=" << kBuild << " block=" << opt.block
              << " runs=" << opt.runs << " check=" << check << " (sink=" << sink << ")\n";
    return 0;
}
