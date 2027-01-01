/* SE/30 loop compiler. Only an observed backward JNZ edge is eligible.
   The emitted vocabulary has no indirect guest branches or arbitrary host
   stores. The portable interpreter owns faults, prefixes and residual steps. */
#include <stddef.h>
#include "../core/se30_layout.h"
typedef struct {
    PC *pc;
    uint8_t *ds,*stack,*es;
    uint16_t remaining;
    uint8_t carry,pad;
    uint8_t *video;
    uint16_t *entry;
} NativeCall;
_Static_assert(offsetof(NativeCall,remaining)==16 && offsetof(NativeCall,entry)==24 &&
               offsetof(PC,s)==16 && offsetof(PC,r)==0,"native.S layout");
extern void native_enter(NativeCall *);
extern void native_sync(void);

enum { SLOTS=32, WORDS=768, LIMIT=96 };
typedef struct {
    unsigned key,len,seen,cost,stack,uses_ds,blit,count,wide;
    int frame,limit,test;
    unsigned skip,partial,value;
    uint8_t original[LIMIT];
    uint16_t code[WORDS];
} Block;
/* Shared with the compact loader cache and Quadra Solitaire canvas.
   Only DOS uses translated blocks, after the loader has relinquished it. */
_Static_assert(SLOTS*sizeof(Block)<=SE30_STACK-SE30_CACHE,"native cache overlaps stack probe");
static Block *const blocks=(Block *)SE30_CACHE;
static PC *native_owner;
static void native_reset(void) {
    for(unsigned i=0;i<SLOTS;i++) blocks[i].seen=0;
}
typedef struct {
    unsigned n,fail[4],guards;
    uint16_t *out;
} Emitter;
static void emit(Emitter *e,unsigned word) {
    if(e->n<WORDS) e->out[e->n++]=word;
}
static void pair(Emitter *e,unsigned a,unsigned b) { emit(e,a);emit(e,b); }
static void guard(Emitter *e,unsigned cond) {
    if(e->guards==4) { e->n=WORDS;return; }
    emit(e,cond);
    e->fail[e->guards++]=e->n;
    emit(e,0);
}
static void changed(PC *p,unsigned raw,uint8_t *out) {
    unsigned a=CGA+(out-p->cga);
    video_write(p,a,hi(raw));
    video_write(p,a+1,lo(raw));
}
/* Unroll a small counted transfer. Validate both ranges before the first
   device write. ES is ordinary RAM. DS is checked at run time for B800h.
   An unchanged word never leaves the generated code. */
static int emit_copy(Emitter *e,CopyLoop *l,unsigned n) {
    if(l->from!=ES||l->to!=DS||l->data==SP||n*l->pairs>20) return 0;
    unsigned high=0,far=0;
    for(unsigned j=0;j<l->pairs;j++) {
        unsigned s=l->read[j]+(n-1)*l->advance[0];
        unsigned d=l->write[j]+(n-1)*l->advance[1];
        if(s>high) high=s;
        if(d>far) far=d;
    }
    if(high>32767||far>16382) return 0;
    pair(e,0x0c40+l->src,65534-high); guard(e,0x6200); /* CMP.W/BHI */
    pair(e,0x0c40+l->dst,16382-far); guard(e,0x6200);
    pair(e,0x7800,0x3800+l->src); /* zero extend offset */
    pair(e,0x4df3,0x4800);        /* lea (a3,d4.l),a6 */
    emit(e,0x3800+l->dst);
    pair(e,0x286f,8);emit(e,0xd9c4); /* video + destination */
    for(unsigned k=0;k<n;k++) for(unsigned j=0;j<l->pairs;j++) {
        unsigned s=l->read[j]+k*l->advance[0],d=l->write[j]+k*l->advance[1];
        pair(e,0x382e,s);pair(e,0xb86c,d);
        emit(e,0x671a);             /* BEQ after C call */
        pair(e,0x48e7,0xc0c0);     /* save d0,d1,a0,a1 */
        pair(e,0x486c,d);pair(e,0x2f04,0x2f08);
        emit(e,0x4eb9);pair(e,(uintptr_t)changed>>16,(uintptr_t)changed);
        pair(e,0x4fef,12);pair(e,0x4cdf,0x0303);
    }
    emit(e,0xe05c);emit(e,0x3004+(l->data<<9)); /* final little-endian load */
    pair(e,0x0640+l->src,n*l->advance[0]);
    pair(e,0x0640+l->dst,n*l->advance[1]);
    emit(e,(l->wide?0x4240:0x4200)+l->counter);
    return 1;
}

/* Register words use D0..D7 except SP. A prefix of pushes is paired with
   matching pops. A temporary DS must be restored and may only address CGA.
   All flag consumers except the final JNZ are excluded. */
static unsigned compile_loop(Block *b,const uint8_t *base) {
    Emitter gen={.out=b->code},*e=&gen;
    const uint8_t *q=base,*end=base+b->len-2;
    unsigned stack[8],depth=0,written=0,reads=0,known=0,imm8[4]={0};
    unsigned ds=0,cost=0,flags=0;
    b->stack=b->uses_ds=b->blit=0;
    while(q<end) {
        unsigned op=*q++,i=op&7;
        cost++;
        if(flags==1 && op!=0xfe && (op&0xf8)!=0x48) flags=2;
        if((op>=0x50&&op<0x58)||op==0x1e) {
            if(depth>=8||i==SP||cost!=depth+1) return 0;
            stack[depth++]=op;
            if(op==0x1e) pair(e,0x3828,22);
            else emit(e,0x3800+i);
            emit(e,0xe05c);pair(e,0x3544,-2*depth);
            b->stack=depth*2;
        } else if((op>=0x58&&op<0x60)||op==0x1f) {
            if(!depth||stack[depth-1]+(op==0x1f?1:8)!=op) return 0;
            if(op==0x1f) ds=0;
            else {
                pair(e,0x302a+(i<<9),-2*depth);emit(e,0xe058+i);
                written|=1u<<i;known&=~(1u<<i);
            }
            depth--;
        } else if(op==0xac && !ds) {
            b->uses_ds=1;
            pair(e,0x7800,0x3806);pair(e,0x1031,0x4800);emit(e,0x5246);
            written|=(1<<AX)|(1<<SI);known&=~1u;
        } else if(op==0x8e && (*q&0xf8)==0xd8 && !ds && !b->blit) {
            i=*q++&7;
            if(i==SP) return 0;
            ds=1;pair(e,0x0c40+i,CGA>>4);guard(e,0x6600);
        } else if(op>=0xb0 && op<=0xb3) {
            known|=1u<<i;imm8[i]=*q++;written|=1u<<i;
            pair(e,0x103c+(i<<9),imm8[i]);
        } else if(op>=0xb8 && op<=0xbf && i!=SP) {
            unsigned v=q[0]+256*q[1];q+=2;
            known|=1u<<i;written|=1u<<i;
            if(i<4) imm8[i]=lo(v);
            pair(e,0x303c+(i<<9),v);
        } else if(op==0x30 && (*q&0xc0)==0xc0 && (*q&7)==((*q>>3)&7)) {
            i=*q++&7;
            pair(e,0x0240+(i&3),i>=4?255:0xff00);
            if(i<4) known&=~(1u<<i);
            written|=1u<<(i&3);flags=1;
        } else if(op==0xd3 && (*q&0xf8)==0xe0 && (known&2) && imm8[CX]<=16) {
            i=*q++&7;if(i==SP) return 0;
            emit(e,0xe368+i);written|=1u<<i;known&=~(1u<<i);flags=2;
        } else if(((op&~2u)==1||(op&~2u)==0x29||(op&~2u)==0x31) && *q>=192) {
            unsigned m=*q++,src=((op&2)?m:m>>3)&7;
            i=((op&2)?m>>3:m)&7;op&=~2u;
            if(src==SP||i==SP) return 0;
            reads|=1u<<src;
            if(op==0x31) emit(e,0xb140+(src<<9)+i);
            else emit(e,(op==1?0xd040:0x9040)+(i<<9)+src);
            written|=1u<<i;known&=~(1u<<i);flags=1;
        } else if(op==0x83 && ((*q&0xf8)==0xc0||(*q&0xf8)==0xe8)) {
            unsigned m=*q++;i=m&7;if(i==SP) return 0;
            pair(e,((m&8)?0x0440:0x0640)+i,(int8_t)*q++);
            written|=1u<<i;known&=~(1u<<i);flags=1;
        } else if(op==0x26 && ds && !b->blit && end-q>=5) {
            CopyLoop inner;
            unsigned len=decode_copy(&inner,q-1);
            if(!len||q-1+len>end||inner.wide||inner.counter>3||
                !(known&(1u<<inner.counter))) return 0;
            unsigned n=imm8[inner.counter];
            if(!n||!emit_copy(e,&inner,n)) return 0;
            b->blit=1;flags=2;
            unsigned mask=(1u<<inner.data)|(1u<<inner.src)|(1u<<inner.dst)|(1u<<inner.counter);
            known&=~mask;written|=mask;cost+=inner.cost*n-1;q+=len-1;
        } else if((op==0xfe&&(*q&0xfc)==0xc8)||(op&0xf8)==0x48) {
            b->wide=op!=0xfe;
            if(!b->wide) i=*q++&3;
            if(i==SP||q!=end||ds||depth||flags==2||(written&(1u<<i))) return 0;
            b->count=i;
            /* In a register-only loop D4 holds the iteration budget.
               DBF preserves CCR. When the body never reads the counter,
               carry and the counter need updating only once on exit. */
            if(!e->guards&&!b->stack&&!b->uses_ds&&!(reads&(1u<<i))) {
                emit(e,0x51cc);emit(e,-2*e->n);
                if(flags) pair(e,0x55ef,6);
                pair(e,(b->wide?0x906f:0x902f)+(i<<9),b->wide?4:5);
                pair(e,0x426f,4);
            } else {
                if(flags) pair(e,0x55ef,6); /* SCS before DEC */
                emit(e,(b->wide?0x5340:0x5300)+i);
                /* Guarded loops need a recovery point on each back edge. */
                if(e->guards) {pair(e,0x3828,8);pair(e,0x4890,0xff);}
                pair(e,0x536f,4);emit(e,0x6600);emit(e,-2*e->n);
            }
            if(!e->guards) {pair(e,0x3828,8);pair(e,0x4890,0xff);}
            for(unsigned j=0;j<e->guards;j++) e->out[e->fail[j]]=2*(e->n-e->fail[j]);
            emit(e,0x4e75);
            return e->n<WORDS?cost+1:0;
        } else return 0;
        if(e->n>=WORDS-16) return 0;
    }
    return 0;
}

/* Common stack-frame loops: INC word [BP+k] ... CMP [BP+k],n / JNZ.
   Only negative local offsets, a fixed BP and one counter update are
   accepted. A forward JE may skip a cold path. Exit to the interpreter
   at its fall-through with the register file and comparison flags intact. */
static unsigned compile_frame(Block *b,const uint8_t *base) {
    if(b->len<10) return 0;
    const uint8_t *q=base,*end=base+b->len-6;
    if(base[0]!=0xff||base[1]!=0x46||end[0]!=0x83||
       end[1]!=0x7e||end[2]!=base[2]||(int8_t)base[2]>-2) return 0;
    Emitter gen={.out=b->code},*e=&gen;
    b->frame=(int8_t)base[2];b->limit=(uint16_t)(int8_t)end[3];
    b->skip=b->partial=b->uses_ds=0;
    unsigned cost=1,exit=0;
    pair(e,0x382a,b->frame);pair(e,0xe05c,0x5244);
    emit(e,0xe05c);pair(e,0x3544,b->frame);
    q+=3;
    while(q<end) {
        unsigned op=*q++,m=*q,i=(m>>3)&7,r=m&7;
        cost++;
        if(op>=0xb8&&op<=0xbf&&(op&7)!=SP&&(op&7)!=BP) {
            pair(e,0x303c+((op&7)<<9),q[0]+256*q[1]);q+=2;
        } else if((op==0x8b||op==0x03)&&m>=192&&i!=SP&&i!=BP&&r!=SP) {
            emit(e,(op==0x8b?0x3000:0xd040)+(i<<9)+r);q++;
        } else if(op==0x8a&&i<4&&(m&0xc7)==0x85) {
            /* DS:[DI+disp16], wrapping the offset before the read. */
            b->uses_ds=1;
            pair(e,0x7800,0x3807);pair(e,0x0644,q[1]+256*q[2]);
            pair(e,0x1031+(i<<9),0x4800);q+=3;
        } else if((m&0xc7)==0x46&&(int8_t)q[1]<=-2) {
            int off=(int8_t)q[1];q+=2;
            if(op==0x8b&&i!=SP&&i!=BP) {
                pair(e,0x302a+(i<<9),off);emit(e,0xe058+i);
            } else if(op==0xf7&&i==4) {
                pair(e,0x382a,off);pair(e,0xe05c,0xc0c4);
                pair(e,0x2400,0x4842);
            } else if(op==0x88&&i<4&&off!=b->frame&&off!=b->frame+1) {
                pair(e,0x1540+i,off);
            } else if(op==0x80&&i==7&&!exit&&q[1]==0x74&&q[2]&&q[2]<128) {
                b->test=off;b->value=*q++;
                pair(e,0x0c2a,b->value);emit(e,off);
                emit(e,0x6600);exit=e->n;emit(e,0);
                b->partial=++cost;b->skip=q+2-base;
                if(q[1]>end-q-2) return 0;
                q+=2+q[1];
            } else return 0;
        } else return 0;
    }
    if(q!=end) return 0;
    pair(e,0x3828,8);pair(e,0x4890,0xff);
    pair(e,0x536f,4);emit(e,0x6600);emit(e,-2*e->n);emit(e,0x4e75);
    if(exit) {
        if(exit>=WORDS) return 0;
        e->out[exit]=2*(e->n-exit);
        pair(e,0x3828,8);pair(e,0x4890,0xff);
        pair(e,0x50ef,7);emit(e,0x4e75);
    }
    return e->n<WORDS?cost+2:0;
}
static unsigned frame_loop(PC *p,Block *b,unsigned ip,unsigned end,unsigned left) {
    unsigned bp=p->r[BP],stack=16*p->s[SS]+bp,ds=16*p->s[DS];
    if(bp<128||stack>p->capacity||ds>p->capacity-65536||
       (stack>b->key&&stack-128<b->key+b->len)) return 0;
    unsigned count=(uint16_t)(b->limit-word(p,stack+b->frame));
    unsigned n=left/b->cost;
    if(!count||!n) return 0;
    if(n>count) n=count;
    NativeCall call={p,p->ram+ds,p->ram+stack,0,n,0,0,0,b->code};
    native_enter(&call);
    n-=call.remaining;
    unsigned used=n*b->cost;
    if(call.pad) {
        alu(p,7,0,p->ram[stack+b->test],b->value);
        p->ip=ip+b->skip;p->start=p->ip-2;
        used+=b->partial;
    } else {
        alu(p,7,1,word(p,stack+b->frame),b->limit);
        p->ip=n==count?end:ip;p->start=end-2;
    }
    p->native_steps+=used;
    return used;
}

/* Run whole iterations only. A failed guard returns to the start of the
   current iteration with enough budget to replay it. Its only possible
   prior stores were the identical initial pushes, disjoint from code. */
static unsigned native_loop(PC *p,const uint8_t *base,unsigned ip,unsigned end,unsigned left) {
    if(end<=ip+3||end-ip>LIMIT||end>65536-64||left<4) return 0;
    unsigned key=linear(p->s[CS],ip);
    Block *b=blocks+((key^(key>>5))&(SLOTS-1));
    if(!b->seen||b->key!=key||b->len!=end-ip||!matches(base+ip,b->original,end-ip)) {
        b->seen=1;b->key=key;b->len=end-ip;b->cost=0;
        for(unsigned i=0;i<end-ip;i++) b->original[i]=base[ip+i];
        return 0;
    }
    if(b->seen==1) {
        b->seen=2;
        b->frame=0;
        b->cost=base[ip]==0xff?compile_frame(b,base+ip):compile_loop(b,base+ip);
        if(b->cost) {native_sync();p->compiled++;}
    }
    if(!b->cost||left<b->cost) return 0;
    if(b->frame) return frame_loop(p,b,ip,end,left);
    unsigned count=reg(p,b->count,b->wide);
    if(!count) return 0;
    unsigned n=left/b->cost;
    if(n>count) n=count;
    unsigned ds=16*p->s[DS],es=16*p->s[ES],sp=16*p->s[SS]+p->r[SP];
    if(b->stack && (p->r[SP]<b->stack||sp>p->capacity||
       (sp>key&&sp-b->stack<key+b->len))) return 0;
    if(b->uses_ds && (ds>p->capacity-65536||(p->flags&DF))) return 0;
    if(b->blit && (es>p->capacity-65536||p->hconfig)) return 0;
    NativeCall call={p,p->ram+(b->uses_ds?ds:0),p->ram+(b->stack?sp:0),
        p->ram+(b->blit?es:0),n,p->flags&CF,0,p->cga,b->code};
    native_enter(&call);
    if(call.remaining) p->bails++;
    n-=call.remaining;
    if(!n) return 0;
    p->flags=(p->flags&~CF)|(call.carry&CF);
    incdec(p,1,b->wide,count-n+1);
    p->start=end-2;p->ip=n==count?end:ip;
    unsigned steps=n*b->cost;
    p->native_steps+=steps;
    return steps;
}
