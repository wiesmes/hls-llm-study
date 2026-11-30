#include "gemm.h"

// CHANGE: Implement tiling and unroll inner loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    const int tile_size = 4;
    for (int i = 0; i < N; i += tile_size) {
        for (int j = 0; j < N; j += tile_size) {
#pragma HLS loop_tripcount max=8
            for (int k = 0; k < N; k += tile_size) {
#pragma HLS loop_tripcount max=8
                for (int ii = 0; ii < tile_size; ii++) {
                    for (int jj = 0; jj < tile_size; jj++) {
                        for (int kk = 0; kk < tile_size; kk++) {
#pragma HLS pipeline II=1
                            acc_t sum = C[i + ii][j + jj];
                            sum += A[i + ii][k + kk] * B[k + kk][j + jj];
                            C[i + ii][j + jj] = sum;
                        }
                    }
                }
            }
        }
    }
}