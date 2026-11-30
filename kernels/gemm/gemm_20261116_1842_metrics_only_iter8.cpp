#include "gemm.h"

// CHANGE: Use loop blocking and unroll the inner loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int i = 0; i < N; i += 4) {
        for (int j = 0; j < N; j += 4) {
            for (int k = 0; k < N; k += 8) {
#pragma HLS PIPELINE II=1
                acc_t sum[4] = {0};
                sum[0] += A[i][k] * B[k][j] + A[i][k + 1] * B[k + 1][j] + A[i][k + 2] * B[k + 2][j] + A[i][k + 3] * B[k + 3][j] + A[i][k + 4] * B[k + 4][j] + A[i][k + 5] * B[k + 5][j] + A[i][k + 6] * B[k + 6][j] + A[i][k + 7] * B[k + 7][j];
                sum[1] += A[i + 1][k] * B[k][j] + A[i + 1][k + 1] * B[k + 1][j] + A[i + 1][k + 2] * B[k + 2][j] + A[i + 1][k + 3] * B[k + 3][j] + A[i + 1][k + 4] * B[k + 4][j] + A[i + 1][k + 5] * B[k + 5][j] + A[i + 1][k + 6] * B[k + 6][j] + A[i + 1][k + 7] * B[k + 7][j];
                sum[2] += A[i + 2][k] * B[k][j] + A[i + 2][k + 1] * B[k + 1][j] + A[i + 2][k + 2] * B[k + 2][j] + A[i + 2][k + 3] * B[k + 3][j] + A[i + 2][k + 4] * B[k + 4][j] + A[i + 2][k + 5] * B[k + 5][j] + A[i + 2][k + 6] * B[k + 6][j] + A[i + 2][k + 7] * B[k + 7][j];
                sum[3] += A[i + 3][k] * B[k][j] + A[i + 3][k + 1] * B[k + 1][j] + A[i + 3][k + 2] * B[k + 2][j] + A[i + 3][k + 3] * B[k + 3][j] + A[i + 3][k + 4] * B[k + 4][j] + A[i + 3][k + 5] * B[k + 5][j] + A[i + 3][k + 6] * B[k + 6][j] + A[i + 3][k + 7] * B[k + 7][j];
                C[i][j] = sum[0];
                C[i][j + 1] = sum[1];
                C[i][j + 2] = sum[2];
                C[i][j + 3] = sum[3];
            }
        }
    }
}