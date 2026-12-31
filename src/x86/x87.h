/* Guest instruction and little-endian memory adapter. Numeric work runs
   on the native CPU. Finite extended values narrow to binary64 on load. */
#include "numeric.h"
static void fp_drop(Numeric *f) {
    f->depth--;
    for(unsigned i=0;i<f->depth;i++) f->st[i]=f->st[i+1];
}
static int fp_push(Numeric *f,double v) {
    if(f->depth>=8) return 0;
    for(unsigned i=f->depth;i;i--) f->st[i]=f->st[i-1];
    f->depth++;f->st[0]=v;return 1;
}
static void fp_compare(Numeric *f,double a,double b) {
    f->status&=~0x4700;
    f->status|=a==b?0x4000:a<b?0x100:a>b?0:0x4500;
}
static int fp_register(PC *p,unsigned op,unsigned m) {
    Numeric *f=&p->numeric;
    unsigned i=m&7;
    if(op==0xdb&&m==0xe2) {f->status&=0x7f00;return 1;}
    if(op==0xdb&&m==0xe3) {f->status=f->depth=0;f->control=0x37f;return 1;}
    if(op==0xdf&&m==0xe0) {p->r[AX]=f->status|((-f->depth&7)<<11);return 1;}
    if(op==0xd9&&m>=0xe8&&m<=0xee) {
        static const double values[]={1,3.3219280948873623,1.4426950408889634,
            3.141592653589793,0.3010299956639812,0.6931471805599453,0};
        return fp_push(f,values[i]);
    }
    if(!f->depth) return 0;
    double x=f->st[0],y=f->depth>1?f->st[1]:0;
    if(op==0xdd&&m>=0xd0&&m<=0xdf&&i<f->depth) {
        f->st[i]=x;if(m&8) fp_drop(f);return 1;
    }
    if(op!=0xd9) return 0;
    if(m<0xc8) return i<f->depth&&fp_push(f,f->st[i]);
    if(m<0xd0&&i<f->depth) {f->st[0]=f->st[i];f->st[i]=x;return 1;}
    switch(m) {
    case 0xe0:f->st[0]=-x;return 1;
    case 0xe1:f->st[0]=magnitude(x);return 1;
    case 0xe4:fp_compare(f,x,0);return 1;
    case 0xe5:{
        RealBits r={.value=x};
        f->status=(f->status&~0x4700)|(r.bits>>63?512:0)|
            (x==0?0x4000:((r.bits>>52)&2047)!=2047?0x400:(r.bits<<12)?0x100:0x500);
        return 1;
    }
    case 0xf0:if(magnitude(x)>1) return 0;
        f->st[0]=exp_two_minus_one(x);return 1;
    case 0xfe:case 0xff:case 0xf2:
        if(!(magnitude(x)<1048576)) {f->status|=0x400;return 1;}
        if(m==0xf2&&f->depth==8) return 0;
        f->status&=~0x400;
        f->st[0]=circular(x,m==0xff);
        if(m==0xf2) {f->st[0]/=circular(x,1);return fp_push(f,1);}
        return 1;
    case 0xfa:if(x<0) {f->status|=1;return 1;}
        f->st[0]=square_root(x);return 1;
    case 0xfc:f->st[0]=integer_round(x,f->control>>10);return 1;
    }
    if(f->depth<2) return 0;
    switch(m) {
    case 0xf1:if(x<=0) {f->status|=1;return 1;}
        f->st[1]=y*log_two(x);fp_drop(f);return 1;
    case 0xf3:f->st[1]=angle(y,x);fp_drop(f);return 1;
    case 0xf8:{
        if(!y||!(magnitude(x/y)<4503599627370496.0)) return 0;
        double q=integer_round(x/y,3);
        unsigned bits=(unsigned)(int64_t)q;
        f->st[0]=x-q*y;
        f->status=(f->status&~0x4700)|((bits&4)<<6)|((bits&2)<<13)|((bits&1)<<9);
        return 1;
    }
    case 0xfd:if(!(magnitude(y)<32768)) return 0;
        f->st[0]=binary_scale(x,(int)y);return 1;
    }
    return 0;
}
static int fp_instruction(PC *p,unsigned op,int seg) {
    Numeric *f=&p->numeric;
    unsigned m=fetch(p),i=m&7,fn=(m>>3)&7;
    if(p->stop) return 0;
    double b=0;
    if(m>=192) {
        if(op&1) return fp_register(p,op,m);
        if(op==0xde&&m==0xd9&&f->depth>=2) {
            fp_compare(f,f->st[0],f->st[1]);fp_drop(f);fp_drop(f);return 1;
        }
        if(i>=f->depth||op==0xda) return 0;
        b=f->st[i];
    } else {
        unsigned size=op<0xdc?4:op<0xde?8:2,offset=0;
        int store=0,integer=op&2;
        if(op&1) {
            if(op==0xdb&&(fn==5||fn==7)) {size=10;integer=0;}
            else if(op==0xdf&&(fn==5||fn==7)) size=8;
            else if((op==0xd9&&(fn==5||fn==7))||(op==0xdd&&fn==7)) size=2;
            else if(fn!=0&&fn!=2&&fn!=3) return 0;
            store=fn==2||fn==3||fn==7;
        }
        unsigned a=decode(p,op,m,seg,&offset,size,store);
        if(p->stop) return 0;
        if(op==0xd9&&fn==5) {f->control=word(p,a);return 1;}
        if(op==0xd9&&fn==7) {putw16(p,a,f->control);return 1;}
        if(op==0xdd&&fn==7) {putw16(p,a,f->status|((-f->depth&7)<<11));return 1;}
        union {uint32_t bits;float value;} single;
        RealBits r={.bits=0};
        if(store) {
            if(!f->depth) return 0;
            double x=f->st[0];
            if(integer) {
                x=integer_round(x,f->control>>10);
                double limit=binary_scale(1,8*size-1);
                if(!(x>=-limit&&x<limit)) {f->status|=1;x=-limit;}
                r.bits=(uint64_t)(int64_t)x;
            } else if(size==4) {single.value=(float)x;r.bits=single.bits;}
            else {
                r.value=x;
                if(size==10) {
                    unsigned exponent=(r.bits>>52)&2047,sign=(r.bits>>48)&0x8000;
                    if(!exponent&&x!=0) return 0;
                    putw16(p,a+8,sign|(exponent==2047?32767:exponent?exponent+15360:0));
                    r.bits=(r.bits<<11)|((uint64_t)!!exponent<<63);
                }
            }
            for(unsigned j=0;j<size&&j<8;j++) {p->ram[a+j]=(uint8_t)r.bits;r.bits>>=8;}
            if(fn!=2) fp_drop(f);
            return 1;
        }
        for(unsigned j=size>8?8:size;j;j--) r.bits=(r.bits<<8)|p->ram[a+j-1];
        if(integer) b=size==2?(int16_t)r.bits:size==4?(int32_t)r.bits:(double)(int64_t)r.bits;
        else if(size==4) {single.bits=(uint32_t)r.bits;b=single.value;}
        else if(size==10) {
            unsigned e=word(p,a+8),exponent=e&32767;
            if(exponent&&(!(r.bits>>63)||exponent<=15360||exponent>=17407)) return 0;
            if(!exponent&&r.bits) return 0;
            r.bits=((uint64_t)(e>>15)<<63)|((uint64_t)(exponent?exponent-15360:0)<<52)|
                   ((r.bits<<1)>>12);
            b=r.value;
        } else b=r.value;
        if(op&1) return fp_push(f,b);
    }
    if(!f->depth) return 0;
    double x=f->st[0];
    if(fn==2||fn==3) {
        fp_compare(f,x,b);if(fn==3) fp_drop(f);return 1;
    }
    unsigned dest=0;
    if(m>=192&&op>=0xdc) {dest=i;if(fn>=4) fn^=1;double t=b;b=x;x=t;}
    if(fn&1&&fn>=4) {double t=b;b=x;x=t;}
    if(fn==0) x+=b;
    else if(fn==1) x*=b;
    else if(fn<6) x-=b;
    else if(b==0) {f->status|=x==0?1:4;RealBits r={.bits=UINT64_C(0x7ff0000000000000)};x=x<0?-r.value:r.value;}
    else x/=b;
    f->st[dest]=x;
    if(m>=192&&op==0xde) fp_drop(f);
    return 1;
}
