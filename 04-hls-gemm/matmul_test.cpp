#include <iostream>
#include <random>
#include "matmul.h"

#define NUM_RUNS 3
#define MAX_PRINT_ERRORS 10

int main()
{
    static data_t A[N][N];
    static data_t B[N][N];
    static acc_t C_hw[N][N];
    static acc_t C_sw[N][N];

    int total_errors = 0;

    // 프로그램을 다시 실행해도 동일한 random sequence 재현
    std::mt19937 gen(42);                                    
    std::uniform_int_distribution<int> dist(-1000, 1000);

    for (int run = 0; run < NUM_RUNS; run++) {

        // Random input
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {
                A[i][j] = dist(gen);
                B[i][j] = dist(gen);
            }
        }

        // Golden model
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {

                acc_t sum = 0;

                for (int k = 0; k < N; k++) {
                    sum += (acc_t)A[i][k] * (acc_t)B[k][j];
                }

                C_sw[i][j] = sum;
            }
        }

        // DUT
        matmul_fifo(A, B, C_hw);

        // Compare
        int errors = 0;

        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {
                if (C_hw[i][j] != C_sw[i][j]) {
                    // 처음 몇 개의 mismatch만 출력
                    if (errors < MAX_PRINT_ERRORS) {
                        std::cout
                            << "[Run " << run + 1 << "] "
                            << "Mismatch C[" << i << "][" << j << "] "
                            << "HW=" << C_hw[i][j]
                            << ", SW=" << C_sw[i][j]
                            << '\n';
                    }

                    errors++;
                }
            }
        }

        if (errors == 0) {
            std::cout << "Run " << run + 1 << ": PASS\n";
        }
        else {
            std::cout << "Run " << run + 1 << ": FAIL (" << errors << " errors)";

            if (errors > MAX_PRINT_ERRORS) {
                std::cout << " [Only first " << MAX_PRINT_ERRORS << " mismatches shown]";
            }

            std::cout << '\n';
        }

        total_errors += errors;
    }

    if (total_errors == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }

    std::cout << "TEST FAILED: " << total_errors << " total errors\n";

    return 1;
}