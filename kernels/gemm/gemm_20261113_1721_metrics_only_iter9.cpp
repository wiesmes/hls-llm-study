#include "gemm.h"

// CHANGE: Optimize the inner loop by using a more efficient scheduling strategy
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
#pragma HLS ARRAY_PARTITION variable=A complete=1
#pragma HLS ARRAY_PARTITION variable=B complete=1
#pragma HLS ARRAY_PARTITION variable=C complete=1
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
#pragma HLS PIPELINE II=2
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
#pragma HLS UNROLL factor=4
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}