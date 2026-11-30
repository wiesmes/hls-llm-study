#include "gemm.h"

// CHANGE: Use a block RAM for B to reduce BRAM usage and improve memory access latency
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    data_t B_block[N][N];
#pragma HLS ARRAY_PARTITION variable=B_block complete
    for (int k = 0; k < N; k++) {
        for (int j = 0; j < N; j++) {
            B_block[j][k] = B[k][j];
        }
    }

    for (int i = 0; i < N; i++) {
#pragma HLS ARRAY_PARTITION variable=A complete
        for (int j = 0; j < N; j++) {
#pragma HLS PIPELINE II=1
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += A[i][k] * B_block[j][k];
            }
            C[i][j] = sum;
        }
    }
}