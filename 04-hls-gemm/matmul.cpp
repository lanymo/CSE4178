#include "matmul.h"


void loadA(const data_t A[N][N],
           hls::stream<data_t>& a_fifo)
{
LOAD_A:
           for (int ii = 0; ii < N; ii += TILE) {
                   for (int jj = 0; jj < N; jj += TILE) {
                       for (int kk = 0; kk < N; kk += TILE) {
           
                           for (int i = 0; i < TILE; i++) {
                               for (int k = 0; k < TILE; k++) {
           #pragma HLS PIPELINE II=1
           
                                   data_t value = 0;
                                   int row = ii + i, col = kk + k;
           
                                   if (row < N && col < N) value = A[row][col];
           
                                   a_fifo.write(value);
                               }
                           }
                       }
           
                   }

           }
}

void loadB(const data_t B[N][N],
            hls::stream<data_t>& b_fifo)
{
LOAD_B:
           for (int ii = 0; ii < N; ii += TILE) {
                   for (int jj = 0; jj < N; jj += TILE) {
                       for (int kk = 0; kk < N; kk += TILE) {
           
                           for (int k = 0; k < TILE; k++) {
                               for (int j = 0; j < TILE; j++) {
           #pragma HLS PIPELINE II=1
           
                                   data_t value = 0;
                                   int row = kk + k, col = jj + j;
           
                                   if (row < N && col < N) value = B[row][col];
           
                                   b_fifo.write(value);
                               }
                           }
                       }
           
                   }

           }

}

void loadAB(
    const data_t A[N][N],
    const data_t B[N][N],
    hls::stream<data_t>& a_fifo,
    hls::stream<data_t>& b_fifo)
{
LOAD_AB:
    for (int ii = 0; ii < N; ii += TILE) {
        for (int jj = 0; jj < N; jj += TILE) {

            // =================================================
            // 1. 현재 C tile 계산에 필요한 A tile들을
            //    모두 먼저 FIFO에 전송
            // =================================================
            for (int kk = 0; kk < N; kk += TILE) {

                for (int i = 0; i < TILE; i++) {
                    for (int k = 0; k < TILE; k++) {
#pragma HLS PIPELINE II=1

                        // TODO #1:
                        // Boundary / Zero-padding 처리
                        data_t value = 0;
                        int row = ii + i, col = kk + k;

                        if (row < N && col < N) value = A[row][col];

                        a_fifo.write(value);
                    }
                }
            }

            // =================================================
            // 2. A tile을 모두 보낸 뒤 B tile들을 전송
            // =================================================
            for (int kk = 0; kk < N; kk += TILE) {

                for (int k = 0; k < TILE; k++) {
                    for (int j = 0; j < TILE; j++) {
#pragma HLS PIPELINE II=1

                        // TODO #1:
                        // Boundary / Zero-padding 처리
                        int row = kk + k, col = jj + j;
                        data_t value = 0;

                        if (row < N && col < N) value = B[row][col];

                        b_fifo.write(value);
                    }
                }
            }
        }
    }
}


// ============================================================
// FIFO에서 tile을 받아 MATMUL 수행
// ============================================================
void compute(
    hls::stream<data_t>& a_fifo,
    hls::stream<data_t>& b_fifo,
    hls::stream<acc_t>& c_fifo)
{
    data_t A_tile[TILE][TILE];
    data_t B_tile[TILE][TILE];
    acc_t  C_tile[TILE][TILE];

    // j loop pipeline 시 k 방향 parallel access 지원
#pragma HLS ARRAY_PARTITION variable=A_tile complete dim=2
#pragma HLS ARRAY_PARTITION variable=B_tile complete dim=1

COMPUTE:
    for (int ii = 0; ii < N; ii += TILE) {
        for (int jj = 0; jj < N; jj += TILE) {

            // =================================================
            // 새로운 C tile 초기화
            // =================================================
            for (int i = 0; i < TILE; i++) {
                for (int j = 0; j < TILE; j++) {
#pragma HLS PIPELINE II=1
                    C_tile[i][j] = 0;
                }
            }

            // =================================================
            // C_tile += A_tile * B_tile
            // =================================================
            for (int kk = 0; kk < N; kk += TILE) {

                // ---------------------------------------------
                // A tile 하나 읽기 -> A, B 같이 읽기 
                // ---------------------------------------------
                for (int r = 0; r < TILE; r++) {
                    for (int c = 0; c < TILE; c++) {
#pragma HLS PIPELINE II=1

                        A_tile[r][c] = a_fifo.read();
                        B_tile[r][c] = b_fifo.read();
                    }
                }

                // ---------------------------------------------
                // B tile 하나 읽기
                // ---------------------------------------------
//                 for (int k = 0; k < TILE; k++) {
//                     for (int j = 0; j < TILE; j++) {
// #pragma HLS PIPELINE II=1

//                         B_tile[k][j] = b_fifo.read();
//                     }
//                 }

                // ---------------------------------------------
                // Tile matrix multiplication
                // ---------------------------------------------
                for (int i = 0; i < TILE; i++) {
                    for (int j = 0; j < TILE; j++) {
#pragma HLS PIPELINE II=1

                        acc_t sum = C_tile[i][j];

                        for (int k = 0; k < TILE; k++) {

                            sum +=
                                (acc_t)A_tile[i][k] *
                                (acc_t)B_tile[k][j];
                        }

                        C_tile[i][j] = sum;
                    }
                }
            }

            // =================================================
            // 완성된 C tile -> output FIFO
            // =================================================
            for (int i = 0; i < TILE; i++) {
                for (int j = 0; j < TILE; j++) {
#pragma HLS PIPELINE II=1
                    c_fifo.write(C_tile[i][j]);
                }
            }
        }
    }
}


// ============================================================
// C FIFO -> output matrix
// ============================================================
void storeC(
    hls::stream<acc_t>& c_fifo,
    acc_t C[N][N])
{
STORE_C:
    for (int ii = 0; ii < N; ii += TILE) {
        for (int jj = 0; jj < N; jj += TILE) {

            for (int i = 0; i < TILE; i++) {
                for (int j = 0; j < TILE; j++) {
#pragma HLS PIPELINE II=1

                    acc_t value = c_fifo.read();

                    // TODO #1:
                    // 유효한 output 범위에 대해서만 store
                    int row = ii + i, col = jj + j;
                    if (row < N && col < N) C[row][col] = value;
                }
            }
        }
    }
}


// ============================================================
// TOP
// ============================================================
void matmul_fifo(
    const data_t A[N][N],
    const data_t B[N][N],
    acc_t C[N][N])
{
    // ========================================================
    // External AXI Interfaces
    // ========================================================

#pragma HLS INTERFACE mode=m_axi port=A offset=slave bundle=gmem0
#pragma HLS INTERFACE mode=m_axi port=B offset=slave bundle=gmem1
#pragma HLS INTERFACE mode=m_axi port=C offset=slave bundle=gmem2

#pragma HLS INTERFACE mode=s_axilite port=A      bundle=control
#pragma HLS INTERFACE mode=s_axilite port=B      bundle=control
#pragma HLS INTERFACE mode=s_axilite port=C      bundle=control
#pragma HLS INTERFACE mode=s_axilite port=return bundle=control

    // ========================================================
    // DATAFLOW
    // ========================================================
#pragma HLS DATAFLOW

    hls::stream<data_t> a_fifo("a_fifo");
    hls::stream<data_t> b_fifo("b_fifo");
    hls::stream<acc_t>  c_fifo("c_fifo");

#pragma HLS STREAM variable=a_fifo depth=A_FIFO_DEPTH
#pragma HLS STREAM variable=b_fifo depth=B_FIFO_DEPTH
#pragma HLS STREAM variable=c_fifo depth=C_FIFO_DEPTH

    loadA(A, a_fifo);
    loadB(B, b_fifo);

    compute(a_fifo, b_fifo, c_fifo);

    storeC(c_fifo, C);
}
