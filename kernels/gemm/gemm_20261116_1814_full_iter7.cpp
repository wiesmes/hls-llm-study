#include "gemm.h"

// CHANGE: Implement a tile-based approach to reduce resource usage
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS array_partition variable=A complete
    #pragma HLS array_partition variable=B complete
    #pragma HLS array_partition variable=C complete

    for (int ii = 0; ii < N; ii += 8) {
        #pragma HLS loop_tripcount min=4 max=4
        for (int jj = 0; jj < N; jj += 8) {
            #pragma HLS loop_tripcount min=4 max=4
            for (int kk = 0; kk < N; kk += 8) {
                #pragma HLS loop_tripcount min=4 max=4
                for (int i = 0; i < 8; i++) {
                    for (int j = 0; j < 8; j++) {
                        acc_t sum = 0;
                        for (int k = 0; k < 8; k++) {
                            sum += A[ii + i][kk + k] * B[kk + k][jj + j];
                        }
                        C[ii + i][jj + j] = sum;
                    }
                }
            }
        }
    }
}