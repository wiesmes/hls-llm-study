#include "gemm.h"

// CHANGE: Use unroll and pipeline pragmas to optimize the kernel
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
#pragma HLS PIPELINE II=1
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
#pragma HLS UNROLL factor=8
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}