/* Stream file-backed segments into packed task-local descriptors. Only the
   bounded NE directory uses the inactive DOS video buffer as scratch. */
#include "pc.h"
#include <stddef.h>
extern void *memset(void *,int,size_t);

static unsigned le(const uint8_t *p) { return p[0]+256u*p[1]; }
static unsigned dword(const uint8_t *p) {return le(p)+65536u*le(p+2);}
static unsigned extent(unsigned n) {return n?n:65536;}
static int fits(unsigned off,unsigned len,unsigned size) {
    return off<=size && len<=size-off;
}
static int name_is(const uint8_t *str,const char *s) {
    unsigned i=0;
    for(;i<str[0];i++) if(!s[i]||upper(str[1+i])!=s[i]) return 0;
    return s[i]==0;
}
static int error(PC *p,const char *why,unsigned at,unsigned value) {
    char *d=p->output;
    while(*why) *d++=*why++;
    for(int j=0;j<2;j++) {
        *d++=' ';
        for(int k=12;k>=0;k-=4) *d++="0123456789ABCDEF"[((j?value:at)>>k)&15];
    }
    *d=0;
    return 11;
}
static const uint8_t *lookup(const uint8_t *names,unsigned bytes,unsigned offset) {
    if(offset>=bytes||!names[offset]||names[offset]>=bytes-offset) return 0;
    return names+offset;
}
static int read_at(File *f,unsigned pos,uint8_t *b,unsigned len) {
    return fits(pos,len,f->item.size)&&seek_file(f,pos)&&read_file(f,b,len)==(int)len;
}
static int module_is(const uint8_t *dll,const char *s) {
    if(name_is(dll,s)) return 1;
    if(dll[0]<5||dll[0]>31) return 0;
    uint8_t stem[32];
    stem[0]=dll[0]-4;
    for(unsigned i=1;i<=stem[0];i++) stem[i]=dll[i];
    const uint8_t *ext=dll+stem[0]+1;
    return name_is(stem,s)&&*ext=='.'&&
        ((upper(ext[1])=='E'&&upper(ext[2])=='X'&&upper(ext[3])=='E')||
         (upper(ext[1])=='D'&&upper(ext[2])=='L'&&upper(ext[3])=='L'));
}
/* Most imported functions use ordinals. Avoid folding and comparing a
   module name until the much cheaper integer key has actually matched. */
#ifndef WIN68K_LOOKUP_MODE
/* P006. C stays the portable fallback. */
#define WIN68K_LOOKUP_MODE 2
#endif
static unsigned import_index(const uint8_t *dll,const uint8_t *name,uint16_t target) {
    const NEImport *a=ne_imports,*end=ne_imports+NE_APIS;
    if(!dll) return NE_APIS;
#if WIN68K_LOOKUP_MODE == 0
    for(;a!=end;a++)
        if(module_is(dll,import_dll(a))&&(name?name_is(name,import_name(a)):target==a->ordinal)) break;
#else
    if(name) {
        for(;a!=end;a++)
            if(name_is(name,import_name(a))&&module_is(dll,import_dll(a))) break;
    } else while(a!=end) {
#if defined(__m68k__) && WIN68K_LOOKUP_MODE == 2
        _Static_assert(sizeof *a==6 && offsetof(NEImport,ordinal)==2 && NE_APIS<65536,"ordinal scan layout");
        unsigned left=(unsigned)(end-a)-1;
        __asm__ volatile("1: cmp.w 2(%0),%2\n\tbeq.s 2f\n\tlea 6(%0),%0\n\tdbra %1,1b\n2:"
                         : "+a"(a),"+d"(left) : "d"(target) : "cc","memory");
#else
        while(a!=end&&a->ordinal!=target) a++;
#endif
        if(a==end||module_is(dll,import_dll(a))) break;
        a++;
    }
#endif
    return a-ne_imports;
}
#ifdef WIN68K_LOOKUP_BENCH
#include "../../tests/lookup_bench.h"
#endif
/* Resolve only a sibling 8.3 library. A static import pins one reference
   until task teardown, irrespective of the number of relocation sites. */
static int dependency(PC *p,const uint8_t *mod,const uint8_t *name,unsigned ord,unsigned *seg,unsigned *ip) {
    char path[13]={0};
    unsigned len=mod[0];
    if(len>4&&mod[len-3]=='.'&&upper(mod[len-2])=='D'&&upper(mod[len-1])=='L'&&upper(mod[len])=='L') len-=4;
    if(!len||len>8) return 0;
    for(unsigned i=0;i<len;i++) {
        int c=upper(mod[i+1]);
        if((c<'A'||c>'Z')&&(c<'0'||c>'9')&&c!='_') return 0;
        path[i]=c;
    }
    path[len]='.';path[len+1]='D';path[len+2]=path[len+3]='L';
    NELeaf *leaf=&p->ne.dll;
    if(!ne_leaf(p,path,!leaf->pinned)) return 0;
    leaf->pinned=1;
    for(unsigned i=0;i<leaf->used;i++)
        if(name?name_is(name,leaf->entry[i].name):ord==leaf->entry[i].ordinal) {
            *seg=leaf->entry[i].cs;*ip=leaf->entry[i].ip;return 1;
        }
    return 0;
}
/* Validate the whole directory before relocation. A zero-width bundle
   reserves ordinal numbers but cannot be used as a target. */
static int entries(PC *p,const uint8_t *h,unsigned ordinal,unsigned *seg,unsigned *ip) {
    unsigned at=le(h+4),end=at+le(h+6),base=1;
    while(at<end&&h[at]) {
        if(end-at<2) return 0;
        unsigned count=h[at++],kind=h[at++],width=kind==255?6:kind?3:0;
        if(!fits(at,count*width,end)||base+count>65536) return 0;
        for(unsigned i=0;i<count;i++,at+=width,base++) {
            if(!kind) continue;
            if(kind==255&&le(h+at+1)!=0x3fcd) return 0;
            unsigned index=kind==255?h[at+3]:kind,target=le(h+at+width-2);
            if(!index||index>p->ne.nseg) return 0;
            NESegment *s=p->ne.seg+index-1;
            if(target>=(s->code?s->file:s->size)) return 0;
            if(base==ordinal) {*seg=index;*ip=target;return 1;}
        }
    }
    return !ordinal&&at<end;
}
static int relocate(PC *p,File *input,unsigned off,const uint8_t *h,unsigned first) {
    NE *n=&p->ne;
    unsigned size=input->item.size,left=size-off;
    unsigned mod=le(h+40),imp=le(h+42),modules=le(h+30),end=le(h+4);
    if(modules>64||mod>imp||imp>end||end>left||!fits(mod,2*modules,imp)) return 11;
    for(unsigned i=0;i<modules;i++)
        if(!lookup(h+imp,end-imp,le(h+mod+2*i))) return 11;
    /* Every patch consumes at least two distinct file bytes. Bound total
       work by the mapped spans and a separate CPU budget. Keep the per
       table, per chain and per byte overlap checks independent. */
    enum { MAX_MODULE_FIXUPS=8192 };
    unsigned segments=n->nseg-first,module_fixups=0,budget=0;
    for(unsigned i=0;i<segments;i++) budget+=n->seg[first+i].file/2;
    if(budget>MAX_MODULE_FIXUPS) budget=MAX_MODULE_FIXUPS;
    for(unsigned i=0;i<segments;i++) {
        const uint8_t *row=h+le(h+34)+8*i;
        if(!(le(row+4)&256)) continue;
        NESegment *s=n->seg+first+i;
        uint8_t patched[8192]={0};
        unsigned pos=((unsigned)le(row)<<(le(h+50)?le(h+50):9))+s->file;
        if(!fits(pos,2,size)) return 11;
        uint8_t buf[8];
        if(!read_at(input,pos,buf,2)) return 11;
        unsigned count=le(buf);
        pos+=2;
        if(!fits(pos,8*count,size)||count>4096) return 11;
        for(unsigned k=0;k<count;k++,pos+=8) {
            if(read_file(input,buf,8)!=8) return 11;
            const uint8_t *f=buf;
            unsigned type=f[0],kind=f[1],at=le(f+2),index=le(f+4),target=le(f+6);
            unsigned seg,offset,add=kind&4;
            kind&=~4u;
            /* OS floating-point fixups describe WAIT sequences, not
               address chains. Keep the original stream for the interpreter. */
            if(first&&kind!=1&&(kind||index==255||add)) return error(p,"NE DLL TYPE",pos,kind);
            if(kind==3) {
                const uint8_t prefixes[]={0,0x3e,0x36,0x2e,0x26};
                unsigned len=index==6?2:index==5?3:4;
                if(type!=5||!add||target||!index||index>6||!s->code||
                   !fits(at,len,s->file)||++module_fixups>budget)
                    return error(p,"NE FP",pos,index);
                const uint8_t *q=p->ram+s->base+at;
                if(index==6?(q[0]!=0x90||q[1]!=0x9b):
                   (q[0]!=0x9b||(index<5&&q[1]!=prefixes[index])||(q[len-2]&0xf8)!=0xd8))
                    return error(p,"NE FP PREFIX",pos,index);
                for(unsigned j=at;j<at+len;j++) {
                    if(patched[j/8]&(1u<<(j%8))) return error(p,"NE OVERLAP",pos,at);
                    patched[j/8]|=1u<<(j%8);
                }
                continue;
            }
            if((type!=2&&type!=3&&type!=5)||kind>2||!index)
                return error(p,"NE FIXUP",pos,type);
            if(!kind) {
                if(index==255&&!entries(p,h,target,&index,&target))
                    return error(p,"NE ORDINAL",pos,target);
                if(index>segments) return error(p,"NE TARGET",pos,index);
                NESegment *to=n->seg+first+index-1;
                if(target>=(to->code?to->file:to->size)) return error(p,"NE TARGET",pos,index);
                seg=to->sel;offset=target;
            } else {
                if(index>modules) return error(p,"NE IMPORT",pos,index);
                const uint8_t *dll=lookup(h+imp,end-imp,le(h+mod+2*(index-1)));
                const uint8_t *name=kind==2?lookup(h+imp,end-imp,target):0;
                if(kind==2&&!name) return error(p,"NE NAME",pos,target);
                unsigned api=import_index(dll,name,target);
                if(add) {
                    /* The legacy LibEntry startup call references the
                       initialization entry five bytes before InitTask.
                       No general arithmetic on native gate indices. */
                    if(!first||type!=3||api!=INIT_TASK||!fits(at,4,s->file)||
                       word(p,s->base+at)!=0xfffb||word(p,s->base+at+2))
                        return error(p,"NE IMPORT ADD",pos,index);
                    seg=NE_GATE;offset=NE_DLL_INIT+5;
                } else if(module_is(dll,"KERNEL")&&
                          (name?(name_is(name,"__AHSHIFT")||name_is(name,"__AHINCR")):(target==113||target==114))) {
                    if(type!=5) return error(p,"NE ABSOLUTE",pos,type);
                    seg=0;offset=(name?name_is(name,"__AHSHIFT"):target==113)?3:8;
                } else if(module_is(dll,"KERNEL")&&(name?name_is(name,"__WINFLAGS"):target==178)) {
                    if(type!=5) return error(p,"NE ABSOLUTE",pos,type);
                    seg=0;offset=NE_FLAGS;
                } else if(api<NE_APIS) {
                    seg=NE_GATE;offset=api;
                    ne_bind(&n->imports,api);
                } else if(first||module_is(dll,"OLESVR")||module_is(dll,"KERNEL")||module_is(dll,"USER")||module_is(dll,"GDI")||
                          module_is(dll,"COMMDLG")||module_is(dll,"SHELL")||module_is(dll,"MMSYSTEM")||
                          module_is(dll,"WIN87EM")||module_is(dll,"SOUND")||module_is(dll,"KEYBOARD")||module_is(dll,"TOOLHELP")||
                          !dependency(p,dll,name,target,&seg,&offset)) {
                    char msg[44]="NE IMPORT ";
                    for(unsigned j=0;j<dll[0]&&j<32;j++) msg[j+10]=dll[j+1];
                    return error(p,msg,pos,target);
                }
            }
            /* Each non-additive source contains the next offset. Reject
               cyclic or excessively long chains even if they overlap. */
            unsigned hops=0;
            do {
                if(!fits(at,type==3?4:2,s->file)||++hops>1024||++module_fixups>budget)
                    return error(p,"NE CHAIN",pos,at);
                for(unsigned j=at;j<at+(type==3?4:2);j++) {
                    if(patched[j/8]&(1u<<(j%8))) return error(p,"NE OVERLAP",pos,at);
                    patched[j/8]|=1u<<(j%8);
                }
                unsigned a=s->base+at;
                unsigned next=word(p,a);
                if(!add&&next==at) return error(p,"NE CYCLE",pos,at);
                putw16(p,a,(type==2?seg:offset)+(add?next:0));
                if(type==3) putw16(p,a+2,seg);
                at=add?65535:next;
            } while(at!=65535);
        }
    }
    n->fixups+=module_fixups;
    return 0;
}
static int load_ne(PC *p,File *f,unsigned off) {
    NE *n=&p->ne;
    unsigned size=f->item.size;
    if(p->s[SS]>0x10f0||off<64||!fits(off,64,size)) return 11;
    n->arena=0x11000;
    n->next_sel=0x4007;
    uint8_t *h=p->herc;
    if(!read_at(f,off,h,64)) return 11;
    unsigned header=le(h+4)+le(h+6);
    if(header<64||header>65536||!read_at(f,off,h,header)) return 11;
    unsigned left=size-off,table=le(h+34),shift=le(h+50);
    unsigned data=le(h+14),cs=le(h+22),ss=le(h+26),ip=le(h+20);
    n->nseg=le(h+28);
    if(le(h)!=0x454e||h[54]!=2||(le(h+12)&0xa000)||!n->nseg||
       n->nseg>NE_SEGMENTS||table<64||!fits(table,8*n->nseg,left)||
       !data||data>n->nseg||!cs||cs>n->nseg||ss!=data||shift>15||
       !fits(le(h+4),le(h+6),left)||le(h+36)>le(h+38)||le(h+40)>le(h+4)||
       le(h+36)<table+8*n->nseg||le(h+38)>le(h+40)||
       !fits(dword(h+44),le(h+32),size)) return error(p,"NE HEADER",off,h[54]);
    if(!shift) shift=9;
    /* The task arena owns descriptors. Reserve three more segments for
       the checked leaf DLL. The selector map never exposes this pool. */
    unsigned bytes=(n->nseg+3)*sizeof *n->seg;
    if(!fits(n->arena,bytes,p->capacity)) return 8;
    n->seg=(NESegment *)(void *)(p->ram+n->arena);
    n->arena=(n->arena+bytes+15)&~15u;
    unsigned starts[NE_SEGMENTS],ends[NE_SEGMENTS];
    for(unsigned i=0;i<n->nseg;i++) {
        const uint8_t *row=h+table+i*8;
        unsigned at=(unsigned)le(row)<<shift,flags=le(row+4);
        NESegment *s=n->seg+i;
        s->sel=0x1100+i*8;s->code=!(flags&1);
        s->file=at?extent(le(row+2)):0;
        s->size=extent(le(row+6));
        if(s->file>s->size) return error(p,"NE SEGMENT",off+table+8*i,i+1);
        s->readonly=s->code||!!(flags&128);
        if(i+1==data) {
            n->stack=(s->size+1)&~1u;
            n->top=n->stack+le(h+18);n->heap=n->heap_floor=le(h+16);
            if(n->top+n->heap>65535||s->readonly) return 8;
            s->size=n->top+n->heap;
        }
        if(i+1!=data) {
            s->base=n->arena;
            if(!fits(s->base,s->size,p->capacity)) return 8;
            n->arena=(s->base+s->size+15)&~15u;
        }
        if((flags&0x2008)||s->file>s->size||!fits(at,s->file,size)||
           (!at&&(flags&256))||(at&&at<off+le(h+4)+le(h+6)))
            return error(p,"NE SEGMENT",off+table+8*i,i+1);
        starts[i]=at;ends[i]=at+s->file;
        if(flags&256) {
            if(!fits(ends[i],2,size)) return error(p,"NE RELOCS",off,i+1);
            uint8_t bytes[2];
            if(!read_at(f,ends[i],bytes,2)) return 11;
            ends[i]+=2+8*le(bytes);
            if(ends[i]>size) return error(p,"NE RELOCS",off,i+1);
        }
        for(unsigned j=0;j<i;j++)
            if(starts[i]<ends[j]&&starts[j]<ends[i]) return error(p,"NE OVERLAP",at,i+1);
        if(i+1!=data&&s->file&&!read_at(f,at,p->ram+s->base,s->file)) return 11;
    }
    NESegment *d=&n->seg[data-1],*c=&n->seg[cs-1];
    if(d->code||!c->code||ip>=c->file||le(h+24)||le(h+18)<256||d->file<16)
        return error(p,"NE ENTRY",cs,ip);
    unsigned pos=le(h+36),limit=le(h+38);
    n->res=(struct NEResource *)(void *)(p->ram+n->arena);
    /* One descriptor per possible 12-byte record. */
    bytes=((limit-pos)/12)*sizeof *n->res;
    if(!fits(n->arena,bytes,p->capacity)) return 8;
    n->arena=(n->arena+bytes+15)&~15u;
    if(pos<limit) {
        if(!fits(pos,4,limit)||le(h+pos)>15) return 11;
        n->resource_names=n->arena;n->resource_len=limit-pos;
        if(!fits(n->arena,limit-pos,p->capacity)) return 8;
        for(unsigned i=pos;i<limit;i++) p->ram[n->arena++]=h[i];
        unsigned scale=le(h+pos);pos+=2;
        for(;;) {
            if(!fits(pos,2,limit)) return 11;
            unsigned type=le(h+pos);
            if(!type) break;
            if(!fits(pos,8,limit)) return 11;
            unsigned count=le(h+pos+2);pos+=8;
            if(!fits(pos,count*12,limit)||n->nres+count>NE_RES) return 11;
            for(unsigned j=0;j<count;j++,pos+=12) {
                unsigned start=le(h+pos)<<scale,len=le(h+pos+2)<<scale;
                if(start<off+header||!len||!fits(start,len,size)) return 11;
                for(unsigned k=0;k<n->nseg;k++)
                    if(start<ends[k]&&starts[k]<start+len) return 11;
                unsigned r=n->nres++;
                n->res[r].type=type;n->res[r].id=le(h+pos+6);
                /* Each task materializes its own movable DIB. Allow
                   palette edits there without mutating the source file. */
                unsigned flags=le(h+pos+4);
                n->res[r].mutable_data=(flags&0x30)==0x10||(type==0x8002&&(flags&0x10));
                n->res[r].offset=start;n->res[r].size=len;
                if(type==0x8002) continue;
                if(!fits(n->arena,len,p->capacity)) return 8;
                n->res[r].base=n->arena;
                if(!read_at(f,start,p->ram+n->arena,len)) return 11;
                n->arena=(n->arena+len+15)&~15u;
            }
        }
    }
    n->control=n->standard;
    for(unsigned j=0;j<n->nres;j++) {
        const struct NEResource *r=n->res+j;
        if(r->type!=0x8005||!r->base||r->size<16) continue;
        unsigned count=p->ram[r->base+4]+!!(p->ram[r->base+3]&0x40);
        if(count>NE_CHILDREN&&count<=NE_LARGE_CHILDREN) {
            unsigned bytes=NE_LARGE_CHILDREN*sizeof(WControl);
            unsigned base=(n->arena+15)&~15u;
            if(!fits(base,bytes,p->capacity)||!fits((base+bytes+15)&~15u,d->size,p->capacity)) break;
            n->control=(WControl *)(void *)(p->ram+base);
            memset(n->control,0,bytes);n->arena=(base+bytes+15)&~15u;
            break;
        }
    }
    /* Keep DGROUP last for in-place growth of the initial local heap. */
    d->base=(n->arena+15)&~15u;
    if(!fits(d->base,d->size,p->capacity)) return 8;
    if(!read_at(f,starts[data-1],p->ram+d->base,d->file)) return 11;
    n->arena=(d->base+d->size+15)&~15u;
    if(!entries(p,h,0,0,0)) return error(p,"NE EXPORT",le(h+4),0);
    int err=relocate(p,f,off,h,0);
    if(err) return err;
    n->data=d->sel;
    p->s[SS]=p->s[DS]=d->sel;p->s[CS]=c->sel;
    p->ip=ip;p->r[SP]=n->top;
    for(unsigned i=0;i<sizeof f->item.name&&f->item.name[i];i++) n->path[i]=f->item.name[i];
    p->image_volume=f->vol;p->image_id=f->item.id;p->image_size=f->item.size;
    n->version=le(h+62);n->item=p->menu;n->dialogs=p->dialogs;n->pixels=p->raster;
    n->workspace=p->ram;n->workspace_size=p->capacity;
    memset(n->pixels,0,sizeof p->raster);
    n->task=1;n->active=1;
    if(n->dll.data) {
        if(n->top<n->stack+4) return 11;
        unsigned sp=n->top-4;
        putw16(p,d->base+sp,NE_RETURN);putw16(p,d->base+sp+2,NE_GATE);
        n->frame[0]=(NEFrame){c->sel,ip,n->top,n->top,d->sel,0,0,0,4};
        n->depth=n->dll.initializing=1;
        p->s[CS]=n->dll.initial_cs;p->ip=n->dll.start;p->s[DS]=n->dll.data;
        p->r[SP]=sp;p->r[CX]=n->dll.heap;p->r[DI]=n->dll.data;
    }
    return 0;
}
int ne_load(PC *p,File *f,unsigned off) {
    int err=load_ne(p,f,off);
    if(err) memset(&p->ne,0,sizeof p->ne);
    return err;
}
/* Read an indexed bitmap only on first use. Commit after a complete read.
   Pure resources remain read-only. */
unsigned ne_materialize(PC *p,unsigned i) {
    NE *n=&p->ne;
    if(i>=n->nres) return 0;
    struct NEResource *r=n->res+i;
    if(r->base) return r->base;
    unsigned start,end;
    if(!r->size||!arena_end(n->arena,0,16,p->capacity,&start)||
       !arena_end(start,r->size,16,p->capacity,&end)) return 0;
    NEBlock *slot=0;
    for(unsigned j=0;j<NE_GLOBALS;j++)
        if(n->global[j].handle&&n->global[j].base<end) {
            /* A live global can pin the frontier. Cache in a disjoint
               task span instead and leave the frontier untouched. */
            slot=ne_private_span(p,r->size,16,&start);
            if(!slot) return 0;
            break;
        }
    File f;
    if(pc_open(p,&f,n->path)) return 0;
    uint8_t *dest=guest_buffer(p->ram,p->capacity,start,r->size,G_WRITE);
    int ok=dest&&read_at(&f,r->offset,dest,r->size);
    close_file(&f);
    if(!ok) return 0;
    if(slot) *slot=(NEBlock){65535,0,1,0,start,r->size};
    else n->arena=end;
    return r->base=start;
}
/* Nonfaulting probes and faulting CPU accesses share one span check.
   A zero base is reserved for failure. No linear DOS aliases in Win16. */
unsigned ne_map(PC *p,unsigned sel,unsigned off,unsigned len,int write) {
    NE *n=&p->ne;
    if(!sel||off>65535) return 0;
    if(sel>=0x4007) for(unsigned i=0;i<16;i++) {
        if(n->alias[i].id!=sel) continue;
        if(!fits(off,len,n->alias[i].limit+1u)||!n->alias[i].source) return 0;
        sel=n->alias[i].source;
        break;
    }
    for(unsigned i=0;i<n->nseg;i++) {
        NESegment *s=n->seg+i;
        if(sel==s->sel)
            return fits(off,len,s->code?s->file:s->size)&&(!write||!s->readonly)?s->base+off:0;
    }
    if(sel+8==p->psp&&!write&&fits(off,len,128)) return n->psp_base-128+off;
    if(sel==p->psp&&(!write||off>=0x81)&&fits(off,len,256)) return n->psp_base+off;
    for(unsigned i=0;i<NE_GLOBALS;i++)
        if(n->global[i].sel==sel&&fits(off,len,n->global[i].size)) return n->global[i].base+off;
    for(unsigned i=0;i<n->nres;i++)
        if(n->res[i].sel==sel&&(!write||n->res[i].mutable_data)&&fits(off,len,n->res[i].size)) return n->res[i].base+off;
    return 0;
}
unsigned ne_address(PC *p,unsigned sel,unsigned off,unsigned len,int write) {
    unsigned a=ne_map(p,sel,off,len,write);
    if(!a) fault(p,BAD_MEM,(sel<<16)|(uint16_t)off);
    return a;
}
int ne_writable(PC *p,unsigned addr,unsigned len) {
    NE *n=&p->ne;
    if(n->psp_base&&fits(addr-n->psp_base-0x81,len,127)) return 1;
    for(unsigned i=0;i<n->nseg;i++)
        if(!n->seg[i].readonly&&fits(addr-n->seg[i].base,len,n->seg[i].size)) return 1;
    for(unsigned i=0;i<n->nres;i++)
        if(n->res[i].sel&&n->res[i].mutable_data&&fits(addr-n->res[i].base,len,n->res[i].size)) return 1;
    for(unsigned i=0;i<NE_GLOBALS;i++)
        if(n->global[i].sel&&fits(addr-n->global[i].base,len,n->global[i].size)) return 1;
    return 0;
}

/* Leaf libraries have one or two code segments. Keep the module unpublished until every
   bundle, exported name and executable range has been checked. */
static int leaf_image(PC *p,File *f,NELeaf *out) {
    NE *n=&p->ne;
    uint8_t h[4096];
    if(!read_at(f,0,h,64)||le(h)!=0x5a4d) return 0;
    unsigned off=dword(h+60);
    if(off<64||!read_at(f,off,h,64)||le(h)!=0x454e||!(le(h+12)&0x8000)||h[54]!=2||
       le(h+26)||le(h+50)>15) return 0;
    unsigned total=le(h+28),init=le(h+22);
    int pair=total==2||total==3;
    if(pair) {
        if(n->active||!init||init>=total||le(h+14)!=total||(le(h+12)&3)!=1) return 0;
    } else if(total!=1||le(h+30)||init) return 0;
    unsigned pos=le(h+4),end=pos+le(h+6),table=le(h+34);
    if(end>sizeof h||!fits(table,8*total,pos)||table<64||!read_at(f,off,h,end)) return 0;
    unsigned shift=le(h+50)?le(h+50):9,first=n->nseg,codes=total-pair;
    if(first>NE_SEGMENTS||n->next_sel>0xfff0-8*total) return 0;
    unsigned previous=off+end;
    out->base=n->arena;out->sel=n->next_sel;
    for(unsigned i=0;i<codes;i++) {
        const uint8_t *row=h+table+8*i;
        unsigned start=(unsigned)le(row)<<shift,len=extent(le(row+2)),space=extent(le(row+6));
        if(start<previous||(le(row+4)&(pair?0x2009:0x2109))||len>space||
           !fits(n->arena,space,p->capacity)) return 0;
        for(unsigned j=0;j<NE_GLOBALS;j++)
            if(n->global[j].handle&&n->global[j].base<n->arena+space) return 0;
        if(!read_at(f,start,p->ram+n->arena,len)) return 0;
        /* A trailing instruction operand may lie in declared zero-fill.
           Keep instruction starts and relocations bounded by file bytes. */
        memset(p->ram+n->arena+len,0,space-len);
        n->seg[n->nseg++]=(NESegment){n->next_sel,space,len,1,n->arena,1,1};
        n->next_sel+=8;n->arena=(n->arena+space+1)&~1u;
        previous=start+len;
    }
    unsigned ordinal=0,shared=0;
    while(pos<end&&h[pos]) {
        if(end-pos<2) return 0;
        unsigned count=h[pos++],index=h[pos++];
        if(!index) {ordinal+=count;continue;}
        unsigned width=index==255?6:3;
        if((index>codes&&index!=255)||!fits(pos,count*width,end)||out->used+count>18) return 0;
        for(;count;count--,pos+=width) {
            unsigned code=index==255?h[pos+3]:index;
            if(!code||code>codes||(index==255&&le(h+pos+1)!=0x3fcd)) return 0;
            NESegment *segment=n->seg+first+code-1;
            unsigned entry=le(h+pos+width-2);
            if(entry>=segment->file||ordinal>=65535) return 0;
            out->entry[out->used].cs=segment->sel;
            if(h[pos]&2) shared|=1u<<out->used;
            out->entry[out->used].ip=entry;out->entry[out->used++].ordinal=++ordinal;
        }
    }
    if(!out->used||pos>=end) return 0;
    pos=le(h+38);
    while(pos<end&&h[pos]) {
        unsigned size=h[pos++];
        if(!fits(pos,size+2,end)) return 0;
        unsigned num=le(h+pos+size);
        for(unsigned j=0;j<out->used;j++) if(num==out->entry[j].ordinal&&size<32)
            for(unsigned k=0;k<size;k++) out->entry[j].name[k]=h[pos+k];
        pos+=size+2;
    }
    if(pos>=end) return 0;
    if(pair) {
        uint8_t names[1024];
        unsigned bytes=le(h+32),j=0;
        if(bytes>sizeof names||!bytes||!read_at(f,dword(h+44),names,bytes)) return 0;
        while(j<bytes&&names[j]) {
            unsigned size=names[j++];
            if(!fits(j,size+2,bytes)) return 0;
            unsigned num=le(names+j+size);
            for(unsigned k=0;k<out->used;k++) if(num==out->entry[k].ordinal) {
                if(size>=32||out->entry[k].name[0]) return 0;
                for(unsigned l=0;l<size;l++) out->entry[k].name[l]=names[j+l];
            }
            j+=size+2;
        }
        if(j>=bytes||le(h+20)>=n->seg[first+init-1].file) return 0;
        out->initial_cs=n->seg[first+init-1].sel;
        const uint8_t *row=h+table+8*codes;
        unsigned start2=(unsigned)le(row)<<(shift?shift:9),data_len=extent(le(row+2));
        unsigned space=extent(le(row+6)),heap=le(h+16);
        if((le(row+4)&0x2189)!=1||start2<previous||data_len>space||space+heap>65536||
           !fits(n->arena,space+heap,p->capacity)) return 0;
        memset(p->ram+n->arena,0,space+heap);
        if(!read_at(f,start2,p->ram+n->arena,data_len)) return 0;
        out->data=n->next_sel;n->next_sel+=8;out->heap=n->dll_floor=heap;out->start=le(h+20);
        n->seg[n->nseg++]=(NESegment){out->data,space+heap,data_len,0,n->arena,0,1};
        n->arena=(n->arena+space+heap+1)&~1u;
        bytes=NE_BLOCKS*sizeof(NEBlock);
        n->arena=(n->arena+3)&~3u;
        if(!fits(n->arena,bytes,p->capacity)||space>65535) return 0;
        out->local=(NEBlock *)(void *)(p->ram+n->arena);
        memset(out->local,0,bytes);out->local_base=space;n->arena+=bytes;
        if(relocate(p,f,off,h,first)) return 0;
        /* Single-data exports load their own DGROUP selector. */
        for(unsigned i=0;i<out->used;i++) if(shared&(1u<<i)) {
            NESegment *segment=n->seg+first+(out->entry[i].cs-out->sel)/8;
            unsigned a=segment->base+out->entry[i].ip;
            if(!fits(out->entry[i].ip,3,segment->file)||p->ram[a+2]!=0x90) continue;
            if(word(p,a)==0x581e||word(p,a)==0xd88c) {
                p->ram[a]=0xb8;putw16(p,a+1,out->data);
            }
        }
    }
    out->refs=1;
    return 1;
}
unsigned ne_leaf(PC *p,const char *path,int load) {
    NELeaf *dll=&p->ne.dll;
    if(dll->refs) {
        if(compare(dll->path,path)||dll->refs==65535) return 0;
        dll->refs+=load;return dll->sel;
    }
    if(!load) return 0;
    NELeaf candidate={0};
    File file;
    if(pc_open(p,&file,path)) return 0;
    NE *n=&p->ne;
    unsigned first=n->nseg,arena=n->arena,sel=n->next_sel,fixups=n->fixups;
    NEImports imports=n->imports;
    int ok=leaf_image(p,&file,&candidate);
    close_file(&file);
    if(!ok) {
        while(n->nseg>first) n->seg[--n->nseg]=(NESegment){0};
        n->arena=arena;n->next_sel=sel;n->fixups=fixups;n->imports=imports;
        return 0;
    }
    for(unsigned i=0;i<63&&path[i];i++) candidate.path[i]=path[i];
    *dll=candidate;
    return dll->sel;
}
