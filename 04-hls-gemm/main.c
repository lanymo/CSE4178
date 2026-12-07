#include "xparameters.h"
#include "xmatmul_fifo.h"
#include "xil_printf.h"
#include "xil_cache.h"

#include <stdlib.h>

// Matrix 설정
#define N       1024
#define TILE    64

typedef int       data_t;
typedef long long acc_t;

// Hardware 설정
#define MATMUL_BASEADDR XPAR_XMATMUL_FIFO_0_BASEADDR


// Global variables
static data_t A[N][N];
static data_t B[N][N];

static acc_t C_fpga[N][N];
static acc_t C_cpu[N][N];

static XMatmul_fifo Matmul;


/* ============================================================
 * ARM Generic Timer
 * ============================================================ */
static inline u64 get_time(void)
{
    u64 value;

    __asm__ volatile(
        "mrs %0, cntvct_el0"
        : "=r"(value)
    );

    return value;
}


static inline u64 get_timer_freq(void)
{
    u64 value;

    __asm__ volatile(
        "mrs %0, cntfrq_el0"
        : "=r"(value)
    );

    return value;
}


static u64 ticks_to_ms(u64 ticks) {
    u64 freq = get_timer_freq();

    return (ticks * 1000ULL) / freq;
}


// Matrix 초기화
static void init_matrix(void) {
    srand(42);
	for (int i = 0; i < N; i++) {
		for (int j = 0; j < N; j++) {
            A[i][j] = (rand() % 21) - 10;
            B[i][j] = (rand() % 21) - 10;
            // C_fpga[i][j] = 0;
            C_cpu[i][j] = 0;
        }
	}
}


// CPU Tiled Matrix Multiplication
static void matmul_cpu_tiled(void) {
    for (int ii = 0; ii < N; ii += TILE) {
        for (int jj = 0; jj < N; jj += TILE) {
            for (int kk = 0; kk < N; kk += TILE) {
                for (int i = ii; i < ii + TILE && i < N; i++) {
                    for (int j = jj; j < jj + TILE && j < N; j++) {
                    
                        acc_t sum = C_cpu[i][j];

                        for (int k = kk; k < kk + TILE && k < N; k++) {
                            sum += (acc_t)A[i][k] * (acc_t)B[k][j];
                        }

                        C_cpu[i][j] = sum;
                    }
                }
            }
        }
    }
}


// 결과 검증
static int verify_result(void) {
    int i;
    int j;
    int errors = 0;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            if (C_fpga[i][j] != C_cpu[i][j]) {
                if (errors < 10) {
                    xil_printf("Mismatch C[%d][%d]\r\n", i, j);
                }
                errors++;
            }
        }
    }

    return errors;
}


// main
int main(void) {
    int Status;
    int errors;

    u64 fpga_start;
    u64 fpga_end;

    u64 cpu_start;
    u64 cpu_end;

    u64 fpga_ticks;
    u64 cpu_ticks;

    u64 fpga_ms;
    u64 cpu_ms;


    xil_printf(
        "\r\n"
        "====================================\r\n"
        " MatMul CPU vs FPGA - Polling\r\n"
        " N = 1024, TILE = 64\r\n"
        "====================================\r\n"
    );


    // 1. Matrix 초기화
    xil_printf("1. Initialize matrices...\r\n");
    init_matrix();
    xil_printf("   Done\r\n");


    // 2. HLS IP 초기화
    xil_printf("2. Initialize MatMul IP...\r\n");

    Status = XMatmul_fifo_Initialize(&Matmul, MATMUL_BASEADDR);

    if (Status != XST_SUCCESS) {
        xil_printf("MatMul initialization FAILED\r\n");
        return XST_FAILURE;
    }

    xil_printf("   Done\r\n");


    // 3. FPGA에 DDR 주소 전달
    // A/B/C가 위치한 DDR 주소를 전달
    XMatmul_fifo_Set_A(&Matmul, (u64)(UINTPTR)A);

    XMatmul_fifo_Set_B(&Matmul, (u64)(UINTPTR)B);

    XMatmul_fifo_Set_C(&Matmul, (u64)(UINTPTR)C_fpga);


    /* ========================================================
     * 4. FPGA 실행 전 Cache 처리
     *
     * A/B:
     * CPU가 쓴 최신 값 : CPU cache -> DDR
     * (FPGA는 cache를 거치지 않고 DDR에서 바로 읽음)
     *
     * C_fpga:
     * 부팅 때 0으로 초기화된 값이 cache에 남아 있을 수 있음
     * -> 미리 DDR로 내려보내 두지 않으면, FPGA 실행 중/후에
     *    cache에서 밀려나며 FPGA 결과를 덮어쓸 수 있음
     * ======================================================== */
    xil_printf("3. Prepare FPGA data...\r\n");

    Xil_DCacheFlushRange((UINTPTR)A, sizeof(A));

    Xil_DCacheFlushRange((UINTPTR)B, sizeof(B));

    Xil_DCacheFlushRange((UINTPTR)C_fpga, sizeof(C_fpga));

    xil_printf("   Done\r\n");


    /* ========================================================
     * 5. FPGA MatMul
     *
     * Start -> Done까지 측정
     *
     * FPGA의 m_axi DDR read/write 시간 포함
     * Cache flush/invalidate 시간은 제외
     * ======================================================== */
    xil_printf("4. FPGA MatMul start...\r\n");

    fpga_start = get_time();

    XMatmul_fifo_Start(&Matmul);

    // Polling: ap_done이 1이 될 때까지 PS가 계속 확인
    while (!XMatmul_fifo_IsDone(&Matmul)) {
        ;
    }

    fpga_end = get_time();

    xil_printf("   FPGA MatMul done\r\n");

    /* ========================================================
     * 6. FPGA 결과 Cache Invalidate
     *
     * FPGA는 cache를 거치지 않고 DDR의 C_fpga에 직접 씀
     * -> cache에 남아 있는 옛 C_fpga를 버려야
     *    CPU가 DDR에서 FPGA 결과를 다시 읽음
     * ======================================================== */
    Xil_DCacheInvalidateRange((UINTPTR)C_fpga, sizeof(C_fpga));

    /* ========================================================
     * 7. CPU MatMul (결과 검증용 기준값)
     *
     * A, B, C_cpu는 CPU만 읽고 쓰므로 Cache 처리 불필요
     * (CPU는 항상 cache를 통해 보므로 값이 어긋나지 않음)
     * ======================================================== */
    xil_printf("5. CPU MatMul start...\r\n");

    cpu_start = get_time();

    matmul_cpu_tiled();

    cpu_end = get_time();

    xil_printf("   CPU MatMul done\r\n");

    // 8. 시간 계산
    fpga_ticks = fpga_end - fpga_start;

    cpu_ticks = cpu_end - cpu_start;


    fpga_ms = ticks_to_ms(fpga_ticks);

    cpu_ms = ticks_to_ms(cpu_ticks);

    // 9. Performance 출력
    xil_printf(
        "\r\n"
        "---------- Performance ----------\r\n"
    );


    xil_printf("FPGA : %llu.%03llu s\r\n", fpga_ms / 1000,fpga_ms % 1000);

    xil_printf("CPU  : %llu.%03llu s\r\n", cpu_ms / 1000, cpu_ms % 1000);


    /*
     * Floating point printf 문제를 피하기 위해
     * speedup은 정수부 / 소수부로 계산
     */
    if (fpga_ms != 0) {

        u64 speedup_x100 = (cpu_ms * 100ULL) / fpga_ms;

        xil_printf("Speedup (CPU/FPGA) : %llu.%02llu x\r\n", speedup_x100 / 100, speedup_x100 % 100);
    }

    // 10. 결과 검증
    xil_printf(
        "\r\n"
        "---------- Verification ----------\r\n"
    );


    errors = verify_result();


    if (errors == 0) {
        xil_printf("Result : PASS\r\n");
    }

    else {
        xil_printf("Result : FAIL (%d errors)\r\n", errors);
    }

    xil_printf("====================================\r\n");

    return 0;
}