#include "../src/large-matrix.hpp"

#include <cstddef>
#include <iostream>
#include <vector>

namespace {

// 独立朴素 ijk 实现，仅作为小 n 组的标准答案
void matmul_naive_ijk(const std::vector<int>& A, const std::vector<int>& B, std::vector<int>& C, int n) {
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int sum = 0;
            for (int k = 0; k < n; ++k) {
                sum += A[i * n + k] * B[k * n + j];
            }
            C[i * n + j] = sum;
        }
    }
}

bool check_equal(const std::vector<int>& expected, const std::vector<int>& actual, int n, const char* tag) {
    const std::size_t total = static_cast<std::size_t>(n) * static_cast<std::size_t>(n);
    for (std::size_t idx = 0; idx < total; ++idx) {
        if (expected[idx] != actual[idx]) {
            const int i = static_cast<int>(idx / static_cast<std::size_t>(n));
            const int j = static_cast<int>(idx % static_cast<std::size_t>(n));
            std::cout << "FAIL [" << tag << "] first mismatch at (" << i << ", " << j
                      << "): expected=" << expected[idx] << ", actual=" << actual[idx] << "\n";
            return false;
        }
    }
    return true;
}

struct TestCase {
    int n;
    int b;
};

}  // namespace

int main() {
    int failed_count = 0;

    // 小 n 组（n <= 512，按 n 升序排列，便于同一 n 下只验一次 ikj vs naive）
    const std::vector<TestCase> small_cases = {
        {1, 1},
        {1, 4},
        {16, 4},
        {37, 8},
        {64, 100},
        {128, 32},
        {512, 64},
    };

    int last_n = -1;
    std::vector<int> A;
    std::vector<int> B;
    std::vector<int> C_naive;
    std::vector<int> C_ikj;
    std::vector<int> C_blocked;

    for (const auto& tc : small_cases) {
        const std::size_t total = static_cast<std::size_t>(tc.n) * static_cast<std::size_t>(tc.n);

        if (tc.n != last_n) {
            A.resize(total);
            B.resize(total);
            C_naive.resize(total);
            C_ikj.resize(total);
            C_blocked.resize(total);

            fill_inputs(A, B, tc.n);
            matmul_naive_ijk(A, B, C_naive, tc.n);
            matmul_ikj(A, B, C_ikj, tc.n);

            if (check_equal(C_naive, C_ikj, tc.n, "small: ikj vs naive")) {
                std::cout << "PASS [small: ikj vs naive] n=" << tc.n << "\n";
            } else {
                ++failed_count;
            }
            last_n = tc.n;
        }

        matmul_blocked(A, B, C_blocked, tc.n, tc.b);
        if (check_equal(C_naive, C_blocked, tc.n, "small: blocked vs naive")) {
            std::cout << "PASS [small: blocked vs naive] n=" << tc.n << ", b=" << tc.b << "\n";
        } else {
            ++failed_count;
        }
    }

    // 大 n 组（n > 512，以 ikj 为标准校验 blocked）
    const std::vector<TestCase> large_cases = {
        {1000, 64},
        {1024, 64},
    };

    for (const auto& tc : large_cases) {
        const std::size_t total = static_cast<std::size_t>(tc.n) * static_cast<std::size_t>(tc.n);
        A.resize(total);
        B.resize(total);
        C_ikj.resize(total);
        C_blocked.resize(total);

        fill_inputs(A, B, tc.n);
        matmul_ikj(A, B, C_ikj, tc.n);
        matmul_blocked(A, B, C_blocked, tc.n, tc.b);

        if (check_equal(C_ikj, C_blocked, tc.n, "large: blocked vs ikj")) {
            std::cout << "PASS [large: blocked vs ikj] n=" << tc.n << ", b=" << tc.b << "\n";
        } else {
            ++failed_count;
        }
    }


    // AVX2 组（以 ikj 为标准校验 matmul_ikj_avx2）
    const std::vector<int> avx2_cases = {
        5,     // n < 8：纯尾段，主段不执行
        39,    // 8*4 + 7：尾段 7 个元素
        64,    // 8*8：刚好 8 的倍数，无尾段
        1001,  // 8*125 + 1：大尺寸，尾段仅 1 个元素
    };

    std::vector<int> C_avx2;

    for (int n : avx2_cases) {
        const std::size_t total = static_cast<std::size_t>(n) * static_cast<std::size_t>(n);
        A.resize(total);
        B.resize(total);
        C_ikj.resize(total);
        C_avx2.resize(total);

        fill_inputs(A, B, n);
        matmul_ikj(A, B, C_ikj, n);
        matmul_ikj_avx2(A, B, C_avx2, n);

        if (check_equal(C_ikj, C_avx2, n, "avx2: ikj_avx2 vs ikj")) {
            std::cout << "PASS [avx2: ikj_avx2 vs ikj] n=" << n << "\n";
        } else {
            ++failed_count;
        }
    }

    std::cout << "Summary: failed=" << failed_count << "\n";
    return failed_count == 0 ? 0 : 1;
}
