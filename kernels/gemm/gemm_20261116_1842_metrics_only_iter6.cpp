#include "gemm.h"

// CHANGE: Reorder loops and use more efficient data access patterns
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int k = 0; k < N; k++) {
#pragma HLS PIPELINE II=1
        for (int i = 0; i < N; i += 4) {
            acc_t sum0 = 0, sum1 = 0, sum2 = 0, sum3 = 0;
            for (int j = 0; j < N; j++) {
                sum0 += A[i][j] * B[k][j];
                sum1 += A[i + 1][j] * B[k][j];
                sum2 += A[i + 2][j] * B[k][j];
                sum3 += A[i + 3][j] * B[k][j];
            }
            C[i][k] = sum0;
            C[i + 1][k] = sum1;
            C[i + 2][k] = sum2;
            C[i + 3][k] = sum3;
        }
    }
}