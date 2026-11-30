#include "gemm.h"

// CHANGE: Implement tiling and unroll inner loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    #pragma HLS array_partition variable=A complete=2 dim=2
    #pragma HLS array_partition variable=B complete=2 dim=2
    #pragma HLS array_partition variable=C complete=2 dim=2
    #pragma HLS loop_tripcount min=1 max=32
    for (int i = 0; i < N; i += 4) {
        for (int j = 0; j < N; j += 4) {
            for (int k = 0; k < N; k += 4) {
                #pragma HLS loop_tripcount min=1 max=8
                for (int i1 = 0; i1 < 4; i1++) {
                    #pragma HLS loop_tripcount min=1 max=4
                    for (int j1 = 0; j1 < 4; j1++) {
                        #pragma HLS loop_tripcount min=1 max=4
                        for (int k1 = 0; k1 < 4; k1++) {
                            #pragma HLS pipeline II=1
                            acc_t sum = C[i + i1][j + j1];
                            sum += A[i + i1][k + k1] * B[k + k1][j + j1];
                            C[i + i1][j + j1] = sum;
                        }
                    }
                }
            }
        }
    }
}