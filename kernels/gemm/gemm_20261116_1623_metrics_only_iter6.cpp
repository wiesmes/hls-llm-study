#include "gemm.h"

// CHANGE: Use a systolic array for better resource utilization
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
#pragma HLS ARRAY_PARTITION variable=A complete=1
#pragma HLS ARRAY_PARTITION variable=B complete=1
#pragma HLS ARRAY_PARTITION variable=C complete=1
    acc_t C_temp[N][N];
#pragma HLS ARRAY_PARTITION variable=C_temp complete=1

    for (int i = 0; i < N; i++) {
#pragma HLS UNROLL factor=4
        for (int j = 0; j < N; j++) {
#pragma HLS UNROLL factor=4
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
#pragma HLS PIPELINE II=1
                sum += A[i][k] * B[k][j];
            }
            C_temp[i][j] = sum;
        }
    }

    for (int i = 0; i < N; i++) {
#pragma HLS UNROLL factor=4
        for (int j = 0; j < N; j++) {
#pragma HLS UNROLL factor=4
            C[i][j] = C_temp[i][j];
        }
    }
}