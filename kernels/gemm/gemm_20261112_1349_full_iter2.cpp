// CHANGE: Unroll the inner loop and use parallel for
#include "gemm.h"

void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
#pragma HLS dataflow
    for (int i = 0; i < N; i++) {
#pragma HLS unroll
        for (int j = 0; j < N; j++) {
#pragma HLS parallel for
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}