/* Integer real mode. One REP iteration is one scheduling unit. The saved
   instruction address includes all prefixes, including across an interrupt. */
#include "pc.h"
#include "../platform/se30/reservations.h"
Lease scratch_lease;

static inline unsigned fetch(PC *p) {
    if(p->ne.active) {
        unsigned off=p->ip++,sel=p->s[CS];
        unsigned a=ne_map(p,sel,off,1,0);
        if(a) return p->ram[a];
        /* A linker can omit a trailing zero operand from the file.
           ne_step still requires every instruction to start in file
           bytes. Only the declared zero-fill tail supplies operands. */
        for(unsigned i=0;i<p->ne.nseg;i++) {
            NESegment *s=p->ne.seg+i;
            if(s->sel==sel&&s->code&&off>=s->file&&off<s->size) return 0;
        }
        fault(p,BAD_MEM,(sel<<16)|off);return 0;
    }
    unsigned a=linear(p->s[CS],p->ip++);
    return a<p->capacity?p->ram[a]:rd(p,a);
}
static unsigned imm(PC *p) { unsigned l=fetch(p); return l+256*fetch(p); }
static unsigned value(PC *p,int w) { return w?imm(p):fetch(p); }
static unsigned reg(PC *p,unsigned i,int w) {
    if(w) return p->r[i];
    return i<4?lo(p->r[i]):hi(p->r[i-4]);
}
static void assign(PC *p,unsigned i,int w,unsigned x) {
    if(w) p->r[i]=x;
    else if(i<4) setlo(p->r+i,x);
    else p->r[i-4]=lo(p->r[i-4])+(x<<8);
}
static unsigned address(PC *p,int seg,unsigned off,unsigned width,int write) {
    if(p->ne.active) return ne_address(p,p->s[seg],(uint16_t)off,width,write);
    return linear(p->s[seg],off);
}
static void push(PC *p,unsigned x) {
    if(p->ne.active && p->r[SP]<p->ne.stack+2) {fault(p,BAD_MEM,p->r[SP]);return;}
    p->r[SP]-=2;
    unsigned at=address(p,SS,p->r[SP],2,1);
    if(!p->stop) putw16(p,at,x);
}
static unsigned pop(PC *p) {
    if(p->ne.active && p->r[SP]+2u>p->ne.top) {fault(p,BAD_MEM,p->r[SP]);return 0;}
    unsigned x=word(p,address(p,SS,p->r[SP],2,0));
    p->r[SP]+=2;
    return x;
}
/* Only register-only DOS services and explicit selector-aware transfers
   are safe here. Never pass a protected pointer to real-mode linear(). */
void pc_win_dos(PC *p) {
    switch(hi(p->r[AX])) {
    case 0x30:case 0x4c:case 0x2a:case 0x2c:pc_int(p,33);return;
    case 0x44:
        /* Get device information is register-only. Other IOCTL requests
           can carry a real-mode buffer and must stay out of this path. */
        if(p->r[AX]==0x4400) {pc_int(p,33);return;}
        break;
    case 0x43:
        if(p->r[AX]==0x4300) {
            char path[128];unsigned i=0;
            for(;i<sizeof path;i++) {
                unsigned b=ne_address(p,p->s[DS],p->r[DX]+i,1,0);
                if(!b) return;
                path[i]=p->ram[b];if(!path[i]) break;
            }
            File file;
            unsigned err=i==sizeof path?3:pc_open(p,&file,path);
            if(err) {p->flags|=CF;p->r[AX]=err;}
            else {close_file(&file);p->flags&=~CF;p->r[CX]=32;}
            return;
        }
    }
    p->flags|=CF;p->r[AX]=1;
}
static void interrupt(PC *p,unsigned n) {
    if(p->ne.active) {
        if(n==33) pc_win_dos(p);
        else if(n==0x2f&&p->r[AX]==0x1600) {
            p->r[AX]=0; /* No enhanced-mode virtual machine manager. */
        }
        else if(n==0x2f&&p->r[AX]==0x1500) {
            p->r[BX]=p->r[CX]=0; /* no MSCDEX drives */
        }
        else if(n==0x11) pc_int(p,n); /* read-only virtual equipment word */
        else fault(p,BAD_INT,n);
        return;
    }
    unsigned ip=word(p,n*4),cs=word(p,n*4+2);
    if(cs||ip) {
        push(p,p->flags); push(p,p->s[CS]); push(p,p->ip);
        p->flags&=~(IFL|TF); p->s[CS]=cs; p->ip=ip;
    } else if(!n) fault(p,DIVIDE,0);
    else pc_int(p,n);
}

/* Register operands occupy a distinct range above the physical bus. */
enum { REG=0x100000 };
static unsigned decode(PC *p,unsigned op,unsigned m,int seg,unsigned *offset,unsigned span,int write) {
    unsigned n=m&7,a=0;
    if(m>=192) return REG+n;
    uint16_t *r=p->r;
    int d=DS;
    switch(n) {
    case 0:a=r[BX]+r[SI];break;
    case 1:a=r[BX]+r[DI];break;
    case 2:a=r[BP]+r[SI];d=SS;break;
    case 3:a=r[BP]+r[DI];d=SS;break;
    case 4:a=r[SI];break;
    case 5:a=r[DI];break;
    case 6:if(m<64) a=imm(p); else {a=r[BP];d=SS;} break;
    case 7:a=r[BX];break;
    }
    if(m>=128) a+=imm(p);
    else if(m>=64) a+=(int8_t)fetch(p);
    *offset=(uint16_t)a;
    if(op==0x8d) return 0; /* LEA only computes the offset. */
    if(span) return address(p,seg<0?d:seg,a,span,write);
    unsigned width=1+(op&1);
    if(op==0x8c||op==0x8e) width=2;
    if(op==0xc4||op==0xc5||(op==0xff&&((m&56)==24||(m&56)==40))) width=4;
    return address(p,seg<0?d:seg,a,width,0);
}
static unsigned get(PC *p,unsigned a,int w) {
    if(a<p->capacity-1) return p->ram[a]+(w?256*p->ram[a+1]:0);
    if(a>=REG) return reg(p,a-REG,w);
    return w?word(p,a):rd(p,a);
}
static void put(PC *p,unsigned a,int w,unsigned x) {
    if(p->ne.active&&a<REG&&!ne_writable(p,a,w+1)) {
        fault(p,BAD_MEM,a);return;
    }
    if(a<p->capacity-1) {p->ram[a]=x;if(w) p->ram[a+1]=x>>8;}
    else if(a>=REG) assign(p,a-REG,w,x);
    else if(w) putw16(p,a,x);
    else wr(p,a,x);
}
static unsigned szp(unsigned x,unsigned sign) {
    unsigned nibble=(x^(x>>4))&15;
    return (x?0:ZF)|(x&sign?SF:0)|((0x9669>>nibble&1)*PF);
}
static unsigned alu(PC *p,unsigned fn,int w,unsigned a,unsigned b) {
    unsigned mask=w?65535:255,sign=mask/2+1,x,flags=0;
    unsigned carry=(fn==2||fn==3)?p->flags&CF:0;
    switch(fn) {
    case 1:x=a|b;break;
    case 4:x=a&b;break;
    case 6:x=a^b;break;
    default:{
        int sub=fn==3||fn>=5;
        x=sub?a-b-carry:a+b+carry;
        flags=(x>mask?CF:0)|((x^a^b)&AF);
        if(((sub?(a^b):~(a^b))&(a^x)&sign)) flags|=OF;
    }}
    x&=mask;
    p->flags=(p->flags&~(CF|AF|OF|ZF|SF|PF))|flags|szp(x,sign);
    return x;
}
static unsigned incdec(PC *p,int dec,int w,unsigned a) {
    unsigned carry=p->flags&CF,x=alu(p,dec?5:0,w,a,1);
    p->flags=(p->flags&~CF)|carry;
    return x;
}
static int condition(unsigned flags,unsigned cc) {
    int less=!!(flags&SF)!=!!(flags&OF),test;
    switch((cc>>1)&7) {
    case 0:test=flags&OF;break;
    case 1:test=flags&CF;break;
    case 2:test=flags&ZF;break;
    case 3:test=flags&(CF|ZF);break;
    case 4:test=flags&SF;break;
    case 5:test=flags&PF;break;
    case 6:test=less;break;
    default:test=less||(flags&ZF);
    }
    return !!test^(cc&1);
}
static unsigned shift(PC *p,int fn,int w,unsigned x,unsigned count) {
    if(!count) return x;
    unsigned mask=w?65535:255,sign=mask/2+1,old=x,c=p->flags&CF;
    while(count--) {
        unsigned prev=c;
        if(fn&1) {
            c=x&1;
            x=(x>>1)|((fn==1?c:fn==3?prev:fn==7&&!!(x&sign))*sign);
        } else {
            c=!!(x&sign);
            x=((x<<1)&mask)|(fn==0?c:fn==2?prev:0);
        }
    }
    p->flags=(p->flags&~(CF|OF))|c|(((old^x)&sign)?OF:0);
    if(fn>=4) p->flags=(p->flags&~(ZF|SF|PF))|szp(x,sign);
    return x;
}
static void product(PC *p,int fn,int w,unsigned x) {
    uint16_t *r=p->r;
    int sign=fn&1;
    unsigned a=reg(p,AX,w),mask=w?65535:255;
    int b=sign?(w?(int16_t)x:(int8_t)x):(int)x;
    if(fn<6) {
        int left=w?(int16_t)a:(int8_t)a;
        unsigned z=sign?(unsigned)(left*b):a*x;
        int full=sign?((int32_t)z!=(w?(int16_t)z:(int8_t)z)):z>mask;
        p->flags=(p->flags&~(CF|OF))|(full?CF|OF:0);
        r[AX]=z;
        if(w) r[DX]=z>>16;
    } else {
        unsigned dividend=r[AX]+(w?((unsigned)r[DX]<<16):0),q,t;
        if(!b) {interrupt(p,0);return;}
        if(sign) {
            int d=w?(int32_t)dividend:(int16_t)dividend;
            if(dividend==0x80000000u&&b==-1) {interrupt(p,0);return;}
            q=d/b;t=d%b;
            if((int32_t)q!=(w?(int16_t)q:(int8_t)q)) {interrupt(p,0);return;}
        } else {
            q=dividend/x;t=dividend%x;
            if(q>mask) {interrupt(p,0);return;}
        }
        r[AX]=w?q:(q&255)+(t<<8);
        if(w) r[DX]=t;
    }
}
static void string_op(PC *p,unsigned op,int seg,int rep) {
    uint16_t *r=p->r;
    if(rep&&!r[CX]) return;
    int w=op&1,delta=(p->flags&DF)?-1-w:1+w;
    unsigned group=op&254;
    unsigned src=(group==0xaa||group==0xae)?0:address(p,seg,r[SI],w+1,0);
    unsigned dst=group==0xac?0:address(p,ES,r[DI],w+1,group==0xaa||group==0xa4);
    switch(group) {
    case 0xa4:put(p,dst,w,get(p,src,w));break;
    case 0xa6:alu(p,7,w,get(p,src,w),get(p,dst,w));break;
    case 0xaa:put(p,dst,w,reg(p,AX,w));break;
    case 0xac:assign(p,AX,w,get(p,src,w));break;
    case 0xae:alu(p,7,w,reg(p,AX,w),get(p,dst,w));break;
    }
    if(group!=0xaa&&group!=0xae) r[SI]+=delta;
    if(group!=0xac) r[DI]+=delta;
    if(rep&&--r[CX]) {
        if((group==0xa6||group==0xae)&&!!(p->flags&ZF)!=(rep==0xf3)) return;
        p->ip=p->start;
    }
}
/* The software x87 register path otherwise inlines large binary64
   helpers repeatedly. Keep the instruction loop at the selected level. */
#if defined(__m68k__) && defined(__GNUC__) && !defined(__clang__) && !defined(WIN68K_FP_SPEED)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
#include "x87.h"
#if defined(__m68k__) && defined(__GNUC__) && !defined(__clang__) && !defined(WIN68K_FP_SPEED)
#pragma GCC pop_options
#endif
static unsigned wide_get(PC *p,unsigned a) {
    if(a>=REG) return p->r[a-REG]|(unsigned)p->high[a-REG]<<16;
    return word(p,a)|(unsigned)word(p,a+2)<<16;
}
static void wide_put(PC *p,unsigned a,unsigned value) {
    if(a>=REG) {p->r[a-REG]=value;p->high[a-REG]=value>>16;}
    else {putw16(p,a,value);putw16(p,a+2,value>>16);}
}
/* Only the 16-bit addressing forms with 386 operand size. Unsupported
   forms fault before stores, with no effect on the DOS decoder. */
static int wide_data(PC *p,unsigned op,int seg) {
    unsigned off=0;
    if(op==0xc1||op==0xd1||op==0xd3) {
        unsigned m=fetch(p),fn=(m>>3)&7;
        if(fn!=4&&fn!=5&&fn!=7) return 0;
        unsigned a=decode(p,op,m,seg,&off,4,1);
        unsigned count=(op==0xc1?fetch(p):op==0xd1?1:p->r[CX])&31;
        if(!count||p->stop) return 1;
        unsigned x=wide_get(p,a),z=fn==4?x<<count:fn==5?x>>count:(unsigned)((int32_t)x>>count);
        unsigned carry=(x>>(fn==4?32-count:count-1))&1;
        p->flags=(p->flags&~(CF|OF|ZF|SF|PF))|carry|szp(z,0x80000000u)|
                 ((x^z)&0x80000000u?OF:0);
        wide_put(p,a,z);return 1;
    }
    if(op==0xf7) {
        unsigned m=fetch(p),fn=(m>>3)&7;
        if(fn<4||fn>6) return 0;
        unsigned a=decode(p,op,m,seg,&off,4,0);
        if(p->stop) return 1;
        unsigned x=wide_get(p,REG+AX),y=wide_get(p,a);
        if(fn==6) {
            unsigned rem=wide_get(p,REG+DX);
            if(rem>=y) {fault(p,DIVIDE,0);return 1;}
            for(int i=0;i<32;i++) {
                unsigned carry=rem>>31;
                rem=(rem<<1)|(x>>31);x<<=1;
                if(carry||rem>=y) {rem-=y;x++;}
            }
            wide_put(p,REG+AX,x);wide_put(p,REG+DX,rem);
            return 1;
        }
        uint64_t product=fn==4?(uint64_t)x*y:(uint64_t)((int64_t)(int32_t)x*(int32_t)y);
        wide_put(p,REG+AX,(unsigned)product);wide_put(p,REG+DX,product>>32);
        int overflow=fn==4?!!(product>>32):product!=(uint64_t)(int64_t)(int32_t)product;
        p->flags=(p->flags&~(CF|OF))|(overflow?CF|OF:0);
        return 1;
    }
    if(op==0x0f) {
        unsigned ext=fetch(p);
        if((ext&0xf6)!=0xb6) return 0;
        unsigned m=fetch(p),w=ext&1;
        unsigned a=decode(p,ext,m,seg,&off,1+w,0);
        if(!p->stop) {
            unsigned x=get(p,a,w);
            if(ext&8) x=w?(int16_t)x:(int8_t)x;
            wide_put(p,REG+((m>>3)&7),x);
        }
        return 1;
    }
    if(op==0xa1||op==0xa3) {
        unsigned a=address(p,seg<0?DS:seg,imm(p),4,op==0xa3);
        if(!p->stop) wide_put(p,op==0xa1?REG:a,wide_get(p,op==0xa1?a:REG));
        return 1;
    }
    if(op!=0x89&&op!=0x8b&&op!=0x31&&op!=0x33&&op!=0x39&&op!=0x3b&&
       op!=0x85&&op!=0x0b&&op!=0x09&&op!=0x83&&op!=0x81&&
       op!=1&&op!=3&&op!=0x29&&op!=0x2b&&op!=0x21&&op!=0x23) return 0;
    unsigned m=fetch(p),n=(m>>3)&7,immop=op==0x83||op==0x81;
    unsigned fn=immop?n:op==0x85?4:op>>3;
    if(immop&&(fn==2||fn==3)) return 0;
    int reverse=!immop&&(op&2),test=op==0x85||fn==7;
    unsigned a=decode(p,op,m,seg,&off,4,!reverse&&!test),b=REG+n;
    if(p->stop) return 1;
    if(reverse) {unsigned tmp=a;a=b;b=tmp;}
    unsigned x=wide_get(p,a),y;
    if(op==0x83) y=(int8_t)fetch(p);
    else if(immop) {y=imm(p);y|=imm(p)<<16;}
    else y=wide_get(p,b);
    if(p->stop) return 1;
    if(op==0x89||op==0x8b) {wide_put(p,a,y);return 1;}
    unsigned z,flags=0;
    if(fn==1) z=x|y;
    else if(fn==4) z=x&y;
    else if(fn==6) z=x^y;
    else {
        z=fn?x-y:x+y;
        flags=((fn?x<y:z<x)?CF:0)|((z^x^y)&AF);
        if((fn?(x^y):~(x^y))&(x^z)&0x80000000u) flags|=OF;
    }
    p->flags=(p->flags&~(CF|AF|OF|ZF|SF|PF))|flags|szp(z,0x80000000u);
    if(!test) wide_put(p,a,z);
    return 1;
}
static void step(PC *p) {
    uint16_t *r=p->r,*s=p->s;
    unsigned op,rep=0,a=0,b=0,n=0,x,y,offset=0;
    int seg=-1;
    for(int i=0;;i++) {
        op=fetch(p);
        if(i==15) goto bad;
        if((op&0xe7)==0x26) seg=(op>>3)&3;
        else if(op==0xf2||op==0xf3) rep=op;
        else if(op!=0xf0) break;
    }
    if(p->ne.active&&op>=0xd8&&op<=0xdf) {
        if(!fp_instruction(p,op,seg)) fault(p,BAD_OP,(op<<8)|rd(p,ne_map(p,p->s[CS],p->ip-1,1,0)));
        return;
    }
    int ds=seg>=0?seg:DS,w=op&1;
    if(op>=0xb0&&op<=0xbf) { assign(p,op&7,op&8,value(p,op&8)); return; }
    if(op>=0x70&&op<=0x7f) {
        int delta=(int8_t)fetch(p);
        if(condition(p->flags,op)) p->ip+=delta;
        return;
    }
    if(op>=0x40&&op<0x50) { r[op&7]=incdec(p,op&8,1,r[op&7]);return; }
    if(op>=0x50&&op<0x58) { push(p,r[op&7]-(op==0x54&&!p->ne.active?2:0));return; }
    if(op>=0x58&&op<0x60) { x=pop(p); r[op&7]=x;return; }
    if(op>=0x90&&op<=0x97) { x=r[AX];r[AX]=r[op&7];r[op&7]=x;return; }
    if((op<64&&(op&7)<4)||(op>=128&&op<=143)||(op>=0xc4&&op<=0xc7)||
       (op>=0xd0&&op<=0xd3)||op==0xf6||op==0xf7||op>=0xfe) {
        unsigned m=fetch(p);
        n=(m>>3)&7; a=decode(p,op,m,seg,&offset,0,0); b=REG+n;
    }
    if(p->ne.active&&(op==0x69||op==0x6b||op==0xc0||op==0xc1)) {
        unsigned m=fetch(p);
        n=(m>>3)&7;
        a=decode(p,op,m,seg,&offset,0,0);
        x=get(p,a,w);
        if(op==0xc0||op==0xc1) put(p,a,w,shift(p,n,w,x,fetch(p)&31));
        else {
            int z=(int16_t)x*(op==0x69?(int16_t)imm(p):(int8_t)fetch(p));
            r[n]=z;
            p->flags=(p->flags&~(CF|OF))|(z==(int16_t)z?0:CF|OF);
        }
        return;
    }
    if(op<64&&(op&7)<6) {
        n=op>>3;
        if(op&4) { a=REG; y=value(p,w); }
        else {
            if(op&2) { x=a;a=b;b=x; }
            y=get(p,b,w);
        }
        x=alu(p,n,w,get(p,a,w),y);
        if(n!=7) put(p,a,w,x);
        return;
    }
    switch(op) {
    case 6:case 14:case 22:case 30:push(p,s[op>>3]);break;
    case 7:case 23:case 31:s[op>>3]=pop(p);break;
    case 0x60:
        if(!p->ne.active) goto bad;
        x=r[SP];
        for(unsigned i=0;i<8;i++) push(p,i==SP?x:r[i]);
        break;
    case 0x61:
        if(!p->ne.active) goto bad;
        for(int i=7;i>=0;i--) {x=pop(p);if(i!=SP) r[i]=x;}
        break;
    case 0xc8:{
        if(!p->ne.active) goto bad;
        unsigned frame=imm(p),level=fetch(p)&31;
        push(p,r[BP]);x=r[SP];
        for(unsigned j=1;j<level;j++) {
            unsigned at=address(p,SS,r[BP]-2*j,2,0);
            if(!at) return;
            push(p,word(p,at));
        }
        if(level) push(p,x);
        r[BP]=x;
        if(r[SP]<p->ne.stack+frame) {fault(p,BAD_MEM,r[SP]);return;}
        r[SP]-=frame;break;
    }
    case 0xc9:
        if(!p->ne.active) goto bad;
        r[SP]=r[BP];r[BP]=pop(p);break;
    case 0x68:case 0x6a:
        if(!p->ne.active) goto bad;
        push(p,op==0x68?imm(p):(uint16_t)(int8_t)fetch(p));break;
    case 0x66:{
        /* 386 PUSH dword from 16-bit address space. Check both words
           before changing SP, including when source aliases the stack. */
        if(!p->ne.active) goto bad;
        unsigned sub=fetch(p);
        if((sub&0xe7)==0x26) {seg=(sub>>3)&3;ds=seg;sub=fetch(p);}
        if(sub>=0x50&&sub<=0x5f) {
            unsigned index=REG+(sub&7);
            if(sub<0x58) {
                if(r[SP]<p->ne.stack+4) {fault(p,BAD_MEM,r[SP]);return;}
                x=wide_get(p,index);push(p,x>>16);push(p,x);
            } else {
                if(r[SP]+4u>p->ne.top) {fault(p,BAD_MEM,r[SP]);return;}
                x=pop(p);y=pop(p);if(!p->stop) wide_put(p,index,x|(y<<16));
            }
            return;
        }
        if(sub==0x6a||sub==0x68) {
            if(sub==0x6a) {x=(int8_t)fetch(p);y=x>>16;}
            else {x=imm(p);y=imm(p);}
            if(p->stop) return;
            if(r[SP]<p->ne.stack+4) {fault(p,BAD_MEM,r[SP]);return;}
            push(p,y);push(p,x);return;
        }
        if(sub>=0xb8&&sub<=0xbf) {
            x=imm(p);y=imm(p);
            if(!p->stop) {r[sub&7]=x;p->high[sub&7]=y;}
            return;
        }
        if(sub==0xa5||sub==0xab) {
            if(rep&&!r[CX]) return;
            if(sub==0xa5) {
                a=address(p,ds,r[SI],4,0);if(p->stop) return;
                x=word(p,a);y=word(p,a+2);
            } else {x=r[AX];y=p->high[AX];}
            b=address(p,ES,r[DI],4,1);if(p->stop) return;
            putw16(p,b,x);putw16(p,b+2,y);
            int delta=(p->flags&DF)?-4:4;
            if(sub==0xa5) r[SI]+=delta;
            r[DI]+=delta;
            if(rep&&--r[CX]) p->ip=p->start;
            return;
        }
        if(sub==0xc7) {
            unsigned m=fetch(p);
            if(m>=192||(m&56)) goto bad;
            a=decode(p,sub,m,seg,&offset,4,1);
            x=imm(p);y=imm(p);
            if(!p->stop) {putw16(p,a,x);putw16(p,a+2,y);}
            return;
        }
        if(wide_data(p,sub,seg)) return;
        if(sub!=0xff) goto bad;
        unsigned m=fetch(p);
        if(m>=192||(m&56)!=48) goto bad;
        a=decode(p,0xff,m,seg,&offset,4,0);
        if(p->stop) return;
        if(r[SP]<p->ne.stack+4) {fault(p,BAD_MEM,r[SP]);return;}
        x=word(p,a);y=word(p,a+2);
        push(p,y);push(p,x);return;
    }
    case 0x0f:
        if(!p->ne.active) goto bad;
        n=fetch(p);
        if(n>=0x80&&n<=0x8f) {
            int delta=(int16_t)imm(p);
            if(condition(p->flags,n)) p->ip+=delta;
            return;
        }
        /* 286 startup probes the low machine status word with SMSW AX. */
        if(n!=1||fetch(p)!=0xe0) goto bad;
        r[AX]=1;break;
    case 0x80:case 0x81:case 0x82:case 0x83:
        y=op==0x83?(uint16_t)(int8_t)fetch(p):value(p,w);
        x=alu(p,n,w,get(p,a,w),y);
        if(n!=7) put(p,a,w,x);
        break;
    case 0x84:case 0x85:alu(p,4,w,get(p,a,w),get(p,b,w));break;
    case 0x86:case 0x87:x=get(p,a,w);put(p,a,w,get(p,b,w));put(p,b,w,x);break;
    case 0x88:case 0x89:put(p,a,w,reg(p,n,w));break;
    case 0x8a:case 0x8b:assign(p,n,w,get(p,a,w));break;
    case 0x8c:if(n>3) goto bad;put(p,a,1,s[n]);break;
    case 0x8d:if(a>=REG) goto bad;r[n]=offset;break;
    case 0x8e:if(n>3||n==CS) goto bad;s[n]=get(p,a,1);break;
    case 0x8f:if(n) goto bad;put(p,a,1,pop(p));break;
    case 0x98:r[AX]=(int8_t)r[AX];break;
    case 0x99:r[DX]=(int16_t)r[AX]<0?65535:0;break;
    case 0x9a:case 0xea:
        x=imm(p);y=imm(p);
        if(op==0x9a) { push(p,s[CS]);push(p,p->ip); }
        s[CS]=y;p->ip=x;break;
    case 0x9b:break;
    case 0x9c:push(p,p->flags|0xf002);break;
    case 0x9d:p->flags=(pop(p)&0xfd5)|2;break;
    case 0x9e:setlo(&p->flags,(hi(r[AX])&0xd5)|2);break;
    case 0x9f:assign(p,4,0,p->flags);break;
    case 0xa0:case 0xa1:case 0xa2:case 0xa3:
        a=address(p,ds,imm(p),1+w,op&2);
        if(op&2) put(p,a,w,reg(p,AX,w));else assign(p,AX,w,get(p,a,w));
        break;
    case 0xa8:case 0xa9:alu(p,4,w,reg(p,AX,w),value(p,w));break;
    case 0xa4:case 0xa5:case 0xa6:case 0xa7:case 0xaa:case 0xab:case 0xac:case 0xad:case 0xae:case 0xaf:
        string_op(p,op,ds,rep);break;
    case 0xc2:case 0xc3:case 0xca:case 0xcb:
        x=w?0:imm(p);p->ip=pop(p);
        if(op&8) s[CS]=pop(p);
        r[SP]+=x;break;
    case 0xc4:case 0xc5:
        if(a>=REG) goto bad;
        r[n]=word(p,a);s[w?DS:ES]=word(p,a+2);break;
    case 0xc6:case 0xc7:if(n) goto bad;put(p,a,w,value(p,w));break;
    case 0xcc:interrupt(p,3);break;
    case 0xcd:interrupt(p,fetch(p));break;
    case 0xce:if(p->flags&OF) interrupt(p,4);break;
    case 0xcf:p->ip=pop(p);s[CS]=pop(p);p->flags=(pop(p)&0xfd5)|2;break;
    case 0xd0:case 0xd1:case 0xd2:case 0xd3:
        put(p,a,w,shift(p,n,w,get(p,a,w),op&2?lo(r[CX]):1));break;
    case 0xd4:
        x=fetch(p);if(!x) { interrupt(p,0);break; }
        r[AX]=(lo(r[AX])/x)*256+lo(r[AX])%x;
        p->flags=(p->flags&~(ZF|SF|PF))|szp(lo(r[AX]),128);break;
    case 0xd5:
        r[AX]=lo(hi(r[AX])*fetch(p)+lo(r[AX]));
        p->flags=(p->flags&~(ZF|SF|PF))|szp(r[AX],128);break;
    case 0xd7:setlo(r,rd(p,address(p,ds,r[BX]+lo(r[AX]),1,0)));break;
    case 0xe0:case 0xe1:case 0xe2:case 0xe3:
        x=fetch(p);
        if(op==0xe3?!r[CX]:--r[CX]&&(op==0xe2||!!(p->flags&ZF)==w)) p->ip+=(int8_t)x;
        break;
    case 0xe4:case 0xe5:case 0xe6:case 0xe7:case 0xec:case 0xed:case 0xee:case 0xef:
        if(p->ne.active) goto bad;
        x=op&8?r[DX]:fetch(p);
        if(op&2) {pc_out(p,x,lo(r[AX]));if(w) pc_out(p,x+1,hi(r[AX]));}
        else { y=pc_in(p,x); if(w) y+=256*pc_in(p,x+1);assign(p,AX,w,y); }
        break;
    case 0xe8:case 0xe9:case 0xeb:
        x=op==0xeb?(uint16_t)(int8_t)fetch(p):imm(p);
        if(op==0xe8) push(p,p->ip);
        p->ip+=x;break;
    case 0xf5:p->flags^=CF;break;
    case 0xf6:case 0xf7:
        x=get(p,a,w);
        if(n==0) alu(p,4,w,x,value(p,w));
        else if(n==2) put(p,a,w,~x);
        else if(n==3) put(p,a,w,alu(p,5,w,0,x));
        else if(n>=4) product(p,n,w,x);
        else goto bad;
        break;
    case 0xf8:case 0xf9:case 0xfa:case 0xfb:case 0xfc:case 0xfd:
        x=op<0xfa?CF:op<0xfc?IFL:DF;
        p->flags=(p->flags&~x)|(w?x:0);break;
    case 0xfe:case 0xff:
        x=get(p,a,w);
        if(n<2) put(p,a,w,incdec(p,n,w,x));
        else if(!w||n==7) goto bad;
        else if(n==6) push(p,x);
        else {
            if(n&1) {
                if(a>=REG) goto bad;
                y=word(p,a+2);
                if(n==3) push(p,s[CS]);
                s[CS]=y;
            }
            if(n<4) push(p,p->ip);
            p->ip=x;
        }
        break;
    default:bad:fault(p,BAD_OP,op);
    }
}
#include "loops.h"
#if defined(__m68k__) && defined(M7_FAST)
#include "native.h"
#endif

/* Keep one scheduling unit per element of REP. For forward ordinary RAM
   transfers the inner loop needs no instruction fetch. Preserve sequential
   overlap semantics, including an odd word displacement. */
static unsigned repeat(PC *p,unsigned op,unsigned seg,unsigned code,unsigned end,unsigned budget) {
    unsigned width=1+(op&1),move=(op&254)==0xa4;
    uint16_t *r=p->r;
    if((!move&&(op&254)!=0xaa)||!r[CX]||(p->flags&DF)) return 0;
    unsigned n=r[CX]<budget?r[CX]:budget,bytes=n*width;
    unsigned a=linear(p->s[seg],r[SI]),b=linear(p->s[ES],r[DI]);
    if(b+bytes>p->capacity||r[DI]+bytes>65536||(b<end&&b+bytes>code)) return 0;
    if(move && (a+bytes>p->capacity||r[SI]+bytes>65536)) return 0;
    uint8_t *to=p->ram+b;
#if defined(__m68k__) && defined(M7_FAST)
    if(width==2) {
        /* A single word move keeps sequential propagation on overlap. */
        if(move) {
            const uint8_t *from=p->ram+a;
            unsigned i=n/16;
            if(i) {
                i--;
                __asm__ volatile("1: .rept 16\n\tmove.w (%0)+,(%1)+\n\t.endr\n\tdbra %2,1b"
                                 : "+&a"(from),"+&a"(to),"+d"(i) :: "memory","cc");
            }
            for(i=n%16;i;i--)
                __asm__ volatile("move.w (%0)+,(%1)+" : "+&a"(from),"+&a"(to) :: "memory","cc");
            r[SI]+=bytes;
        } else {
            unsigned x=(r[AX]<<8)|hi(r[AX]);
            unsigned i=n/16;
            if(i) {
                i--;
                unsigned two=(x<<16)|(uint16_t)x;
                __asm__ volatile("1: .rept 8\n\tmove.l %2,(%0)+\n\t.endr\n\tdbra %1,1b"
                                 : "+a"(to),"+&d"(i) : "d"(two) : "memory","cc");
            }
            for(i=n%16;i;i--)
                __asm__ volatile("move.w %1,(%0)+" : "+a"(to) : "d"(x) : "memory","cc");
        }
    } else
#endif
    if(move) {
        const uint8_t *from=p->ram+a;
        if(width==1) {
            for(unsigned i=0;i<n;i++) to[i]=from[i];
        } else {
            for(unsigned i=0;i<bytes;i+=2) {
                uint8_t low=from[i],high=from[i+1];
                to[i]=low;to[i+1]=high;
            }
        }
        r[SI]+=bytes;
    } else {
        for(unsigned i=0;i<bytes;i+=width) {
            to[i]=lo(r[AX]);if(width==2) to[i+1]=hi(r[AX]);
        }
    }
    r[DI]+=bytes;r[CX]-=n;
    p->long_rep=r[CX]>=1024;
    return n;
}

/* Run simple register operations and common single-base addressing in a
   small loop. Revalidate any cached loop against the live instruction bytes.
   Fall back before touching state on all other forms or edge addresses. */
static unsigned quick(PC *p,unsigned budget) {
    unsigned left=budget,ip=p->ip,cs=p->s[CS]*16;
    uint16_t *r=p->r;
    if(cs>p->capacity-65536) return 0;
    uint8_t *base=p->ram+cs;
    while(left&&ip<65530) {
        const uint8_t *q=base+ip;
        unsigned op=*q++,m,i,a,d,w;
        int seg=DS;
        if((op&0xe7)==0x26) { seg=op>>3&3;op=*q++; }
        switch(op) {
        case 0xf2:case 0xf3:
            d=repeat(p,*q,seg,cs+ip,cs+(q-base)+1,left);
            if(!d) goto slow;
            p->start=ip;
            if(!r[CX]) ip=q-base+1;
            left-=d;continue;
        case 0x88:case 0x8a:case 0x89:case 0x8b:
            if(op==0x8b && *q<192 && ip<=65536-64 && left>=4) {
                unsigned used=copy_loop(p,base+ip,ip,left);
                if(used) { left-=used;ip=p->ip;continue; }
            }
            m=*q++;i=(m>>3)&7;
            if(m>=192) {
                if(!(op&1)) goto slow;
                if(op==0x8b) r[i]=r[m&7];else r[m&7]=r[i];
                break;
            }
            if((m&7)<4) goto slow;
            if((m&7)==6) {
                if(m<64) goto slow;
                a=r[BP];if(q==base+ip+2) seg=SS;
            } else a=r[(m&7)==7?BX:(m&7)==4?SI:DI];
            if(m>=128) { a+=q[0]+256*q[1];q+=2; }
            else if(m>=64) a+=(int8_t)*q++;
            a=linear(p->s[seg],a);
            if(a<p->capacity-1) {
                uint8_t *ptr=p->ram+a;
                if(op==0x8b) r[i]=ptr[0]+256*ptr[1];
                else if(op==0x89) { ptr[0]=r[i];ptr[1]=r[i]>>8; }
                else if(op==0x8a) assign(p,i,0,ptr[0]);
                else ptr[0]=reg(p,i,0);
            } else if(op==0x89&&a-CGA<16383&&!p->hconfig) {
                unsigned off=a-CGA;
                if(p->cga[off]!=lo(r[i])) video_write(p,a,lo(r[i]));
                if(p->cga[off+1]!=hi(r[i])) video_write(p,a+1,hi(r[i]));
            } else goto slow;
            break;
        case 0x50:case 0x51:case 0x52:case 0x53:case 0x55:case 0x56:case 0x57:
        case 6:case 14:case 22:case 30:
            a=linear(p->s[SS],r[SP]-2);
            if(a>=p->capacity-1) goto slow;
            d=op<32?p->s[op>>3]:r[op&7];
            p->ram[a]=d;p->ram[a+1]=d>>8;r[SP]-=2;
            /* Adjacent pushes share the linear stack address. Fetch the
               next opcode only after each store, even for CS == SS. */
            while(left>1 && a>=2 && r[SP]>=2 && q<base+65536) {
                op=*q;
                if(op>=0x50&&op<=0x57&&op!=0x54) d=r[op&7];
                else if((op&0xe7)==6) d=p->s[op>>3];
                else break;
                ip=q++-base;left--;a-=2;r[SP]-=2;
                p->ram[a]=d;p->ram[a+1]=d>>8;
            }
            break;
        case 0x58:case 0x59:case 0x5a:case 0x5b:case 0x5d:case 0x5e:case 0x5f:
        case 7:case 23:case 31:
            a=linear(p->s[SS],r[SP]);
            if(a>=p->capacity-1) goto slow;
            d=p->ram[a]+256*p->ram[a+1];
            r[SP]+=2;
            if(op<32) p->s[op>>3]=d;else r[op&7]=d;
            while(left>1 && a<p->capacity-3 && r[SP]>=2 && q<base+65536) {
                op=*q;
                if(op<0x58||op>0x5f||op==0x5c) break;
                ip=q++-base;left--;a+=2;r[SP]+=2;
                r[op&7]=p->ram[a]+256*p->ram[a+1];
            }
            break;
        /* Frame-relative integer arithmetic, common in compiled code.
           Single signed displacement, no override, word fully in RAM. */
        case 0x80:case 0x83:case 0xf7:case 0xff:case 0xc6:
            if(op==0x83 && *q>=192) goto immediate;
            if((op==0x80&&*q==0xbd)||(op==0xc6&&*q==0x85)) {
                a=linear(p->s[seg],r[DI]+q[1]+256*q[2]);
                if(a>=p->capacity) goto slow;
                if(op==0xc6) p->ram[a]=q[3];else alu(p,7,0,p->ram[a],q[3]);
                q+=4;break;
            }
            if(op==0xf7&&(*q&0xf8)==0xe0) {
                product(p,4,1,r[*q++&7]);break;
            }
            if(q!=base+ip+1 || (*q&0xc7)!=0x46) goto slow;
            m=*q++;i=(m>>3)&7;
            a=linear(p->s[SS],r[BP]+(int8_t)*q++);
            if(a>=p->capacity-1) goto slow;
            d=p->ram[a]+(op==0x80?0:256*p->ram[a+1]);
            if(op==0xc6&&i==0) {
                p->ram[a]=*q++;
            } else if(op==0xff && i<2) {
                d=incdec(p,i,1,d);
                p->ram[a]=d;p->ram[a+1]=d>>8;
            } else if(op==0xf7 && i==4) {
                d*=r[AX];r[AX]=d;r[DX]=d>>16;
                p->flags=(p->flags&~(CF|OF))|(r[DX]?CF|OF:0);
            } else if(i==7 && (op==0x80||op==0x83)) {
                unsigned x=op==0x80?*q++:(uint16_t)(int8_t)*q++;
                alu(p,7,op&1,d,x);
            } else goto slow;
            break;
        case 0xa0:case 0xa1:case 0xa2:case 0xa3:
            a=linear(p->s[seg],q[0]+256*q[1]);q+=2;
            if(a>=p->capacity-1) goto slow;
            if(op&2) {
                p->ram[a]=r[AX];
                if(op&1) p->ram[a+1]=hi(r[AX]);
            } else if(op&1) r[AX]=p->ram[a]+256*p->ram[a+1];
            else setlo(r,p->ram[a]);
            break;
        case 0x40:case 0x41:case 0x42:case 0x43:
        case 0x44:case 0x45:case 0x46:case 0x47:
            i=op&7;r[i]=incdec(p,0,1,r[i]);break;
        case 0x81:
            m=*q++;
            if(m<192) goto slow;
            i=m&7;w=(m>>3)&7;
            d=alu(p,w,1,r[i],q[0]+256*q[1]);q+=2;
            if(w!=7) r[i]=d;
            break;
        case 0xd1:case 0xd3:
            m=*q++;
            if((m&0xf8)!=0xe0) goto slow;
            i=m&7;w=op==0xd1?1:lo(r[CX]);
            if(w) {
                a=r[i];d=w>16?0:a<<w;
                r[i]=d;
                /* A following register ADD consumes no incoming flags. */
                if(left>1 && (*q==1||*q==3) && q[1]>=192) break;
                p->flags=(p->flags&~(CF|OF|ZF|SF|PF))|((d>>16)&CF)|
                    (((a^d)&0x8000)?OF:0)|szp(r[i],0x8000);
            }
            break;
        case 0x01:case 0x03:case 0x29:case 0x39:
            m=*q++;
            if(m>=192) {
                i=(op==3?m>>3:m)&7;
                d=alu(p,op>>3,1,r[i],r[(op==3?m:m>>3)&7]);
                if(op!=0x39) r[i]=d;
            } else if(op==3 && (m&0xc7)==0x46) {
                if(q==base+ip+2) seg=SS;
                a=linear(p->s[seg],r[BP]+(int8_t)*q++);
                if(a>=p->capacity-1) goto slow;
                i=(m>>3)&7;r[i]=alu(p,0,1,r[i],p->ram[a]+256*p->ram[a+1]);
            } else goto slow;
            break;
        immediate:
            m=*q++;
            i=m&7;w=(m>>3)&7;
            if(w==0 && left>1 && q[1]==0xfe && (q[2]&0xf0)==0xc0) {
                /* INC/DEC immediately overwrites every ADD flag but CF. */
                d=r[i]+(uint16_t)(int8_t)*q++;
                p->flags=(p->flags&~CF)|(d>>16);
            } else d=alu(p,w,1,r[i],(uint16_t)(int8_t)*q++);
            if(w!=7) r[i]=d;
            break;
        case 0x48:case 0x49:case 0x4a:case 0x4b:
        case 0x4c:case 0x4d:case 0x4e:case 0x4f:
            i=op&7;r[i]=incdec(p,1,1,r[i]);goto branch;
        case 0xfe:
            m=*q++;
            if((m&0xf0)!=0xc0) goto slow;
            i=m&7;
            assign(p,i,0,incdec(p,m&8,0,reg(p,i,0)));
        branch:
            if(left>1&&*q==0x75) {
                p->start=q-base;
                ip=(uint16_t)(q-base+2+((p->flags&ZF)?0:(int8_t)q[1]));
                left-=2;
#if defined(__m68k__) && defined(M7_FAST)
                if(ip<p->start) {
                    unsigned used=native_loop(p,base,ip,p->start+2,left);
                    if(used) {ip=p->ip;left-=used;}
                }
#endif
                continue;
            }
            break;
        case 0x9a:case 0xca:case 0xcb:
            /* Re-enter the tight loop with the new CS. Reject wrapped
               stack spans and non-RAM targets before changing anything. */
            if(op==0x9a) {
                d=q[0]+256*q[1];w=q[2]+256*q[3];
                a=linear(p->s[SS],r[SP]-4);
                if(r[SP]<4||a>p->capacity-4||w*16>p->capacity-65536) goto slow;
                m=q-base+4;
                p->ram[a+2]=p->s[CS];p->ram[a+3]=hi(p->s[CS]);
                p->ram[a]=m;p->ram[a+1]=hi(m);r[SP]-=4;
            } else {
                a=linear(p->s[SS],r[SP]);
                if(r[SP]>65532||a>p->capacity-4) goto slow;
                w=p->ram[a+2]+256*p->ram[a+3];
                if(w*16>p->capacity-65536) goto slow;
                d=p->ram[a]+256*p->ram[a+1];
                r[SP]+=op==0xcb?4:4+q[0]+256*q[1];
            }
            p->s[CS]=w;cs=w*16;base=p->ram+cs;
            p->start=ip;ip=d;left--;continue;
        case 0xc4:case 0xc5:
            m=*q++;
            if((m&0xc7)!=0x47) goto slow;
            a=linear(p->s[seg],r[BX]+(int8_t)*q++);
            if(a>p->capacity-4) goto slow;
            r[(m>>3)&7]=p->ram[a]+256*p->ram[a+1];
            p->s[op==0xc4?ES:DS]=p->ram[a+2]+256*p->ram[a+3];
            break;
        case 0xe8:
            a=linear(p->s[SS],r[SP]-2);
            if(a>=p->capacity-1) goto slow;
            d=q-base+2;w=q[0]+256*q[1];
            p->ram[a]=d;p->ram[a+1]=d>>8;r[SP]-=2;
            p->start=ip;ip=(uint16_t)(d+w);left--;continue;
        case 0xc2:case 0xc3:
            a=linear(p->s[SS],r[SP]);
            if(a>=p->capacity-1) goto slow;
            r[SP]+=op==0xc3?2:2+q[0]+256*q[1];
            p->start=ip;ip=p->ram[a]+256*p->ram[a+1];left--;continue;
        case 0xfc:p->flags&=~DF;break;
        case 0x3d:alu(p,7,1,r[AX],q[0]+256*q[1]);q+=2;break;
        case 0x73:case 0x7d:
            d=*q++;
            if(condition(p->flags,op)) {
                p->start=ip;ip=(uint16_t)((q-base)+(int8_t)d);
                left--;continue;
            }
            break;
        case 0x74:case 0x75:case 0xeb:
            d=*q++;
            if(op==0xeb||!!(p->flags&ZF)==(op==0x74)) {
                p->start=ip;ip=(uint16_t)((q-base)+(int8_t)d);
                left--;
#if defined(__m68k__) && defined(M7_FAST)
                if(op==0x75 && ip<p->start && base[ip]==0xff) {
                    unsigned used=native_loop(p,base,ip,p->start+2,left);
                    if(used) {ip=p->ip;left-=used;}
                }
#endif
                continue;
            }
            break;
        case 0xb0:case 0xb1:case 0xb2:case 0xb3:case 0xb4:case 0xb5:case 0xb6:case 0xb7:
            assign(p,op&7,0,*q++);break;
        case 0xb8:case 0xb9:case 0xba:case 0xbb:case 0xbc:case 0xbd:case 0xbe:case 0xbf:
            r[op&7]=q[0]+256*q[1];q+=2;break;
        case 0xac:
            a=linear(p->s[seg],r[SI]);if(a>=p->capacity) goto slow;
            r[SI]+=(p->flags&DF)?-1:1;
            if(left>1&&(*q==0x30||*q==0x32)&&q[1]==0xe4) {
                r[AX]=p->ram[a];ip=q-base;q+=2;left--;
                p->flags=(p->flags&~(CF|AF|OF|SF))|PF|ZF;
            } else setlo(r,p->ram[a]);
            break;
        case 0x8e:
            m=*q++;
            if(m<192||(m&32)||(m&24)==8) goto slow;
            p->s[(m>>3)&3]=r[m&7];break;
        case 0x30:case 0x31:case 0x32:case 0x33:
            m=*q++;
            if(m<192||(m&7)!=((m>>3)&7)) goto slow;
            assign(p,m&7,op&1,0);
            p->flags=(p->flags&~(CF|AF|OF|SF))|PF|ZF;break;
        default:goto slow;
        }
        p->start=ip;
        ip=q-base;
        left--;
    }
slow:
    p->ip=ip;
    return budget-left;
}

/* The loader and the Quadra monochrome canvas borrow the same RAM.
   Their handoff must invalidate metadata outside that borrowed range. */
void pc_discard_native(void) {
#if defined(__m68k__) && defined(M7_FAST)
    native_owner=0;
#endif
}
void pc_run(PC *p,unsigned budget) {
    if(p->ne.active) {
        while(!p->stop&&!p->waiting&&budget--) {
            p->start=p->ip;p->steps++;
            if(ne_step(p)) step(p);
            if(p->ne.yielded) {p->ne.yielded=0;break;}
        }
        if(p->stop) pc_close(p);
        return;
    }
#if defined(__m68k__) && defined(M7_FAST)
    unsigned token=p->reference?0:borrow_scratch(TRANSLATOR,SLOTS*sizeof(Block));
    if(token&&(!p->steps||native_owner!=p)) {
        native_reset();native_owner=p;
    }
#endif
    while(!p->stop && !p->waiting && budget) {
#if defined(__m68k__) && defined(M7_FAST)
        if(token) {
#else
        if(!p->reference) {
#endif
            unsigned n=quick(p,budget);
            p->steps+=n;
            budget-=n;
            if(!budget) break;
        }
        budget--;
        p->start=p->ip; p->steps++;
        step(p);
    }
#if defined(__m68k__) && defined(M7_FAST)
    if(token) surrender(&scratch_lease,TRANSLATOR,token);
#endif
    if(p->stop) pc_close(p);
}
