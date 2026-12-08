#pragma once

#include <algorithm>
#include <immintrin.h>
#include <vector>

// 前置条件：调用方保证 A.size() == n * n, B.size() == n * n，函数内只覆写不改大小。
inline void fill_inputs(std::vector<int>& A, std::vector<int>& B, int n) {
    for (int i = 0; i < n; ++i) {
        int* a_row = A.data() + i * n;
        int* b_row = B.data() + i * n;

        for (int j = 0; j < n; ++j) {
            a_row[j] = (i * 3 + j * 5) % 9 - 4;
            b_row[j] = (i * 7 + j * 2 + 1) % 9 - 4;
        }
    }
}

// 前置条件：调用方保证 A.size() == n * n, B.size() == n * n, C.size() == n * n，函数内只清零不改大小。
inline void matmul_ikj(const std::vector<int>& A, const std::vector<int>& B, std::vector<int>& C, int n) {
    std::fill(C.begin(), C.end(), 0);

    for (int i = 0; i < n; ++i) {
        int* c_row = C.data() + i * n;
        const int* a_row = A.data() + i * n;

        for (int k = 0; k < n; ++k) {
            const int aik = a_row[k];
            const int* b_row = B.data() + k * n;

            for (int j = 0; j < n; ++j) {
                c_row[j] += aik * b_row[j];
            }
        }
    }
}

// 前置条件：
// 1. 调用方保证 A.size() == n * n, B.size() == n * n, C.size() == n * n，函数内不调整大小。
// 2. b > 0：若 b == 0 外层循环死循环，若 b < 0 步长为负导致越界；
//    若 b > n，三层内循环的终点均被 std::min(起点 + b, n) 夹在 n，退化为单块 ikj，不越界且结果正确。
inline void matmul_blocked(const std::vector<int>& A, const std::vector<int>& B, std::vector<int>& C, int n, int b) {
    // 清零只在所有块循环之前做一次
    std::fill(C.begin(), C.end(), 0);

    for (int ii = 0; ii < n; ii += b) {
        const int i_end = std::min(ii + b, n);
        for (int kk = 0; kk < n; kk += b) {
            const int k_end = std::min(kk + b, n);
            for (int jj = 0; jj < n; jj += b) {
                const int j_end = std::min(jj + b, n);

                for (int i = ii; i < i_end; ++i) {
                    int* c_row = C.data() + i * n;
                    const int* a_row = A.data() + i * n;

                    for (int k = kk; k < k_end; ++k) {
                        const int aik = a_row[k];
                        const int* b_row = B.data() + k * n;

                        for (int j = jj; j < j_end; ++j) {
                            c_row[j] += aik * b_row[j];
                        }
                    }
                }
            }
        }
    }
}
// 前置条件：调用方保证 A.size() == n * n, B.size() == n * n, C.size() == n * n，函数内只清零不改大小。
inline void matmul_ikj_avx2(const std::vector<int>& A, const std::vector<int>& B, std::vector<int>& C, int n) {
    std::fill(C.begin(), C.end(), 0);

    for (int i = 0; i < n; ++i) {
        int* c_row = C.data() + i * n;
        const int* a_row = A.data() + i * n;

        for (int k = 0; k < n; ++k) {
            const int aik = a_row[k];
            const __m256i a_vec = _mm256_set1_epi32(aik);
            const int* b_row = B.data() + k * n;

            int j = 0;
            for (; j + 8 <= n; j += 8) {
                __m256i c_vec = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(c_row + j));
                __m256i b_vec = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b_row + j));
                __m256i prod = _mm256_mullo_epi32(a_vec, b_vec);
                c_vec = _mm256_add_epi32(c_vec, prod);
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(c_row + j), c_vec);
            }

            for (; j < n; ++j) {
                c_row[j] += aik * b_row[j];
            }
        }
    }
}
