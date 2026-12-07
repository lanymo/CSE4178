#ifndef MATMUL_H
#define MATMUL_H

#include <hls_stream.h>

#define N              1024
#define TILE            64

// Deadlock 실습 시작값
#define A_FIFO_DEPTH     4096
#define B_FIFO_DEPTH     4096
#define C_FIFO_DEPTH     2

typedef int data_t;
typedef long long acc_t;

void matmul_fifo(const data_t A[N][N], const data_t B[N][N], acc_t C[N][N]);

#endif
