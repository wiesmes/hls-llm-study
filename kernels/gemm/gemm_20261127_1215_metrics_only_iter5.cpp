#include "gemm.h"

// CHANGE: Use block RAM for A and B to reduce BRAM usage and increase parallelism
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    data_t A_block[N][N];
    data_t B_block[N][N];
    for (int i = 0; i < N; i++) {
#pragma HLS ARRAY_PARTITION variable=A_block complete
#pragma HLS ARRAY_PARTITION variable=B_block complete
        for (int k = 0; k < N; k++) {
            A_block[i][k] = A[i][k];
            B_block[k][i] = B[k][i];
        }
    }
    for (int i = 0; i < N; i++) {
#pragma HLS ARRAY_PARTITION variable=A complete
#pragma HLS ARRAY_PARTITION variable=B complete
        for (int j = 0; j < N; j++) {
#pragma HLS PIPELINE II=1
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += A_block[i][k] * B_block[k][j];
            }
            C[i][j] = sum;
        }
    }
}