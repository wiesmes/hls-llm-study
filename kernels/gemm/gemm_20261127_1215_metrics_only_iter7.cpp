#include "gemm.h"

// CHANGE: Reorder the loops to allow for better parallelism and use block RAM for A and B
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int j = 0; j < N; j++) {
#pragma HLS ARRAY_PARTITION variable=B complete
        for (int i = 0; i < N; i++) {
#pragma HLS ARRAY_PARTITION variable=A complete
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
#pragma HLS PIPELINE II=1
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}