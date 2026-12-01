#include "xfir.h"
#include "xparameters.h"
#include "xil_printf.h"


int main()
{
    // input data
    int input_data[10] = {100, -2, -100, 13, 97, -36, -86, 66, 59, -93};
    // golden
    int golden[10] = {5300, -106, -14400, 871, 45541, 46283, -14385, -39783, 7414, 30548};

    // 0. 초기화 - XFir_Initialize(...)
    XFir fir;
    if (XFir_Initialize(&fir, XPAR_FIR_0_BASEADDR) != XST_SUCCESS) {
        return 1;
    }
    
    int error_count = 0;

    for (int i = 0; i < 10; i++) {
        // 1. 입력값 전달
        XFir_Set_x(&fir, input_data[i]);

        // 2. FIR 실행
        XFir_Start(&fir);

        // 3. 완료 대기 (Polling)
        while (!XFir_IsDone(&fir));
        
        // 4. 결과 읽기
        u32 raw = XFir_Get_y(&fir);

        int output;

        if (raw & (1 << 17)) {
            output = raw - (1 << 18);
        }

        else {
            output = raw;
        }

        if (output != golden[i]) {
            xil_printf("Mismatch [%d] HW=%d GOLD=%d\r\n", i, output, golden[i]);
            error_count++;
        }   
    }

    if (error_count == 0) {
        xil_printf("PASS!\r\n");
    }

    else {
        xil_printf("FAIL! errors=%d\r\n", error_count);
    }

    return 0;
}