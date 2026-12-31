/* Integrated Quadra 700 DAFB. Retain ROM timing and the original
   24-bit mapping for all drivers. Register units match the DAFB-I. */
#include "desktop.h"

int quadra_video;
extern unsigned quadra_mmu(unsigned);
#include "cga_palette.h"
static void color(volatile uint32_t *dac,uint32_t rgb) {
    *dac=(rgb>>16)&255;
    *dac=(rgb>>8)&255;
    *dac=rgb&255;
}
int quadra_init(Surface *video,Surface *scene) {
    static const uint32_t system[]={0xffffff,0,0x000080,0xc0c0c0,0x008080,0xffffff,0x808080};
    volatile uint32_t *reg=(volatile uint32_t *)0xf9800000;
    /* The Q700 ROM returns a physical ScrnBase, even in 24-bit mode.
       Its low 24 bits alias the ROM service tables in system RAM. */
    if((uintptr_t)video->pixels!=0xf9001000) return 1;
    if(*(volatile uint32_t *)0x800000!=0x420dbff3) return 0;
    unsigned old=quadra_mmu(1);
    unsigned offset=((reg[0]&4095)<<9)|((reg[1]&15)<<5);
    unsigned stride=reg[2]*4;
    unsigned control=reg[0x220/4];
    int valid=offset==0x1000&&stride==1024&&!(reg[4]&8)&&control==0x80;
    if(valid) {
        reg[0x200/4]=0;
        for(int i=0;i<16;i++) color(reg+0x210/4,i<7?system[i]:0);
        for(int i=0;i<16;i++) color(reg+0x210/4,pc_rgb[i]);
        reg[0x220/4]=control|0x18;
        valid=reg[0x220/4]==0x98;
    }
    quadra_mmu(old);
    if(!valid) return 0;
    quadra_video=1;
    /* Center the current 512 x 342 working area on the 640 x 480
       scanout. Neither the desktop nor cursor may write row padding. */
    uint8_t *base=(uint8_t *)((old?0xf9000000u:0x900000u)+offset);
    Surface full={base,640,480,stride,8};
    Box all={0,0,640,480};
    fill(&full,all,all,TEAL);
    *video=(Surface){base+69*stride+64,512,342,stride,8};
    *scene=(Surface){scene->pixels,512,342,512,8};
    return 1;
}
