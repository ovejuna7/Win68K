/* Observe the current and explicit DGROUP heaps with a hole below a pin. */
#include "report.h"
static void shrink(unsigned sel,unsigned minimum) {
    unsigned sp=getsp(),ds=getds(),size;
    size=LocalShrink((HLOCAL)sel,minimum);
    line('S');byteout(!!sel);wordout(minimum);wordout(size);
    wordout(getsp()-sp);byteout(ds==getds());eol();
}
MAIN {
    HLOCAL fixed,hole,moving,again;
    BYTE NEAR *f,*p,*q;
    unsigned i,ds=getds(),sp=getsp();
    UNUSED;
    begin(10);
    line('D');wordout(ds);wordout((unsigned)app);eol();
    fixed=LocalAlloc(LMEM_FIXED,64);
    hole=LocalAlloc(LMEM_FIXED,256);
    moving=LocalAlloc(LMEM_MOVEABLE,128);
    if(!fixed||!hole||!moving)return 20;
    f=(BYTE NEAR *)fixed;
    p=LocalLock(moving);
    if(!p||LocalFree(hole))return 21;
    for(i=0;i<128;i++)p[i]=(BYTE)(i+1);
    f[63]=93;
    shrink(0,0xffff);
    shrink(0,512);
    shrink(ds,0);
    line('P');byteout(f[63]==93);byteout((LocalFlags(moving)&255)==1);
    byteout(p[127]==128);eol();
    LocalUnlock(moving);
    shrink(0,0);
    shrink(ds,0);
    q=LocalLock(moving);
    if(!q)return 22;
    for(i=0;i<128&&q[i]==(BYTE)(i+1);i++){}
    line('M');byteout(q!=p);byteout(i==128);byteout(f[63]==93);eol();
    LocalUnlock(moving);
    line('F');byteout(!LocalFree(moving));byteout(!LocalFree(fixed));eol();
    shrink(0,0);
    again=LocalAlloc(LMEM_FIXED,8192);
    if(!again)return 23;
    shrink(0,0);
    if(LocalFree(again))return 24;
    shrink(ds,4096);
    shrink(ds,4096);
    shrink(0,0);
    again=LocalAlloc(LMEM_FIXED,1024);
    line('A');byteout(!!again);byteout(again&&!LocalFree(again));eol();
    shrink(ds,0);
    line('X');wordout(getsp()-sp);byteout(ds==getds());eol();
    return finish("B:\\Q010.TXT");
}
