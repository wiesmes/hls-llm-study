#include "gemm.h"

// CHANGE: Reorder the loops to improve data locality and reduce bank conflicts
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int j = 0; j < N; j++) {
        for (int i = 0; i < N; i++) {
            acc_t sum = 0;
#pragma HLS UNROLL factor=4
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