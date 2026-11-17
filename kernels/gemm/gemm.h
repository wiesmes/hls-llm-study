#ifndef GEMM_H
#define GEMM_H

#include <stdint.h> // Include the header for fixed-width integer types

// BEGIN CONFIGURABLE TYPES
// Standalone C++ defaults match Setting A; the Makefile supplies settings flags.
#ifndef N
#define N 32
#endif
#ifdef GEMM_INPUT_INT8
typedef int8_t data_t; // Setting B inputs
#else
typedef int16_t data_t; // default input element type
#endif
typedef int32_t acc_t; // accumulator/output type (avoids overflow)


void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]);

#endif // GEMM_H