/* Bare 68030 differential replay. Same compiler, trampoline and decoder as
   in the desktop. The isolated virt machine gets a read-only FAT12 image. */
#include <stddef.h>
#include "pc.h"
#include "se30_layout.h"
#include "../src/platform/se30/reservations.h"
extern void *memcpy(void *,const void *,size_t);
static PC fast,slow;
static Volume volumes[4];
static volatile unsigned *const report=(unsigned *)0x106004;
static unsigned passed;
int ram_mode(void) {return 1;}
int disk_io(int device,uint32_t sector,uint8_t *p,int write) {
    if(device||write||sector>=2880) return 1;
    memcpy(p,(uint8_t *)0x500000+sector*512,512);
    return 0;
}
static int equal(const void *a,const void *b,unsigned n) {
    const uint8_t *x=a,*y=b;
    while(n--) if(*x++!=*y++) return 0;
    return 1;
}
#define REQUIRE(x) do { if(!(x)) return __LINE__; } while(0)
static int start(const char *name) {
    if(!pc_load(&fast,(uint8_t *)0x200000,RAM,volumes,0,0,name,"",0x1000)) return 0;
    slow=fast;slow.ram=(uint8_t *)0x300000;slow.reference=1;
    memcpy(slow.ram,fast.ram,RAM);
    return 1;
}
static int step_both(unsigned n) {
    pc_run(&fast,n);pc_run(&slow,n);
    report[0]=fast.steps;report[1]=fast.native_steps;report[2]=fast.compiled;
    report[3]=((unsigned)fast.start<<16)|slow.start;
    report[4]=((unsigned)fast.flags<<16)|slow.flags;
    if(!equal(&fast,&slow,offsetof(PC,reference))) return 0;
    if(!equal(fast.dirty,slow.dirty,sizeof fast.dirty)) return 0;
    passed++;report[5]=passed;
    return 1;
}
static int same_memory(void) {
    return equal(fast.ram,slow.ram,RAM)&&equal(fast.cga,slow.cga,sizeof fast.cga);
}
static void install(const uint8_t *code,unsigned len) {
    memcpy(fast.ram+0x10100,code,len);memcpy(slow.ram+0x10100,code,len);
    fast.ip=slow.ip=0x100;
}
int smoke(void) {
    REQUIRE(start("CGTRIS.EXE"));
    for(unsigned i=0;i<30;i++) {
        pc_time(&fast,i);pc_time(&slow,i);
        if(i==6) {pc_key(&fast,0,75);pc_key(&slow,0,75);}
        for(unsigned j=0;j<25;j++) REQUIRE(step_both(1000));
        REQUIRE(same_memory());
    }
    REQUIRE(!fast.stop&&fast.mode==4&&fast.head==1&&fast.native_steps>100000);
    report[6]=fast.native_steps;
    REQUIRE(start("NATIVE.COM"));
    while(!fast.stop&&fast.steps<170000) REQUIRE(step_both(1024));
    REQUIRE(fast.stop==DONE&&fast.code==25&&fast.compiled==2&&fast.native_steps>150000);
    REQUIRE(same_memory());
    REQUIRE(start("STRING.COM"));
    while(!fast.stop&&fast.steps<70000) REQUIRE(step_both(257));
    REQUIRE(fast.stop==DONE&&fast.code==9&&same_memory());
    REQUIRE(start("CHECK.COM"));
    /* ADD BX,imm8 / DEC CX / JNZ. Change a cached immediate in place,
       then invalidate the branch and let the residual path execute. */
    uint8_t code[]={0x83,0xc3,13,0x49,0x75,0xfa};
    fast.r[BX]=slow.r[BX]=0xfff0;
    for(unsigned i=0;i<24;i++) {
        code[2]=(uint8_t)(13+i*9);
        install(code,sizeof code);
        fast.r[CX]=slow.r[CX]=121;
        REQUIRE(step_both(71+i));REQUIRE(step_both(363-71-i));
        report[7]=i;
        REQUIRE(fast.ip==262&&!fast.r[CX]);
        REQUIRE(fast.compiled==i+1);
    }
    REQUIRE(fast.compiled==24&&fast.native_steps>6000);
    /* First revoke an identical block without touching its old bytes.
       The unchanged key must still trigger recompilation. Then displace
       the whole compact cache and revisit the same loop once more. */
    pc_discard_native();
    install(code,sizeof code);fast.r[CX]=slow.r[CX]=121;
    REQUIRE(step_both(363)&&fast.compiled==25&&same_memory());
    pc_discard_native();
    unsigned ticket=borrow_scratch(LOADER,SE30_STACK-SE30_CACHE);
    REQUIRE(ticket&&!borrow_scratch(CANVAS,64*342));
    for(unsigned i=0;i<SE30_CACHE_SLOTS*SE30_SECTOR;i++)
        ((volatile uint8_t *)SE30_CACHE)[i]=0xa5;
    install(code,sizeof code);fast.r[CX]=slow.r[CX]=121;
    REQUIRE(step_both(363)&&fast.compiled==25&&same_memory());
    REQUIRE(*(volatile uint8_t *)SE30_CACHE==0xa5);
    REQUIRE(surrender(&scratch_lease,LOADER,ticket));
    install(code,sizeof code);fast.r[CX]=slow.r[CX]=121;
    REQUIRE(step_both(363)&&fast.compiled==26&&same_memory());
    code[5]=0;install(code,sizeof code);
    fast.r[CX]=slow.r[CX]=80;
    REQUIRE(step_both(3)&&fast.ip==262);
    REQUIRE(same_memory());
    report[7]=fast.native_steps;
    /* Compare register encodings, both directions, and all CL shifts
       supported by this translator. DL is a byte counter with live DH. */
    static const uint8_t operations[]={1,3,0x29,0x2b,0x31,0x33};
    uint8_t regloop[]={0xb1,0,0xd3,0xe0,1,0xd8,0xfe,0xca,0x75,0xf6};
    for(unsigned i=0;i<102;i++) {
        regloop[1]=i%17;regloop[4]=operations[i/17];
        install(regloop,sizeof regloop);
        fast.r[AX]=slow.r[AX]=0xa145;
        fast.r[DX]=slow.r[DX]=0x8091;
        unsigned prior=fast.native_steps;
        REQUIRE(step_both(312)&&step_both(413));
        REQUIRE(fast.native_steps-prior>650&&fast.r[DX]==0x8000);
    }
    /* Reading the counter in the body requires per-iteration DEC. */
    uint8_t triangular[]={1,0xc8,0x49,0x75,0xfb};
    install(triangular,sizeof triangular);
    fast.r[CX]=slow.r[CX]=200;
    unsigned prev=fast.native_steps;
    REQUIRE(step_both(299)&&step_both(301)&&fast.native_steps-prev>500);
    /* Split an odd, overlapping move and fill at every remainder. */
    uint8_t strings[]={0xf3,0xab,0xf3,0xa5};
    for(unsigned i=1;i<=33;i++) {
        install(strings,sizeof strings);
        fast.r[DI]=slow.r[DI]=0x301;
        fast.r[AX]=slow.r[AX]=0xcd00+i;
        fast.r[CX]=slow.r[CX]=37;
        REQUIRE(step_both(i)&&step_both(37-i));
        fast.r[SI]=slow.r[SI]=0x300;
        fast.r[DI]=slow.r[DI]=0x301;
        fast.r[CX]=slow.r[CX]=37;
        REQUIRE(step_both(i)&&step_both(37-i)&&same_memory());
    }
    /* Forward JE skips one INC. Force both the hot edge and side exit,
       then check the local byte, loop variable, registers and flags. */
    REQUIRE(start("CHECK.COM"));
    static const uint8_t frame[]={
        0xff,0x46,0xfe,0x8b,0x46,0xfe,0x88,0x46,0xfc,
        0x80,0x7e,0xfc,3,0x74,1,0x43,0x83,0x7e,0xfe,9,0x75,0xea
    };
    install(frame,sizeof frame);fast.r[BP]=slow.r[BP]=0x200;
    REQUIRE(step_both(71)&&fast.r[BX]==8&&fast.native_steps>0&&same_memory());

    /* A nested transfer reaches the last word of CGA, then crosses the
       aperture. The guarded version must report the same fault and IP. */
    REQUIRE(start("CHECK.COM"));
    static const uint8_t copy[]={
        0x1e,0x8e,0xdd,0xb1,2,0x26,0x8b,0x14,0x89,0x15,
        0x83,0xc6,2,0x83,0xc7,2,0xfe,0xc9,0x75,0xf1,
        0x1f,0x83,0xc3,1,0x48,0x75,0xe5
    };
    install(copy,sizeof copy);
    fast.r[BP]=slow.r[BP]=CGA>>4;fast.r[AX]=slow.r[AX]=7;
    fast.r[SI]=slow.r[SI]=0x200;fast.r[DI]=slow.r[DI]=0x3ff0;
    for(unsigned i=0;i<24;i++) fast.ram[0x10200+i]=slow.ram[0x10200+i]=i;
    REQUIRE(step_both(150)&&fast.bails==1&&fast.native_steps==38);
    REQUIRE(fast.stop==BAD_MEM&&fast.detail==CGA+16384&&same_memory());
    return 3;
}
