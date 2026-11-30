#include "gemm.h"

// CHANGE: Use unroll and pipeline pragmas to optimize the kernel
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS ARRAY_PARTITION variable=A complete=1
    #pragma HLS ARRAY_PARTITION variable=B complete=1
    #pragma HLS ARRAY_PARTITION variable=C complete=1
    #pragma HLS PIPELINE II=1
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            acc_t sum = 0;
            #pragma HLS UNROLL factor=8
            for (int k = 0; k < N; k++) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}