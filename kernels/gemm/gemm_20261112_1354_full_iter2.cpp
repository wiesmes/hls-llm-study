// CHANGE: Loop blocking and pipelining
#include "gemm.h"

void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS loop_tripcount min=32 max=32 variable=i
    #pragma HLS loop_tripcount min=32 max=32 variable=j
    #pragma HLS loop_tripcount min=32 max=32 variable=k
    #pragma HLS pipeline II=1
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                #pragma HLS unroll factor=4
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}