#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "fir.h"

int main () {
    const int    SAMPLES = 600; // total 600 signals to process
    FILE         *fin, *fout;

    input_t signal = 0;
    output_t output;
    int i;
    
    fin = fopen("in.dat","r"); // input file to read
    fout = fopen("out.dat","w"); // output file to write

    if (fin == NULL) {
        printf("ERROR: cannot open in.dat\n");
        return 1;
    }

    if (fout == NULL) {
        printf("ERROR: cannot open out.dat\n");
        fclose(fin);
        return 1;
    }

    for (i = 0; i < SAMPLES; i++) {
        int input_tmp;

	    if (fscanf(fin, "%d", &input_tmp) != 1) {
            printf("ERROR: failed to read input at sample %d\n", i);
            fclose(fin);
            fclose(fout);
            return 1;
        }

        signal = (input_t)input_tmp;

	    // Call the FIR HLS block
        fir(&output,signal);
        
        // Save the results.
        fprintf(fout,"%d\n", (int)output);

        printf("%i %d %d\n",i, (int)signal, (int)output);
    }

    fclose(fin);
    fclose(fout);

    // Comparing results with the golden output.
    printf ("Comparing against output data \n");
    if (system("diff -w out.dat out.golden.dat")) {
  	    fprintf(stdout, "*******************************************\n");
  	    fprintf(stdout, "FAIL: Output DOES NOT match the golden output\n");
  	    fprintf(stdout, "*******************************************\n");
        return 1;
    }
    
    else {
  	    fprintf(stdout, "*******************************************\n");
  	    fprintf(stdout, "PASS: The output matches the golden output!\n");
  	    fprintf(stdout, "*******************************************\n");
       return 0;
    }

}