#include "gemm.h"

// CHANGE: Implement a tile-based approach to reduce resource usage
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    const int tile_size = 8;
    #pragma HLS loop_tripcount min=1 max=N/tile_size
    #pragma HLS loop_tripcount min=1 max=N/tile_size
    for (int i = 0; i < N; i += tile_size) {
        #pragma HLS loop_tripcount min=1 max=N/tile_size
        for (int j = 0; j < N; j += tile_size) {
            for (int k = 0; k < N; k++) {
                #pragma HLS loop_tripcount min=1 max=N
                for (int ii = 0; ii < tile_size; ii++) {
                    #pragma HLS loop_tripcount min=1 max=tile_size
                    for (int jj = 0; jj < tile_size; jj++) {
                        #pragma HLS loop_tripcount min=1 max=tile_size
                        C[i + ii][j + jj] += A[i + ii][k] * B[k][j + jj];
                    }
                }
            }
        }
    }
}