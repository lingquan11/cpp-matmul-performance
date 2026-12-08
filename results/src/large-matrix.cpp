// [ai] 向量化报告入口：results\scripts\vec-report.bat 默认编译这个文件，看 large-matrix.hpp 里各个内层循环有没有被向量化。
// 只把零醛写的 kernel 各调用一次并打印校验和，不计时。kernel 本体在 large-matrix.hpp。
// 用法：large-matrix [n=256，1..2048] [b=64]
// 退出码：0 两个 kernel 结果一致；1 不一致；2 参数错误。

#include "large-matrix.hpp"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

long long checksum(const std::vector<int>& C) {
    long long s = 0;
    for (std::size_t i = 0; i < C.size(); ++i) s += static_cast<long long>(C[i]) * static_cast<long long>(i % 7 + 1);
    return s;
}

}  // namespace

int main(int argc, char** argv) {
    const int n = argc > 1 ? std::atoi(argv[1]) : 256;
    const int b = argc > 2 ? std::atoi(argv[2]) : 64;
    if (n < 1 || n > 2048 || b < 1) {
        std::fprintf(stderr, "用法: large-matrix [n=256，1..2048] [b=64]\n");
        return 2;
    }
    const std::size_t total = static_cast<std::size_t>(n) * static_cast<std::size_t>(n);
    std::vector<int> A(total), B(total), C(total);
    fill_inputs(A, B, n);

    matmul_ikj(A, B, C, n);
    const long long s_ikj = checksum(C);
    matmul_blocked(A, B, C, n, b);
    const long long s_blocked = checksum(C);

    std::printf("n=%d b=%d ikj=%lld blocked=%lld %s\n", n, b, s_ikj, s_blocked, s_ikj == s_blocked ? "match" : "MISMATCH");
    return s_ikj == s_blocked ? 0 : 1;
}
