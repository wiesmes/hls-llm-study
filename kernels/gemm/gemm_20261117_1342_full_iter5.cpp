#include "gemm.h"

// CHANGE: Use a more efficient memory layout and reduce the initiation interval
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    data_t A_local[N][N];
    data_t B_local[N][N];

    // Load A and B into local memory
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
#pragma HLS PIPELINE II=1
            A_local[i][j] = A[i][j];
        }
    }

    for (int j = 0; j < N; j++) {
        for (int k = 0; k < N; k++) {
#pragma HLS PIPELINE II=1
            B_local[k][j] = B[k][j]; // Transpose B for efficient access
        }
    }

    // Perform matrix multiplication
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
#pragma HLS PIPELINE II=1
            acc_t sum = 0;
            for (int k = 0; k < N; k++) {
                sum += A_local[i][k] * B_local[k][j];
            }
            C[i][j] = sum;
        }
    }
}