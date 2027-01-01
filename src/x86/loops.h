/* Bounded optimization of counted word transfers. Input is a live
   instruction stream in ordinary RAM with at least 64 bytes available.
   Recognize pairs of MOVs, folding constant index advances into offsets.
   No executable host code or guest-specific addresses are cached. */
static int decode_copy(CopyLoop *l,const uint8_t *base) {
    const uint8_t *q=base;
    unsigned cost=0;
    l->advance[0]=l->advance[1]=l->pairs=l->carry_add=0;
    while(q-base<56) {
        if(*q==0x83 && l->pairs) {
            unsigned m=q[1],r=m&7;
            if((m&0xf8)!=0xc0 || (r!=l->src&&r!=l->dst) || q[2]>=128) return 0;
            l->advance[r==l->dst]+=q[2];
            l->carry_reg=r;l->carry_add=q[2];
            cost++;q+=3;
        } else if(l->pairs && (*q==0xfe || (*q&0xf8)==0x48)) {
            l->wide=*q!=0xfe;
            if(!l->wide && (*++q&0xf8)!=0xc8) return 0;
            l->counter=*q++&7;
            unsigned r=l->counter&(l->wide?7:3);
            if(r==l->src||r==l->dst||r==l->data) return 0;
            if(q[0]!=0x75 || (int)(q-base)+2+(int8_t)q[1]!=0) return 0;
            l->cost=cost+2;
            return (int)(q-base)+2;
        } else {
            if(l->pairs==4) return 0;
            for(unsigned side=0;side<2;side++) {
                if(q-base>59) return 0;
                unsigned seg=DS;
                if((*q&0xe7)==0x26) seg=*q++>>3&3;
                if(*q++!=(side?0x89:0x8b)) return 0;
                unsigned m=*q++,index=m&7,data=m>>3&7,off=0;
                if(index<4||index==6||m>=192) return 0;
                unsigned r=index==4?SI:index==5?DI:BX;
                if(r==data) return 0;
                if(m>=128) {off=q[0]+256*q[1];q+=2;}
                else if(m>=64) off=(int8_t)*q++;
                if(!l->pairs) {
                    if(side) { l->dst=r;l->to=seg; }
                    else { l->src=r;l->from=seg;l->data=data; }
                }
                if(data!=l->data || r!=(side?l->dst:l->src) ||
                   seg!=(side?l->to:l->from)) return 0;
                (side?l->write:l->read)[l->pairs]=off+l->advance[side];
                cost++;
            }
            if(l->src==l->dst) return 0;
            l->pairs++;
        }
    }
    return 0;
}

/* Validate every byte on entry, including prefixes, displacements and
   branch. Negative entries only select the ordinary interpreter. */
static int matches(const uint8_t *a,const uint8_t *b,unsigned n) {
#ifdef __m68k__
    typedef uint32_t Unaligned __attribute__((aligned(1),may_alias));
    while(n>=4) {
        if(*(const Unaligned *)a!=*(const Unaligned *)b) return 0;
        a+=4;b+=4;n-=4;
    }
#endif
    while(n--) if(*a++!=*b++) return 0;
    return 1;
}

/* The common case in a blit is an unchanged word. The 68030 accepts
   odd addresses here. Retain exact byte order at the video boundary. */
static inline void copy_word(PC *p,const uint8_t *in,uint8_t *out) {
#ifdef __m68k__
    typedef uint16_t Word __attribute__((aligned(1),may_alias));
    if(*(const Word *)out==*(const Word *)in) return;
#endif
    unsigned a=CGA+(out-p->cga);
    if(out[0]!=in[0]) video_write(p,a,in[0]);
    if(out[1]!=in[1]) video_write(p,a+1,in[1]);
}
static unsigned copy_loop(PC *p,const uint8_t *code,unsigned ip,unsigned budget) {
    CopyLoop *l=&p->ne.dos_loops[ip&15];
    if(!l->length||!matches(code,l->bytes,l->length)) {
        unsigned len=decode_copy(l,code);
        if(!len) l->cost=0;
        l->length=len?len:8;
        for(unsigned i=0;i<l->length;i++) l->bytes[i]=code[i];
    }
    if(!l->cost||budget<l->cost||p->hconfig) return 0;
    uint16_t *r=p->r;
    unsigned count=reg(p,l->counter,l->wide);
    if(!count) return 0;
    unsigned n=count;
    if(n>256||n*l->cost>budget) n=budget/l->cost;
    if(n>count) n=count;
    unsigned ds=l->advance[0],dd=l->advance[1];
    unsigned src=p->s[l->from]*16,dst=p->s[l->to]*16;
    unsigned s0=r[l->src],d0=r[l->dst];
    /* Check the whole batch before writing anything. No wrapping, code
       aliases or device reads. Writes are exclusively to CGA. */
    if(n>256||dst<CGA||dst>=CGA+16384) return 0;
    unsigned last_s=(n-1)*ds,last_d=(n-1)*dd;
    for(unsigned j=0;j<l->pairs;j++) {
        unsigned s=s0+l->read[j]+last_s,d=d0+l->write[j]+last_d;
        if(s>=65535||src+s>=p->capacity-1||dst+d>=CGA+16383) return 0;
    }
    const uint8_t *in=p->ram+src+s0;
    uint8_t *out=p->cga+(dst-CGA)+d0;
    unsigned pairs=l->pairs;
    /* Keep the pointers inside their arrays even after the last word. */
    unsigned k=n;
    for(;;) {
        copy_word(p,in+l->read[0],out+l->write[0]);
        if(pairs>1) copy_word(p,in+l->read[1],out+l->write[1]);
        for(unsigned j=2;j<pairs;j++) copy_word(p,in+l->read[j],out+l->write[j]);
        if(!--k) break;
        in+=ds;out+=dd;
    }
    in+=l->read[pairs-1];
    r[l->data]=in[0]+256*in[1];
    r[l->src]+=n*ds;r[l->dst]+=n*dd;
    /* DEC replaces arithmetic flags except carry. Only the final ADD
       can supply a live carry and no intermediate flags are read. */
    if(l->cost>l->pairs*2+2)
        p->flags=(p->flags&~CF)|(r[l->carry_reg]<l->carry_add);
    assign(p,l->counter,l->wide,incdec(p,1,l->wide,count-n+1));
    p->start=ip+l->length-2;
    p->ip=count==n?ip+l->length:ip;
    p->accelerated+=n*l->cost;
    return n*l->cost;
}
