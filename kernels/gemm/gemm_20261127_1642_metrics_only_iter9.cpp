#include "gemm.h"

// CHANGE: Implement blocking to reduce the number of rows processed in parallel
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    const int block_size = 8;
#pragma HLS ARRAY_PARTITION variable=A block factor=block_size dim=1
#pragma HLS ARRAY_PARTITION variable=B block factor=block_size dim=0
    for (int i = 0; i < N; i += block_size) {
        for (int j = 0; j < N; j += block_size) {
            for (int k = 0; k < N; k++) {
                for (int bi = 0; bi < block_size; bi++) {
                    for (int bj = 0; bj < block_size; bj++) {
#pragma HLS PIPELINE II=1
                        acc_t sum = C[i + bi][j + bj];
                        sum += A[i + bi][k] * B[k][j + bj];
                        C[i + bi][j + bj] = sum;
                    }
                }
            }
        }
    }
}