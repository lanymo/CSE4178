#ifndef FIR_H_
#define FIR_H_

#define N 11

#include <ap_int.h>

typedef ap_int<10>	coef_t;   // coefficient
typedef ap_int<8>	input_t;  // input signal x
typedef ap_int<18>	output_t; // output y & acc

void fir (output_t *y, input_t x);

#endif