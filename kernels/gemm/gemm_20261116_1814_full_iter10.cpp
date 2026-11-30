#include "gemm.h"

// CHANGE: Implement a tile-based approach to reduce resource usage
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS array_partition variable=A complete=1
    #pragma HLS array_partition variable=B complete=1
    #pragma HLS array_partition variable=C complete=1
    const int TILE_SIZE = 8;
    for (int ii = 0; ii < N; ii += TILE_SIZE) {
        for (int jj = 0; jj < N; jj += TILE_SIZE) {
            for (int kk = 0; kk < N; kk += TILE_SIZE) {
                for (int i = ii; i < ii + TILE_SIZE; i++) {
                    #pragma HLS pipeline II=1
                    for (int j = jj; j < jj + TILE_SIZE; j++) {
                        acc_t sum = 0;
                        for (int k = kk; k < kk + TILE_SIZE; k++) {
                            sum += A[i][k] * B[k][j];
                        }
                        C[i][j] += sum;
                    }
                }
            }
        }
    }
}