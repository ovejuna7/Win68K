#include "report.h"
static BYTE src[128],dst[128],buf[144];
static void test(unsigned i) {
    unsigned j,sp,ds,ok=0,guard=1,rest=0,freed=0,stage=0,clip=0;
    LONG n=0;
    HDC s,d;
    HBITMAP a,b;
    HGDIOBJ u=0,v=0;
    for(j=0;j<144;j++) buf[j]=(BYTE)(0x5a^j);
    sp=getsp();ds=getds();
    s=CreateCompatibleDC(NULL);d=CreateCompatibleDC(NULL);
    a=CreateBitmap(64,16,1,1,src);b=CreateBitmap(64,16,1,1,dst);
    if(!s||!d||!a||!b) stage=1;
    else {
        u=SelectObject(s,a);v=SelectObject(d,b);
        if(!u||!v) stage=2;
        else {
            if(i%3==2) clip=IntersectClipRect(d,20,5,36,10);
            if(i%3==2 && !clip) stage=3;
            else ok=!!BitBlt(d,i%3==1?13:16,4,32,8,s,8,2,SRCCOPY);
        }
        if(u && SelectObject(s,u)==a) rest|=1;
        if(v && SelectObject(d,v)==b) rest|=2;
        if(rest==3) n=GetBitmapBits(b,128L,buf+8);
    }
    if(a && DeleteObject(a)) freed|=1;
    if(b && DeleteObject(b)) freed|=2;
    if(s && DeleteDC(s)) freed|=4;
    if(d && DeleteDC(d)) freed|=8;
    for(j=0;j<144;j++) if((j<8||j>=136)&&buf[j]!=(BYTE)(0x5a^j)) guard=0;
    line('B');byteout(i);byteout(stage);byteout(clip);byteout(ok);
    byteout(rest);wordout(HIWORD(n));wordout(LOWORD(n));byteout(guard);byteout(freed);
    wordout(getsp()-sp);byteout(ds==getds());
    for(j=8;j<136;j++) byteout(buf[j]);
    eol();
}
MAIN {
    unsigned i;
    UNUSED;
    begin(1);
    for(i=0;i<128;i++) {
        /* Stripe phase changes by row. A moving notch tests source mapping. */
        src[i]=(BYTE)(((i/8)&1?0x55:0xaa)^((i%8)==(i/8)%8?1<<(i/8%8):0));
        dst[i]=(BYTE)(0x39+37*i);
    }
    for(i=0;i<12;i++) test(i);
    return finish("B:\\Q001.TXT");
}
