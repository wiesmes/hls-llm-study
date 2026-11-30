#include "gemm.h"

// CHANGE: Loop unroll and parallelize the outer loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS loop_tripcount min=1 max=32
    #pragma HLS loop_tripcount min=1 max=32
    for (int i = 0; i < N; i++) {
        #pragma HLS unroll factor=4
        for (int j = 0; j < N; j++) {
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}