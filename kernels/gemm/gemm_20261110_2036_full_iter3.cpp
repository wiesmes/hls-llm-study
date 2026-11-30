#include "gemm.h"

// CHANGE: Use unroll pragma to reduce loop overhead and enable pipeline pragma to improve parallelism
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS array_partition variable=A dim=1 complete
    #pragma HLS array_partition variable=B dim=0 complete
    #pragma HLS array_partition variable=C dim=0 complete
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                #pragma HLS pipeline II=1
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}