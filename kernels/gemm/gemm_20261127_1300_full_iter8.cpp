#include "gemm.h"

// CHANGE: Implement tiling and unroll inner loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    const int TILE = 8;
    for (int i = 0; i < N; i += TILE) {
        for (int j = 0; j < N; j += TILE) {
            for (int k = 0; k < N; k += TILE) {
                for (int i_t = 0; i_t < TILE; i_t++) {
                    for (int j_t = 0; j_t < TILE; j_t++) {
                        acc_t sum = 0;
                        for (int k_t = 0; k_t < TILE; k_t++) {
                            sum += A[i + i_t][k + k_t] * B[k + k_t][j + j_t];
                        }
                        C[i + i_t][j + j_t] += sum;
                    }
                }
            }
        }
    }
}