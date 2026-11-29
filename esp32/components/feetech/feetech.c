#include "feetech.h"
 
uint8_t feetech_checksum(const uint8_t *pkt, int len){ //By const here I absicllys ay taht this paramter does not change, i am only reading
    uint8_t sum = 0;
    for (int i = 2; i < len -1; i = i+1) {

        sum = pkt[i] + sum; //This leave sthe numebr always in 8 bist which is what we wnat and enevr need to take teh 255 out I guess
        
    }

    uint8_t inverse = 255 - sum;

    return inverse;


    


}

