// CHANGE: Implement tiling and unroll inner loop

#include "gemm.h"

void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    const int TILE_SIZE = 8;
    for (int i = 0; i < N; i += TILE_SIZE) {
        for (int j = 0; j < N; j += TILE_SIZE) {
            for (int k = 0; k < N; k += TILE_SIZE) {
                #pragma HLS PIPELINE II=1
                #pragma HLS LOOP_TRIPCOUNT max=N/TILE_SIZE
                for (int ii = 0; ii < TILE_SIZE; ii++) {
                    #pragma HLS UNROLL
                    for (int jj = 0; jj < TILE_SIZE; jj++) {
                        #pragma HLS UNROLL
                        for (int kk = 0; kk < TILE_SIZE; kk++) {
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