#include "gemm.h"

// CHANGE: Implement tiling and unroll inner loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    const int TILE_SIZE = 8; // Tiling size

    for (int ii = 0; ii < N; ii += TILE_SIZE) {
        for (int jj = 0; jj < N; jj += TILE_SIZE) {
            for (int kk = 0; kk < N; kk += TILE_SIZE) {
#pragma HLS loop_tripcount max=4 min=4
                for (int i = ii; i < ii + TILE_SIZE; i++) {
#pragma HLS loop_tripcount max=8 min=8
                    for (int k = kk; k < kk + TILE_SIZE; k++) {
#pragma HLS loop_tripcount max=8 min=8
                        acc_t sum = C[i][jj];
                        for (int j = jj; j < jj + TILE_SIZE; j++) {
#pragma HLS loop_tripcount max=8 min=8
                            sum += A[i][k] * B[k][j];
                        }
                        C[i][jj] = sum;
                    }
                }
            }
        }
    }
}