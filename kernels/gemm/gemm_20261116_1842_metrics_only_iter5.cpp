#include "gemm.h"

// CHANGE: Use a more efficient data access pattern and unroll the outer loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int i = 0; i < N; i += 4) {
        for (int j = 0; j < N; j++) {
#pragma HLS PIPELINE II=1
            acc_t sum[4] = {0};
            for (int k = 0; k < N; k++) {
                sum[0] += A[i][k] * B[k][j];
                sum[1] += A[i + 1][k] * B[k][j];
                sum[2] += A[i + 2][k] * B[k][j];
                sum[3] += A[i + 3][k] * B[k][j];
            }
            C[i][j] = sum[0];
            C[i + 1][j] = sum[1];
            C[i + 2][j] = sum[2];
            C[i + 3][j] = sum[3];
        }
    }
}