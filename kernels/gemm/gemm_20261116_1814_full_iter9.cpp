#include "gemm.h"

// CHANGE: Implement a tile-based approach to reduce resource usage
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS dataflow
    int tile_size = 8; // Tile size for tiling the matrix
    #pragma HLS loop_tripcount min=1 max=N/tile_size
    #pragma HLS loop_tripcount min=1 max=N/tile_size
    for (int ii = 0; ii < N; ii += tile_size) {
        #pragma HLS loop_tripcount min=1 max=N/tile_size
        for (int jj = 0; jj < N; jj += tile_size) {
            for (int kk = 0; kk < N; kk += tile_size) {
                #pragma HLS loop_tripcount min=1 max=N/tile_size
                for (int i = 0; i < tile_size; i++) {
                    #pragma HLS loop_tripcount min=1 max=N/tile_size
                    for (int j = 0; j < tile_size; j++) {
                        #pragma HLS loop_tripcount min=1 max=N/tile_size
                        for (int k = 0; k < tile_size; k++) {
                            int ii_k = ii + k;
                            int jj_k = jj + k;
                            C[ii + i][jj + j] += A[ii + i][ii_k] * B[jj_k][jj + j];
                        }
                    }
                }
            }
        }
    }
}