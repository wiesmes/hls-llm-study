#include "gemm.h"

// CHANGE: Optimize memory access patterns and use pipelining
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int i = 0; i < N; i++) {
#pragma HLS PIPELINE II=2
        for (int k = 0; k < N; k++) {
#pragma HLS UNROLL factor=4
            for (int j = 0; j < N; j++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}