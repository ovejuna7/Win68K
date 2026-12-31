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
            *seg=leaf->sel;*ip=leaf->entry[i].ip;return 1;
        }
    return 0;
}
static int relocate(PC *p,File *input,unsigned off) {
    NE *n=&p->ne;
    const uint8_t *h=p->herc;
    unsigned size=input->item.size,left=size-off;
    unsigned mod=le(h+40),imp=le(h+42),modules=le(h+30),end=le(h+4);
    if(modules>64||mod>imp||imp>end||end>left||!fits(mod,2*modules,imp)) return 11;
    for(unsigned i=0;i<modules;i++)
        if(!lookup(h+imp,end-imp,le(h+mod+2*i))) return 11;
    unsigned segments=n->nseg;
    for(unsigned i=0;i<segments;i++) {
        const uint8_t *row=h+le(h+34)+8*i;
        if(!(le(row+4)&256)) continue;
        NESegment *s=n->seg+i;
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
            if((type!=2&&type!=3&&type!=5)||kind>2||!index)
                return error(p,"NE FIXUP",pos,type);
            if(!kind) {
                if(index>segments||target>=n->seg[index-1].size) return error(p,"NE TARGET",pos,index);
                seg=n->seg[index-1].sel;offset=target;
            } else {
                if(index>modules||add) return error(p,"NE IMPORT",pos,index);
                const uint8_t *dll=lookup(h+imp,end-imp,le(h+mod+2*(index-1)));
                const uint8_t *name=kind==2?lookup(h+imp,end-imp,target):0;
                if(kind==2&&!name) return error(p,"NE NAME",pos,target);
                unsigned api;
                for(api=0;api<NE_APIS;api++) {
                    const NEImport *a=ne_imports+api;
                    if(module_is(dll,a->dll)&&(name?name_is(name,a->name):target==a->ordinal)) break;
                }
                if(api<NE_APIS) {
                    seg=NE_GATE;offset=api;
                    ne_bind(&n->imports,api);
                } else if(module_is(dll,"KERNEL")||module_is(dll,"USER")||module_is(dll,"GDI")||
                          module_is(dll,"KEYBOARD")||module_is(dll,"TOOLHELP")||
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
                if(!fits(at,type==3?4:2,s->file)||++hops>1024||++n->fixups>4096)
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
    return 0;
}
int ne_load(PC *p,File *f,unsigned off) {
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
            n->top=n->stack+le(h+18);n->heap=le(h+16);
            if(n->top+n->heap>65535||s->readonly) return 8;
            s->size=n->top+n->heap;
        }
        s->base=n->arena;
        if(!fits(s->base,s->size,p->capacity)) return 8;
        n->arena=(s->base+s->size+15)&~15u;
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
        if(s->file&&!read_at(f,at,p->ram+s->base,s->file)) return 11;
    }
    NESegment *d=&n->seg[data-1],*c=&n->seg[cs-1];
    if(d->code||!c->code||ip>=c->file||le(h+24)||le(h+18)<256||d->file<16)
        return error(p,"NE ENTRY",cs,ip);
    unsigned pos=le(h+36),limit=le(h+38);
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
                if(start<off+header||!fits(start,len,size)||len>65536) return 11;
                for(unsigned k=0;k<n->nseg;k++)
                    if(start<ends[k]&&starts[k]<start+len) return 11;
                if(!fits(n->arena,len,p->capacity)) return 8;
                unsigned r=n->nres++;
                n->res[r].type=type;n->res[r].id=le(h+pos+6);
                n->res[r].base=n->arena;n->res[r].size=len;
                if(!read_at(f,start,p->ram+n->arena,len)) return 11;
                n->arena=(n->arena+len+15)&~15u;
            }
        }
    }
    /* Validate fixed export bundles, even though RegisterClass supplies
       the actual window procedure through a relocated far pointer. */
    unsigned at=le(h+4),end=at+le(h+6);
    while(at<end&&h[at]) {
        if(end-at<2) return error(p,"NE EXPORT",at,0);
        unsigned count=h[at++],index=h[at++];
        if(!index) continue;
        if(index>n->nseg||!n->seg[index-1].code||!fits(at,count*3,end))
            return error(p,"NE EXPORT",at,index);
        while(count--) {
            if(le(h+at+1)>=n->seg[index-1].file) return error(p,"NE EXPORT",at,index);
            at+=3;
        }
    }
    if(at==end) return error(p,"NE EXPORT",at,0);
    int err=relocate(p,f,off);
    if(err) {
        if(n->dll.refs) {
            n->arena=n->dll.base;n->seg[--n->nseg]=(NESegment){0};
            n->dll=(NELeaf){0};
        }
        n->imports=(NEImports){0};
        return err;
    }
    n->data=d->sel;
    p->s[SS]=p->s[DS]=d->sel;p->s[CS]=c->sel;
    p->ip=ip;p->r[SP]=n->top;
    for(unsigned i=0;i<sizeof f->item.name&&f->item.name[i];i++) n->path[i]=f->item.name[i];
    n->version=le(h+62);n->dialogs=p->dialogs;n->pixels=p->raster;
    memset(n->pixels,0,sizeof p->raster);
    n->task=1;n->active=1;
    return 0;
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
    if(sel==p->psp&&!write&&fits(off,len,256)) return n->psp_base+off;
    for(unsigned i=0;i<NE_BLOCKS;i++)
        if(n->global[i].sel==sel&&fits(off,len,n->global[i].size)) return n->global[i].base+off;
    if(!write) for(unsigned i=0;i<n->nres;i++)
        if(n->res[i].sel==sel&&fits(off,len,n->res[i].size)) return n->res[i].base+off;
    return 0;
}
unsigned ne_address(PC *p,unsigned sel,unsigned off,unsigned len,int write) {
    unsigned a=ne_map(p,sel,off,len,write);
    if(!a) fault(p,BAD_MEM,(sel<<16)|(uint16_t)off);
    return a;
}
int ne_writable(PC *p,unsigned addr,unsigned len) {
    NE *n=&p->ne;
    for(unsigned i=0;i<n->nseg;i++)
        if(!n->seg[i].readonly&&fits(addr-n->seg[i].base,len,n->seg[i].size)) return 1;
    for(unsigned i=0;i<NE_BLOCKS;i++)
        if(n->global[i].sel&&fits(addr-n->global[i].base,len,n->global[i].size)) return 1;
    return 0;
}

/* No-data leaf libraries. Keep the module unpublished until every
   bundle, exported name and executable range has been checked. */
static int leaf_image(PC *p,File *f,NELeaf *out) {
    NE *n=&p->ne;
    uint8_t h[4096];
    if(!read_at(f,0,h,64)||le(h)!=0x5a4d) return 0;
    unsigned off=dword(h+60);
    if(!read_at(f,off,h,64)||le(h)!=0x454e||!(le(h+12)&0x8000)||h[54]!=2||
        le(h+28)!=1||le(h+30)||le(h+22)||le(h+26)||le(h+50)>15) return 0;
    unsigned pos=le(h+4),end=pos+le(h+6),table=le(h+34);
    if(end>sizeof h||!fits(table,8,pos)||table<64||!read_at(f,off,h,end)) return 0;
    unsigned shift=le(h+50),start=le(h+table)<<(shift?shift:9);
    unsigned len=extent(le(h+table+2));
    if(start<off+end||(le(h+table+4)&0x2109)||len>extent(le(h+table+6))||
       !fits(n->arena,len,p->capacity)||n->nseg==NE_SEGMENTS) return 0;
    for(unsigned i=0;i<NE_BLOCKS;i++) if(n->global[i].handle&&n->global[i].base<n->arena+len) return 0;
    unsigned ordinal=0;
    while(pos<end&&h[pos]) {
        if(end-pos<2) return 0;
        unsigned count=h[pos++],index=h[pos++];
        if(!index) {ordinal+=count;continue;}
        unsigned width=index==255?6:3;
        if((index!=1&&index!=255)||!fits(pos,count*width,end)||out->used+count>16) return 0;
        for(;count;count--,pos+=width) {
            if(index==255&&h[pos+3]!=1) return 0;
            unsigned entry=le(h+pos+width-2);
            if(entry>=len||ordinal>=65535) return 0;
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
    if(pos>=end||!read_at(f,start,p->ram+n->arena,len)||n->next_sel>=0xfff0) return 0;
    out->base=n->arena;out->sel=n->next_sel;n->next_sel+=8;
    n->seg[n->nseg++]=(NESegment){out->sel,len,len,1,n->arena,1,1};
    n->arena=(n->arena+len+1)&~1u;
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
    int ok=leaf_image(p,&file,&candidate);
    close_file(&file);
    if(!ok) return 0;
    for(unsigned i=0;i<63&&path[i];i++) candidate.path[i]=path[i];
    *dll=candidate;
    return dll->sel;
}
