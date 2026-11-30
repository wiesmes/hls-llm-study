#include "gemm.h"

// CHANGE: Reorder the loops to increase parallelism and use block RAM for B
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int j = 0; j < N; j++) {
#pragma HLS ARRAY_PARTITION variable=B complete
        for (int i = 0; i < N; i++) {
#pragma HLS ARRAY_PARTITION variable=A complete
#pragma HLS PIPELINE II=1
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}