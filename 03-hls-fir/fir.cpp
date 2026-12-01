#include "fir.h"

/*
	Filename: fir.cpp
	INPUT:
		x: signal (chirp)
	OUTPUT:
		y: filtered output
*/

void fir (output_t *y, input_t x)
{
    #pragma HLS INTERFACE s_axilite port=y      bundle=control
    #pragma HLS INTERFACE s_axilite port=x      bundle=control
    #pragma HLS INTERFACE s_axilite port=return bundle=control

	static const coef_t c[N] = {53, 0, -91, 0, 313, 500, 313, 0, -91, 0, 53};
	static input_t shift_reg[N] = {0};
#pragma HLS ARRAY_PARTITION variable=shift_reg complete dim=1
#pragma HLS ARRAY_PARTITION variable=c type=complete dim=1
	output_t acc = 0;
TDL: 
    for (int i = N - 1; i > 0; i--) {
        #pragma HLS UNROLL
        shift_reg[i] = shift_reg[i - 1];
    }

    shift_reg[0] = x;

MAC:
    for (int i = N - 1; i >= 0; i--) {
#pragma HLS UNROLL
        output_t product;
        // output_t sum;
        #pragma HLS BIND_OP variable=product op=mul impl=dsp
        #pragma HLS BIND_OP variable=acc op=add impl=fabric

        product = shift_reg[i] * c[i];
        acc = product + acc;
    }

	*y = acc;
}