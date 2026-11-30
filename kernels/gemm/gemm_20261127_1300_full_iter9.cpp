#include "gemm.h"

// CHANGE: Implement tiling and unroll inner loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    const int tile_size = 8; // Tile size for tiling

    // Outer loop over rows and columns with tiling
    for (int i = 0; i < N; i += tile_size) {
        for (int j = 0; j < N; j += tile_size) {
            // Inner loop over columns and rows with unrolling
            for (int k = 0; k < N; k += tile_size) {
#pragma HLS PIPELINE II=1
                for (int ii = i; ii < i + tile_size; ii++) {
                    for (int jj = j; jj < j + tile_size; jj++) {
                        acc_t sum = 0;
                        for (int kk = k; kk < k + tile_size; kk++) {
                            sum += A[ii][kk] * B[kk][jj];
                        }
                        C[ii][jj] += sum;
                    }
                }
            }
        }
    }
}