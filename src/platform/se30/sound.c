#include <stdint.h>

/* SE/30 ASC, channel zero in four-voice wavetable mode. The boot ROM
   leaves the machine in 24-bit mode. Never touch the system volume. */
extern int quadra_video;
static volatile unsigned running;
void se30_tone(unsigned divisor) {
    if(quadra_video||running) return;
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

/* Pump a private snapshot at VIA level 1, including during long paints.
   Only one task owns the ASC. The ROM still handles every interrupt.
   FIFO A is 1024 bytes and its half-empty indication admits 512 bytes. */
static uint8_t samples[32768];
static unsigned cursor,length,rate,phase;
volatile unsigned pcm_refills;
extern void pcm_hook(void),pcm_unhook(void);
static void pump(unsigned count) {
    volatile uint8_t *asc=(volatile uint8_t *)0xf14000;
    unsigned i=cursor,t=phase;
    while(count--) {
        asc[0]=i<length?samples[i]:128;
        t+=rate;
        if(t>=22257) {t-=22257;i++;}
    }
    cursor=i;phase=t;pcm_refills++;
}
void pcm_interrupt(void) {
    volatile uint8_t *asc=(volatile uint8_t *)0xf14000;
    if(running&&(asc[0x804]&1)) pump(512);
}
int se30_play(const uint8_t *data,unsigned len,unsigned hz) {
    if(quadra_video||running||!len||len>sizeof samples||(hz!=3200&&hz!=4000&&hz!=8000&&hz!=11025&&hz!=22050)) return 0;
    for(unsigned i=0;i<len;i++) samples[i]=data[i];
    se30_tone(0);
    cursor=phase=pcm_refills=0;length=len;rate=hz;
    volatile uint8_t *asc=(volatile uint8_t *)0xf14000;
    asc[0x801]=0;asc[0x802]=0;asc[0x807]=0;
    /* Synchronize on an observed half-empty edge. Across rapid restarts
       a reset alone can leave the first refill several FIFO periods late.
       Prime with silence so a repeated FIFO lap cannot replay the attack.
       Bound the wait even if interrupts or the hardware clock stop. */
    asc[0x801]=1;
    asc[0x803]=128;asc[0x803]=0;
    (void)asc[0x804];
    for(unsigned i=0;i<960;i++) asc[0]=128;
    unsigned spins=200000;
    while(!(asc[0x804]&1)) if(!--spins) {
        asc[0x801]=0;return 0;
    }
    pump(512);
    pcm_hook();running=1;
    return 1;
}
void se30_silence(void) {
    if(!running) return;
    /* The inactive ASC holds its last sample. Flush to unsigned zero
       before switching off, including on resets during a loud passage. */
    running=0;
    pcm_unhook();
    volatile uint8_t *asc=(volatile uint8_t *)0xf14000;
    asc[0x803]=128;asc[0x803]=0;
    for(unsigned i=0;i<960;i++) asc[0]=128;
    for(unsigned i=0;i<4096;i++) (void)asc[0x800];
    asc[0x801]=0;asc[0x803]=128;asc[0x803]=0;
    (void)asc[0x804];
}
