#include <cstdio>
#include <cstdlib>
#include "gemm.h"

int main() {
    data_t a[N][N], b[N][N];
    acc_t c[N][N];
    int64_t c_ref[N][N];

    std::srand(1);

    // 1. fill inputs
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
#ifdef GEMM_INPUT_INT8
            // Fixed seed keeps repeated int8 correctness checks reproducible.
            a[i][j] = static_cast<data_t>(std::rand() % 256 - 128);
            b[i][j] = static_cast<data_t>(std::rand() % 256 - 128);
#else
            // Preserve the original Setting A inputs exactly.
            a[i][j] = i + j;
            b[i][j] = i - j;
#endif
        }
    }

    // 2. function under test
    gemm(a, b, c);

    // 3. software reference
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            int64_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += static_cast<int64_t>(a[i][k]) * b[k][j];
            }
            c_ref[i][j] = sum;
        }
    }

    // 4. compare
    int errors = 0;
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (c[i][j] != c_ref[i][j]) errors++;
        }
    }

    // 5. report
    if (errors) printf("FAIL: %d mismatches\n", errors);
    else        printf("PASS\n");
    return errors ? 1 : 0;
}