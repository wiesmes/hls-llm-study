#include "gemm.h"

// CHANGE: Unroll the outermost loop and use parallel for
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
#pragma HLS ARRAY_PARTITION variable=A complete=1
#pragma HLS ARRAY_PARTITION variable=B complete=1
#pragma HLS ARRAY_PARTITION variable=C complete=1
    for (int i = 0; i < N; i++) {
#pragma HLS UNROLL factor=4
        for (int j = 0; j < N; j++) {
#pragma HLS PIPELINE II=4
            acc_t sum = 0;
            for (int k = 0; k < N; k += 4) {
                sum += A[i][k] * B[k][j];
                sum += A[i][k+1] * B[k+1][j];
                sum += A[i][k+2] * B[k+2][j];
                sum += A[i][k+3] * B[k+3][j];
            }
            C[i][j] = sum;
        }
    }
}