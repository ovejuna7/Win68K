#include "report.h"
MAIN {
    unsigned i,j,flags,sp,ds;
    HGLOBAL h,h2;
    BYTE FAR *p;
    UNUSED;
    begin(6);
    for(i=0;i<10;i++){
        flags=0;sp=getsp();ds=getds();
        h=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,257L);
        if(h) {
            flags|=1;
            if(GlobalSize(h)>=257) flags|=2;
            p=GlobalLock(h);
            if(p){
                for(j=0;j<257&&!p[j];j++){}
                if(j==257) flags|=4;
                for(j=0;j<257;j++)p[j]=(BYTE)(j*17+i);
                if(!GlobalUnlock(h))flags|=8;
                h2=GlobalReAlloc(h,513L,GMEM_MOVEABLE|GMEM_ZEROINIT);
                if(h2){
                    h=h2;flags|=16;
                    p=GlobalLock(h);
                    if(p){
                        for(j=0;j<257&&p[j]==(BYTE)(j*17+i);j++){}
                        if(j==257)flags|=32;
                        for(j=257;j<513&&!p[j];j++){}
                        if(j==513)flags|=64;
                        GlobalUnlock(h);
                    }
                }
            }
            if(!GlobalFree(h))flags|=128;
        }
        line('M');byteout(i);byteout(flags);wordout(getsp()-sp);byteout(ds==getds());eol();
    }
    return finish("B:\\Q006.TXT");
}
