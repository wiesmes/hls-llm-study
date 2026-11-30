#include "gemm.h"

// CHANGE: Use a more efficient data partitioning and loop unrolling strategy
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
#pragma HLS ARRAY_PARTITION variable=A complete=1
#pragma HLS ARRAY_PARTITION variable=B complete=1
#pragma HLS ARRAY_PARTITION variable=C complete=1
    for (int i = 0; i < N; i += 4) {
#pragma HLS UNROLL factor=4
        for (int j = 0; j < N; j += 4) {
#pragma HLS PIPELINE II=4
            for (int k = 0; k < N; k++) {
                C[i][j] += A[i][k] * B[k][j];
                C[i][j+1] += A[i][k] * B[k][j+1];
                C[i][j+2] += A[i][k] * B[k][j+2];
                C[i][j+3] += A[i][k] * B[k][j+3];
                C[i+1][j] += A[i+1][k] * B[k][j];
                C[i+1][j+1] += A[i+1][k] * B[k][j+1];
                C[i+1][j+2] += A[i+1][k] * B[k][j+2];
                C[i+1][j+3] += A[i+1][k] * B[k][j+3];
                C[i+2][j] += A[i+2][k] * B[k][j];
                C[i+2][j+1] += A[i+2][k] * B[k][j+1];
                C[i+2][j+2] += A[i+2][k] * B[k][j+2];
                C[i+2][j+3] += A[i+2][k] * B[k][j+3];
                C[i+3][j] += A[i+3][k] * B[k][j];
                C[i+3][j+1] += A[i+3][k] * B[k][j+1];
                C[i+3][j+2] += A[i+3][k] * B[k][j+2];
                C[i+3][j+3] += A[i+3][k] * B[k][j+3];
            }
        }
    }
}