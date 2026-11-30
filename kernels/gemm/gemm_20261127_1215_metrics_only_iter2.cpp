#include "gemm.h"

// CHANGE: Use a parallel loop for better resource utilization
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int i = 0; i < N; i++) {
#pragma HLS LOOP_TRIPCOUNT min=32 max=32
        for (int j = 0; j < N; j++) {
#pragma HLS LOOP_TRIPCOUNT min=32 max=32
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
#pragma HLS PIPELINE II=1
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}