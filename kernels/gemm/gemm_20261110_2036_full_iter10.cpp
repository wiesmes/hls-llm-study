#include "gemm.h"

// CHANGE: Use loop unroll and pipelining to improve parallelism and reduce latency
#pragma HLS loop_tripcount min=32 max=32 avg=32
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
#pragma HLS pipeline II=2
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
#pragma HLS unroll factor=8
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}