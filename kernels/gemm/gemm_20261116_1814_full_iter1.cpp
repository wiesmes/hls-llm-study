#include "gemm.h"

// CHANGE: Parallelize the outermost loop and unroll the innermost loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS PIPELINE II=1
    #pragma HLS ARRAY_PARTITION variable=A dim=1 complete
    #pragma HLS ARRAY_PARTITION variable=B dim=0 complete
    #pragma HLS ARRAY_PARTITION variable=C dim=0 complete
    for (int i = 0; i < N; i++) {
        for (int k = 0; k < N; k++) {
            #pragma HLS UNROLL factor=4
            for (int j = 0; j < N; j++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}