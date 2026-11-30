#include "gemm.h"

// CHANGE: Optimize memory access patterns and loop unroll the outer loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS dataflow
    #pragma HLS array_partition variable=A complete
    #pragma HLS array_partition variable=B complete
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