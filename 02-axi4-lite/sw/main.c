#include "xparameters.h"
#include "xil_io.h"
#include "xil_printf.h"

#include <stdlib.h>
#include "sleep.h"

#define AXI_ADD_BASEADDR XPAR_AXI_ADD_0_BASEADDR

#define REG_A_OFFSET       0x00
#define REG_B_OFFSET       0x04
#define REG_RESULT_OFFSET  0x08

int main() {
    u32 a;
    u32 b;
    u32 result;

    xil_printf("AXI ADD Test Start\r\n");

    while (1) {
        // 0 ~ 99 사이의 랜덤 값 생성
        a = rand() % 100;
        b = rand() % 100;

        // PS -> PL : Operand 전달
        Xil_Out32(AXI_ADD_BASEADDR + REG_A_OFFSET, a);
        Xil_Out32(AXI_ADD_BASEADDR + REG_B_OFFSET, b);

        // PL -> PS : 연산 결과 읽기
        result = Xil_In32(AXI_ADD_BASEADDR + REG_RESULT_OFFSET);

        // 결과 확인
        if (result == a + b) {
            xil_printf("PASS : %d + %d = %d\r\n", a, b, result);
        }
        else {
            xil_printf("FAIL : %d + %d != %d\r\n", a, b, result);
        }

        // 1초 대기
        usleep(1000000);
    }

    return 0;
}