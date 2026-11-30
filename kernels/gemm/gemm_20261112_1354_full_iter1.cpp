#include "gemm.h"

// CHANGE: Blocking the outer loop
void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]) {
    for (int i = 0; i < N; i += 8) {
        for (int j = 0; j < N; j += 8) {
            for (int k = 0; k < N; k += 8) {
                for (int ii = 0; ii < 8; ii++) {
                    for (int jj = 0; jj < 8; jj++) {
                        for (int kk = 0; kk < 8; kk++) {
                            C[i + ii][j + jj] += A[i + ii][k + kk] * B[k + kk][j + jj];
                        }
                    }
                }
            }
        }
    }
}