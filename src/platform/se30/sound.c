#include <stdint.h>

/* SE/30 ASC, channel zero in four-voice wavetable mode. The boot ROM
   leaves the machine in 24-bit mode. Never touch the system volume. */
void se30_tone(unsigned divisor) {
    static unsigned last;
    volatile uint8_t *asc=(volatile uint8_t *)0xf14000;
    if(divisor<110) divisor=0;
    if(divisor==last) return;
    asc[0x801]=0;
    if(divisor) {
        /* 1193182 * 2^24 / 22257, rounded before integer division. */
        unsigned increment=(899414662u+divisor/2)/divisor;
        if(!last) {
            for(int i=0;i<2048;i++) asc[i]=i>=512?128:i<256?210:46;
            for(int i=0x810;i<0x830;i++) asc[i]=0;
        }
        asc[0x815]=increment>>16;
        asc[0x816]=increment>>8;
        asc[0x817]=increment;
        asc[0x805]=1;
        asc[0x801]=2;
    }
    last=divisor;
}
