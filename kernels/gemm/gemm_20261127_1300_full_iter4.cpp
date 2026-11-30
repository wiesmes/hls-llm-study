#include "gemm.h"

// CHANGE: Loop unrolling and pipelining
#pragma HLS PIPELINE II=2
#pragma HLS LOOP_TRIPCOUNT max=N min=N
#pragma HLS ARRAY_PARTITION variable=A complete
#pragma HLS ARRAY_PARTITION variable=B complete

void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            acc_t sum = 0;
            for (int k = 0; k < N; k += 2) {
                sum += A[i][k] * B[k][j] + A[i][k+1] * B[k+1][j];
            }
            C[i][j] = sum;
        }
    }
}