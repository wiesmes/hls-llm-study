#include <algorithm>
#include <array>
#include <cstdio>
#include <random>
#include "gemm.h"

#ifdef GEMM_INPUT_INT8
static void fill_int8(data_t (&matrix)[N][N], std::mt19937 &rng) {
    // Shuffle a balanced pool so each matrix exercises the entire INT8 range.
    std::array<data_t, N * N> values;
    for (int i = 0; i < N * N; ++i) {
        values[i] = static_cast<data_t>(i % 256 - 128);
    }
    std::shuffle(values.begin(), values.end(), rng);
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            matrix[i][j] = values[i * N + j];
        }
    }
}
#endif

int main() {
    data_t a[N][N], b[N][N];
    acc_t c[N][N];
    int errors = 0;
#ifdef GEMM_INPUT_INT8
    std::mt19937 rng(1);
    constexpr int cases = 2;
#else
    constexpr int cases = 1;
#endif
    for (int test = 0; test < cases; ++test) {
#ifdef GEMM_INPUT_INT8
        fill_int8(a, rng);
        fill_int8(b, rng);
#else
        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) {
                a[i][j] = i + j;
                b[i][j] = i - j;
            }
        }
#endif
        // Reset the output before each call to catch unwritten elements.
        for (auto &row : c) {
            std::fill(row, row + N, INT32_MIN);
        }
        gemm(a, b, c);

        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) {
                int64_t sum = 0;
                for (int k = 0; k < N; ++k) {
                    sum += static_cast<int64_t>(a[i][k]) * b[k][j];
                }
                if (c[i][j] != sum) ++errors;
            }
        }
    }

    if (errors) std::printf("FAIL: %d mismatches\n", errors);
    else        std::printf("PASS\n");
    return errors ? 1 : 0;
}
