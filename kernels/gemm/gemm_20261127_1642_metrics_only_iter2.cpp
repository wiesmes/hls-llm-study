#include "gemm.h"

// CHANGE: Implement a systolic array to improve parallelism and reduce latency
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    acc_t row[N];
    acc_t col[N];
    for (int i = 0; i < N; i++) {
        for (int k = 0; k < N; k++) {
#pragma HLS PIPELINE II=1
            row[i] = A[i][k];
            col[k] = B[k][i];
        }
        for (int j = 0; j < N; j++) {
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += row[k] * col[k];
            }
            C[i][j] = sum;
        }
    }
}