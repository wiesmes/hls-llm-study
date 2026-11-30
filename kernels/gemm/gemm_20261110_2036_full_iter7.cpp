#include "gemm.h"

// CHANGE: Use unroll pragma to reduce loop overhead and enable pipeline pragma to improve parallelism
#pragma HLS loop_tripcount min=32 max=32
#pragma HLS unroll factor=4
#pragma HLS pipeline II=1

void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}