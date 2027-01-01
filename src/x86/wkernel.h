/* Native services behind the checked Pascal bridge. Offsets in local[]
   are DGROUP-relative so moving DGROUP does not invalidate a handle. */
#include <stddef.h>
extern void *memcpy(void *,const void *,size_t);
extern void *memset(void *,int,size_t);
static unsigned farval(PC *p,unsigned a) {return word(p,a)+65536u*word(p,a+2);}
static unsigned pack(unsigned lo16,unsigned hi16) {return (uint16_t)lo16+(hi16<<16);}
static unsigned mapped(PC *p,unsigned farptr,unsigned len,int write) {
    return ne_map(p,farptr>>16,(uint16_t)farptr,len,write);
}
static int checked_string(PC *p,unsigned a,char *dest,unsigned cap) {
    unsigned src=farval(p,a);
    for(unsigned i=0;i<cap;i++) {
        unsigned b=mapped(p,src,i+1,0);
        if(!b) break;
        if(!p->ram[b+i]) {memcpy(dest,p->ram+b,i+1);return i;}
    }
    return -1;
}
static unsigned copy_out(PC *p,unsigned dest,const char *s,unsigned cap) {
    if(!cap) return 0;
    unsigned n=0;
    while(n+1<cap&&s[n]) n++;
    unsigned b=mapped(p,dest,n+1,1);
    if(!b) return 0;
    for(unsigned i=0;i<n;i++) p->ram[b+i]=s[i];
    p->ram[b+n]=0;
    return n;
}
static void move_bytes(uint8_t *to,const uint8_t *from,unsigned count) {
    if(to>from) {while(count) {count--;to[count]=from[count];}}
    else for(unsigned i=0;i<count;i++) to[i]=from[i];
}
static unsigned new_selector(NE *n) {
    if(n->next_sel>=0xfff0) return 0;
    unsigned s=n->next_sel;n->next_sel+=8;
    return s;
}
/* First-fit over live spans. With a zero request report the largest hole.
   Reallocation may reuse its own extent, including overlapping moves. */
static unsigned hole(PC *p,int local,unsigned size,NEBlock *skip) {
    NE *n=&p->ne;
    int lib=local&&n->dll.local&&p->s[DS]==n->dll.data;
    NEBlock *blocks=lib?n->dll.local:local?n->local:n->global;
    unsigned first=local?n->top:n->arena,limit=local?n->top+n->heap:p->capacity,best=0;
    if(lib) {first=n->dll.local_base;limit=first+n->dll.heap;}
    /* A task with a second DGROUP can extend its heap at the low
       frontier. Allocate global blocks downwards from the high end. */
    if(!local&&n->dll.local&&size) {
        while(limit>=first&&limit-first>=size) {
            unsigned high=first,next=first;
            for(NEBlock *b=blocks;b<blocks+NE_GLOBALS;b++) {
                if(b==skip||!b->handle||b->base>=limit||b->base<first) continue;
                if(b->base+b->size>high) {high=b->base+b->size;next=b->base;}
            }
            if(high<=limit-size) return limit-size;
            limit=next;
        }
        return 0;
    }
    while(first<limit) {
        unsigned end=limit,next=limit;
        for(NEBlock *b=blocks;b<blocks+(local?NE_BLOCKS:NE_GLOBALS);b++) {
            if(b==skip||!b->handle||b->base<first||b->base>=end) continue;
            end=b->base;next=b->base+b->size;
        }
        if(size&&end-first>=size) return first;
        if(end-first>best) best=end-first;
        first=next;
    }
    return size?0:best;
}
/* Find task-owned storage without issuing a guest handle. This is a
   proposal until the caller publishes the block. Do not allocate or
   enter a guest callback between this check and publication. */
NEBlock *ne_private_span(PC *p,unsigned bytes,unsigned align,unsigned *base) {
    NE *n=&p->ne;
    if(!bytes||!align||(align&(align-1))||align>16||align-1>p->capacity||bytes>p->capacity-(align-1)) return 0;
    for(unsigned i=0;i<NE_GLOBALS;i++) if(!n->global[i].handle) {
        unsigned pos=hole(p,0,bytes+align-1,0);
        if(!pos) return 0;
        *base=(pos+align-1)&~(align-1);
        return n->global+i;
    }
    return 0;
}
/* Compact a mapped local heap, with no guest calls or fallible operations
   after validation. Fixed spans, locks and the editor's retained view are
   barriers. Stable ordering lets each copy move down without scratch RAM. */
static unsigned compact_extent(uint8_t *data,unsigned start,unsigned size,
                               NEBlock *blocks,unsigned count,unsigned pinned,
                               unsigned minimum) {
    NEBlock *order[NE_BLOCKS];
    unsigned used=0;
    if(count>NE_BLOCKS||start>65536||size>65536-start) return 0;
    for(unsigned i=0;i<count;i++) {
        NEBlock *b=blocks+i;
        if(!b->handle||!b->size) continue;
        if(b->base<start||b->size>size||b->base-start>size-b->size) return 0;
        unsigned k=used++;
        while(k&&order[k-1]->base>b->base) {order[k]=order[k-1];k--;}
        order[k]=b;
    }
    for(unsigned i=1;i<used;i++)
        if(order[i-1]->base+order[i-1]->size>order[i]->base) return 0;
    if(minimum>=size) return size;
    unsigned next=start;
    for(unsigned i=0;i<used;i++) {
        NEBlock *b=order[i];
        if((b->flags&2)&&!b->locks&&b->handle!=pinned&&next<b->base) {
            move_bytes(data+next,data+b->base,b->size);
            b->base=next;
        }
        next=b->base+b->size;
    }
    return next-start>minimum?next-start:minimum;
}
static unsigned local_shrink(PC *p,unsigned selector,unsigned request) {
    NE *n=&p->ne;
    if(!selector) selector=p->s[DS];
    int lib=n->dll.local&&selector==n->dll.data;
    if(!lib&&selector!=n->data) return 0;
    unsigned start=lib?n->dll.local_base:n->top,size=lib?n->dll.heap:n->heap;
    unsigned floor=lib?n->dll_floor:n->heap_floor;
    if(!size||floor>size||start>65536||size>65536-start) return 0;
    unsigned base=ne_map(p,selector,0,start+size,1);
    if(!base||base>p->capacity||start+size>p->capacity-base) return 0;
    unsigned minbytes=request<floor?floor:(request+1)&~1u;
    unsigned extent=compact_extent(p->ram+base,start,size,lib?n->dll.local:n->local,
                                    NE_BLOCKS,lib?0:n->edit.handle,minbytes);
    if(!extent||extent==size) return extent;
    if(lib) n->dll.heap=extent;
    else n->heap=extent;
    /* Only reclaim a trailing segment. An interior DGROUP keeps its
       backing for regrowth without invalidating later owners. */
    for(unsigned i=0;i<n->nseg;i++) {
        NESegment *d=n->seg+i;
        if(d->sel==selector&&d->size==start+size&&
           ((base+d->size+15)&~15u)==n->arena) {
            d->size=start+extent;
            n->arena=(base+d->size+15)&~15u;
            break;
        }
    }
    return extent;
}
/* The header describes the initial heap. Grow only into unowned
   contiguous bytes, preserving every existing near pointer and selector. */
static unsigned grow_local(PC *p,unsigned size,NEBlock *skip) {
    NE *n=&p->ne;
    int lib=n->dll.local&&p->s[DS]==n->dll.data;
    unsigned start=lib?n->dll.local_base:n->top;
    for(unsigned i=0;i<NE_BLOCKS;i++) {
        NEBlock *b=(lib?n->dll.local:n->local)+i;
        if(b!=skip&&b->handle&&start<b->base+b->size) start=b->base+b->size;
    }
    if(start+size>65535) return 0;
    for(unsigned i=0;i<n->nseg;i++) {
        NESegment *d=n->seg+i;
        if(d->sel!=(lib?n->dll.data:n->data)) continue;
        if(start+size<=d->size) {
            if(lib) n->dll.heap=start+size-n->dll.local_base;
            else n->heap=start+size-n->top;
            return start;
        }
        unsigned end=d->base+start+size;
        /* DLL near pointers survive movement of their selector. Leave
           the existing region intact until all bounds have been checked. */
        if(lib&&((d->base+d->size+15)&~15u)<n->arena) {
            unsigned dest=(n->arena+15)&~15u;
            end=dest+start+size;
            if(end>p->capacity||start+size<d->size) return 0;
            for(unsigned j=0;j<NE_GLOBALS;j++)
                if(n->global[j].handle&&n->global[j].base<end) return 0;
            move_bytes(p->ram+dest,p->ram+d->base,d->size);
            d->base=dest;
        }
        if(((d->base+d->size+15)&~15u)<n->arena||end>p->capacity) return 0;
        for(unsigned j=0;j<NE_GLOBALS;j++)
            if(n->global[j].handle&&n->global[j].base<end) return 0;
        if(d->size<start+size) d->size=start+size;
        if(lib) n->dll.heap=start+size-n->dll.local_base;
        else n->heap=start+size-n->top;
        if(n->arena<end) n->arena=(end+15)&~15u;
        return start;
    }
    return 0;
}
static unsigned heap_op(PC *p,unsigned api,unsigned h,unsigned size,unsigned flags) {
    NE *n=&p->ne;
    int local=api<=W_LOCALCOMPACT;
    int lib=local&&n->dll.local&&p->s[DS]==n->dll.data;
    NEBlock *blocks=lib?n->dll.local:local?n->local:n->global,*b=0;
    int alloc=api==W_LOCALALLOC||api==W_GLOBALALLOC;
    int resize=api==W_LOCALREALLOC||api==W_GLOBALREALLOC;
    if(api==W_LOCALCOMPACT||api==W_GLOBALCOMPACT) return hole(p,local,0,0);
    for(unsigned i=0;i<(local?NE_BLOCKS:NE_GLOBALS);i++) {
        NEBlock *x=blocks+i;
        if(alloc?!x->handle:(h&&(local||x->sel)&&x->handle&&(x->handle==h||
           (api==W_LOCALHANDLE&&x->base==h)||(!local&&x->sel==h)))) {b=x;break;}
    }
    if(!b) {
        if(h&&!local) for(unsigned i=0;i<n->nres;i++) if(n->res[i].sel==h) {
            if(api==W_GLOBALLOCK) return pack(0,h);
            if(api==W_GLOBALSIZE) return n->res[i].size;
            if(api==W_GLOBALHANDLE||api==W_GLOBALHANDLENORIP) return pack(h,h);
        }
        if(api==W_GLOBALHANDLE||api==W_GLOBALHANDLENORIP)
            for(unsigned i=0;i<n->nseg;i++) if(n->seg[i].sel==h) return pack(h,h);
        return api==W_LOCALFREE||api==W_GLOBALFREE?h:0;
    }
    if(alloc||resize) {
        if(local&&alloc&&!size&&(flags&2)) {
            unsigned sel=new_selector(n);
            if(!sel) return 0;
            b->sel=b->handle=sel;b->flags=flags;return sel;
        }
        if(local&&resize&&!size&&(flags&2)&&(b->flags&2)&&!b->locks) {
            b->size=b->base=0;return h;
        }
        if(!size||size>65536||b->locks) return 0;
        if(alloc&&n->next_sel>=0xfff0) return 0;
        size=(size+1)&~1u;
        unsigned pos=hole(p,local,size,b);
        if(!pos&&local&&(alloc||(b->flags&2)||(flags&2))) pos=grow_local(p,size,b);
        if(!pos) return 0;
        unsigned base=lib?ne_map(p,n->dll.data,0,n->dll.local_base+n->dll.heap,1):
                      local?ne_map(p,n->data,0,n->top+n->heap,1):0;
        if(local&&!base) return 0;
        if(alloc) {
            unsigned sel=new_selector(n);
            if(!sel) return 0;
            b->sel=sel;b->flags=flags;
            b->handle=local&&!(flags&2)?pos:sel;
        } else {
            if(local&&!(b->flags&2)&&b->base!=pos) {
                if(!(flags&2)) return 0;
                b->handle=pos;
            }
            move_bytes(p->ram+base+pos,p->ram+base+b->base,b->size<size?b->size:size);
        }
        if(size>b->size&&(flags&64)) memset(p->ram+base+pos+b->size,0,size-b->size);
        b->size=size;b->base=pos;
        return b->handle;
    }
    switch(api) {
    case W_LOCALFREE:case W_GLOBALFREE:
        if(b->locks) return h;
        *b=(NEBlock){0};return 0;
    case W_LOCALLOCK:case W_GLOBALLOCK:case W_GLOBALWIRE:case W_GLOBALFIX:case W_GLOBALPAGELOCK:
        if(!b->size||b->locks==255) return 0;
        if((b->flags&2)||api==W_GLOBALPAGELOCK) b->locks++;
        if(api==W_GLOBALPAGELOCK) return b->locks;
        return local?b->base:pack(0,b->sel);
    case W_LOCALUNLOCK:case W_GLOBALUNLOCK:case W_GLOBALUNWIRE:case W_GLOBALUNFIX:case W_GLOBALPAGEUNLOCK:
        if(b->locks) b->locks--;
        return b->locks;
    case W_LOCALSIZE:case W_GLOBALSIZE:return b->size;
    case W_LOCALFLAGS:case W_GLOBALFLAGS:return b->locks|(b->flags&0xf00)|(!b->size?0x4000:0);
    case W_LOCALHANDLE:return b->handle;
    default:return pack(b->handle,b->sel);
    }
}
static unsigned heap_call(PC *p,unsigned api,unsigned a) {
    int local=api<=W_LOCALCOMPACT,resize=api==W_LOCALREALLOC||api==W_GLOBALREALLOC;
    unsigned size=0,flags=0;
    if(resize||api==W_LOCALALLOC||api==W_GLOBALALLOC) {
        size=local?word(p,a+2*resize):farval(p,a+2*resize);
        flags=word(p,a+(resize?0:local?2:4));
    }
    unsigned h=word(p,a+(resize?(local?4:6):0));
    unsigned value=heap_op(p,api,h,size,flags);
    if(local&&h==p->ne.edit.handle&&value&&api==W_LOCALREALLOC) p->ne.edit.text=0;
    if(h==p->ne.edit.handle&&api==W_LOCALFREE&&!value) p->ne.edit.text=0;
    return value;
}
/* Win16 DROPFILESTRUCT precedes an ANSI list ending in an extra NUL.
   Validate the entire list before writing a caller buffer or freeing it. */
static unsigned drop_call(PC *p,unsigned api,unsigned a) {
    unsigned handle=word(p,a+(api==W_DRAGQUERYPOINT?4:api==W_DRAGQUERYFILE?8:0));
    unsigned size=heap_op(p,W_GLOBALSIZE,handle,0,0);
    unsigned b=ne_map(p,handle,0,size,0);
    if(!b||size<10) return 0;
    unsigned pos=word(p,b),count=0,index=api==W_DRAGQUERYFILE?word(p,a+6):0;
    unsigned start=0,len=0;
    if(pos<8||pos>=size) return 0;
    while(pos<size&&p->ram[b+pos]) {
        unsigned first=pos;
        while(pos<size&&p->ram[b+pos]) pos++;
        if(count++==index) {start=b+first;len=pos-first;}
        pos++;
    }
    if(!count||pos>=size) return 0;
    if(api==W_DRAGFINISH) return heap_op(p,W_GLOBALFREE,handle,0,0);
    if(api==W_DRAGQUERYPOINT) {
        unsigned out=mapped(p,farval(p,a),4,1);
        if(!out) return 0;
        unsigned client=!word(p,b+6);
        move_bytes(p->ram+out,p->ram+b+2,4);
        return client;
    }
    if(index==65535) return count;
    if(!start||!farval(p,a+2)) return len;
    unsigned cap=word(p,a);
    if(!cap) return 0;
    if(len>=cap) len=cap-1;
    unsigned out=mapped(p,farval(p,a+2),len+1,1);
    if(!out) return 0;
    move_bytes(p->ram+out,p->ram+start,len);p->ram[out+len]=0;
    return len;
}
static unsigned find_executable(PC *p,unsigned a) {
    char path[128],name[128];
    int len=checked_string(p,a+8,name,sizeof name);
    if(len<=0) return 2;
    unsigned i=0;
    if(farval(p,a+4)&&name[1]!=':'&&name[0]!='\\'&&name[0]!='/') {
        int dir=checked_string(p,a+4,path,sizeof path);
        if(dir<0) return 3;
        i=dir;
        if(i&&path[i-1]!='\\'&&path[i-1]!='/') path[i++]='\\';
    }
    if(i+len>=sizeof path) return 3;
    memcpy(path+i,name,len+1);
    File file;
    unsigned err=pc_open(p,&file,path);
    if(err) return err;
    close_file(&file);
    if(!executable(path)) return 31;
    return copy_out(p,farval(p,a),path,sizeof path)?33:8;
}
static unsigned resource(NE *n,unsigned type,unsigned id) {
    for(unsigned i=0;i<n->nres;i++)
        if(n->res[i].type==(type|0x8000)&&n->res[i].id==(id|0x8000)) return i+1;
    return 0;
}
static int res_match(PC *p,unsigned id,unsigned value) {
    NE *n=&p->ne;
    if(id&0x8000) return value<0x8000&&id==(value|0x8000);
    if(id>=n->resource_len) return 0;
    unsigned pos=n->resource_names+id,len=p->ram[pos];
    if(len>=n->resource_len-id) return 0;
    unsigned base=mapped(p,value,len+1,0);
    if(!base||p->ram[base+len]) return 0;
    for(unsigned j=0;j<len;j++) if(upper(p->ram[base+j])!=upper(p->ram[pos+1+j])) return 0;
    return 1;
}
static unsigned find_res(PC *p,unsigned type,unsigned value) {
    for(unsigned i=0;i<p->ne.nres;i++)
        if(res_match(p,p->ne.res[i].type,type)&&res_match(p,p->ne.res[i].id,value)) return i+1;
    return 0;
}
static unsigned res_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned h=word(p,a);
    if(api==W_FINDRESOURCE) return find_res(p,farval(p,a),farval(p,a+4));
    if(api==W_LOADSTRING) {
        unsigned id=word(p,a+6),i=resource(n,6,1+id/16);
        if(!i||!h) return 0;
        unsigned b=n->res[i-1].base,end=b+n->res[i-1].size;
        for(unsigned j=0;j<(id&15)&&b<end;j++) b+=1+p->ram[b];
        if(b>=end||b+1+p->ram[b]>end) return 0;
        unsigned count=p->ram[b]<h?p->ram[b]:h-1,d=ptr(p,a+2,count+1,1);
        if(!d) return 0;
        move_bytes(p->ram+d,p->ram+b+1,count);p->ram[d+count]=0;
        return count;
    }
    if(api==W_LOADRESOURCE||api==W_SIZEOFRESOURCE) {
        if(!h||h>n->nres) return 0;
        unsigned i=h-1;
        if(api==W_SIZEOFRESOURCE) return n->res[i].size;
        if(n->res[i].size>65536||!ne_materialize(p,i)) return 0;
        if(!n->res[i].uses) n->res[i].sel=new_selector(n);
        if(!n->res[i].sel||n->res[i].uses==65535) return 0;
        n->res[i].uses++;
        return n->res[i].sel;
    }
    for(unsigned i=0;h&&i<n->nres;i++) if(n->res[i].sel==h) {
        if(api==W_LOCKRESOURCE) return pack(0,h);
        if(!--n->res[i].uses) n->res[i].sel=0;
        return 0;
    }
    return api==W_FREERESOURCE?h:0;
}
/* One private, volatile scratch file. No path can name a host file or
   modify a FAT entry. Charge data to this task only on creation. */
enum { TEMP_CAP=16384, TEMP_HANDLE=14 };
static unsigned temp_name(PC *p,unsigned a) {
    NE *n=&p->ne;
    unsigned unique=word(p,a+4),drive=word(p,a+10)&255;
    if((drive&128)&&(drive&127)!='B') return 0;
    if(!unique&&*n->temp.path) return 0;
    char name[16]="B:\\~";
    unsigned i=4;
    for(;i<7;i++) {
        unsigned b=mapped(p,farval(p,a+6),i-3,0);
        if(!b) return 0;
        unsigned c=p->ram[b+i-4];
        if(!c) break;
        if(c<33||c=='.'||c=='/'||c=='\\'||c==':') return 0;
        name[i]=c;
    }
    unsigned id=unique?unique:(n->temp.sequence%65535u)+1;
    for(int j=12;j>=0;j-=4) name[i++]="0123456789ABCDEF"[(id>>j)&15];
    memcpy(name+i,".TMP",5);
    unsigned out=mapped(p,farval(p,a),i+5,1);
    if(!out) return 0;
    if(!unique) {
        if(!n->temp.base) n->temp.base=pc_reserve_stage(p,TEMP_CAP);
        if(!n->temp.base) return 0;
        memcpy(n->temp.path,name,sizeof name);
        n->temp.sequence=id;n->temp.size=0;
    }
    memcpy(p->ram+out,name,i+5);return id;
}
static unsigned temp_open(NE *n,unsigned mode) {
    if(mode&0x4000) return TEMP_HANDLE;
    if(n->temp.mode||(mode&3)==3) return 65535;
    if(mode&0x200) {*n->temp.path=0;return 1;}
    if(mode&0x1000) {n->temp.size=0;mode=2;}
    n->temp.pos=0;n->temp.mode=(mode&3)+1;return TEMP_HANDLE;
}
static unsigned temp_io(PC *p,unsigned api,unsigned a,unsigned size,int huge) {
    NE *n=&p->ne;
    unsigned pos=n->temp.pos,len=n->temp.size,err=huge||api==W__LLSEEK?~0u:65535;
    if(!n->temp.mode) return err;
    if(api==W__LCLOSE) {n->temp.mode=0;return 0;}
    if(api==W__LLSEEK) {
        unsigned base=size==1?pos:size==2?len:0;
        int32_t delta=(int32_t)farval(p,a+2);
        if(size>2||delta<-(int32_t)base||delta>(int32_t)(TEMP_CAP-base)) return err;
        return n->temp.pos=base+delta;
    }
    int write=api==W__LWRITE||api==W__HWRITE;
    if(n->temp.mode==(write?1:2)) return err;
    if(!write&&size>(pos<len?len-pos:0)) size=pos<len?len-pos:0;
    if(size>TEMP_CAP-pos) return err;
    unsigned b=mapped(p,farval(p,a+(huge?4:2)),size,!write);
    if(size&&!b) return err;
    uint8_t *data=p->ram+n->temp.base;
    if(write) {
        if(pos>len) memset(data+len,0,pos-len);
        if(!size||pos+size>len) n->temp.size=pos+size;
        move_bytes(data+pos,p->ram+b,size);
    } else move_bytes(p->ram+b,data+pos,size);
    n->temp.pos+=size;return size;
}
/* OpenFile shares the DOS handle table. Destructive operations are
   limited to fresh exchange files through pc_create_output. */
static unsigned open_file16(PC *p,unsigned a) {
    unsigned mode=word(p,a),of=mapped(p,farval(p,a+2),136,1);
    if(!of) return 65535;
    char path[128];
    unsigned len=0,err=0,handle=65535;
    if(mode&0x8000) {
        while(len<128&&(path[len]=p->ram[of+8+len])) len++;
    } else {
        unsigned src=farval(p,a+6);
        while(len<128) {
            unsigned b=mapped(p,src,len+1,0);
            if(!b) {err=87;break;}
            if(!(path[len]=p->ram[b+len])) break;
            len++;
        }
    }
    if(err||!len||len==128) err=87;
    else {
        p->ram[of]=136;p->ram[of+1]=0;
        for(unsigned i=0;i<=len;i++) p->ram[of+8+i]=path[i];
        if(mode&0x100) handle=0; /* parse only */
        else if(*p->ne.temp.path&&!compare(path,p->ne.temp.path)) {
            handle=temp_open(&p->ne,mode);
            if(handle==65535) err=5;
        } else if(mode&0x200) err=5;
        else if(mode&0x1000) {
            err=pc_create_output(p,path);
            if(!err) handle=13;
        } else if((mode&3)&&!(mode&0x4000)) err=5;
        else {
            unsigned count=p->ne.handles?p->ne.handles-5:8;
            err=4;
            for(unsigned i=0;i<count&&i<8;i++) if(!p->files[i].vol) {
                err=pc_open(p,p->files+i,path);
                if(!err) {
                    handle=5+i;
                    if(mode&0x4000) close_file(p->files+i);
                }
                break;
            }
        }
    }
    putw16(p,of+2,err);
    return handle;
}
static unsigned file_call(PC *p,unsigned api,unsigned a) {
    if(api==W__LCREAT) {
        char path[64];
        if(word(p,a)||checked_string(p,a+2,path,sizeof path)<1) return 65535;
        if(!compare(path,p->ne.temp.path)) return temp_open(&p->ne,0x1000);
        if(pc_create_output(p,path)) return 65535;
        return 13;
    }
    unsigned capacity=p->out_bitmap?65536:sizeof p->output_file;
    uint8_t *buffer=p->out_bitmap?p->ram+p->bitmap_stage:p->output_file;
    if(api==W__LLSEEK&&word(p,a+6)==13&&p->out_name[0]&&p->out_bitmap) {
        unsigned mode=word(p,a),base=mode==1?p->out_pos:mode==2?p->out_size:0;
        int32_t delta=(int32_t)farval(p,a+2);
        if(mode>2||p->out_size>capacity||delta<-(int32_t)base||delta>(int32_t)(capacity-base)) return ~0u;
        return p->out_pos=base+delta;
    }
    if(api==W__LCLOSE&&word(p,a)==13&&p->out_name[0]) {
        const char *error=p->out_size>capacity?"Write failed":
            p->out_bitmap?save_bitmap(p->vol+p->out_drive,p->out_name,buffer,p->out_size):
            save_text(p->vol+p->out_drive,p->out_name,buffer,p->out_size,0);
        if(p->out_bitmap&&p->ne.arena==p->bitmap_stage+65536) {
            p->ne.arena=p->bitmap_stage;p->bitmap_stage=0;
        }
        p->out_name[0]=0;p->out_bitmap=0;return error?65535:0;
    }
    int huge=api==W__HREAD||api==W__HWRITE;
    unsigned size=huge?farval(p,a):word(p,a);
    if(api!=W__LOPEN&&word(p,a+(api==W__LCLOSE?0:huge?8:6))==TEMP_HANDLE)
        return temp_io(p,api,a,size,huge);
    if(api==W__LWRITE||api==W__HWRITE) {
        if(word(p,a+(huge?8:6))!=13||!p->out_name[0]) return huge?~0u:65535;
        unsigned src=ptr(p,a+(huge?4:2),size,0);
        if(!src||p->out_size>capacity||size>capacity-p->out_pos||
           !fat_room(p->vol+p->out_drive,p->out_pos+size)) {
            p->out_size=capacity+1; /* Close must discard the entire staged file. */
            return huge?~0u:65535;
        }
        if(p->out_pos>p->out_size) memset(buffer+p->out_size,0,p->out_pos-p->out_size);
        move_bytes(buffer+p->out_pos,p->ram+src,size);p->out_pos+=size;
        if(p->out_size<p->out_pos||!size) p->out_size=p->out_pos;
        return size;
    }
    if(api==W__LOPEN) {
        unsigned nhandles=p->ne.handles;
        char path[128];
        if(checked_string(p,a+2,path,sizeof path)<1) return 65535;
        if(!compare(path,p->ne.temp.path)) return temp_open(&p->ne,word(p,a)&3);
        if(word(p,a)&3) return 65535;
        for(unsigned i=0;i<(nhandles? nhandles-5:8);i++) if(!p->files[i].vol)
            return pc_open(p,p->files+i,path)?65535:5+i;
        return 65535;
    }
    unsigned i=word(p,a+(api==W__LCLOSE?0:huge?8:6))-5;
    if(i>=8||!p->files[i].vol) return api==W__LLSEEK||huge?~0u:65535;
    File *f=p->files+i;
    if(api==W__LCLOSE) {close_file(f);return 0;}
    unsigned count=word(p,a);
    if(api==W__LLSEEK) {
        unsigned off=farval(p,a+2)+(count==1?f->pos:count==2?f->item.size:0);
        return count<=2&&seek_file(f,off)?off:~0u;
    }
    if(huge) {
        unsigned b=ptr(p,a+4,size,1);
        return b?(unsigned)read_file(f,p->ram+b,size):~0u;
    }
    unsigned d=ptr(p,a+2,count,1);
    return d?(uint16_t)read_file(f,p->ram+d,count):65535;
}
static const char *const libs[]={"KERNEL","USER","GDI","KEYBOARD","TOOLHELP","COMMDLG","SHELL","MMSYSTEM"};
_Static_assert(sizeof libs/sizeof *libs==sizeof ((NE *)0)->lib_refs/sizeof(uint16_t),"module reference counts");
static unsigned module_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned h=word(p,a);
    char name[64];
    if(api==W_GETMODULEHANDLE||api==W_LOADLIBRARY) {
        if(!farval(p,a)) return n->data;
        if(string(p,a,name,sizeof name)<1) return 0;
        if(!compare(name,n->path)) return n->data;
        int dot=0;
        while(name[dot]&&name[dot]!='.') dot++;
        int ext=name[dot];name[dot]=0;
        for(unsigned i=0;i<sizeof libs/sizeof *libs;i++) if(!compare(name,libs[i])) {
            if(api==W_LOADLIBRARY) n->lib_refs[i]++;
            return 0x200+i;
        }
        name[dot]=ext;
        return ne_leaf(p,name,api==W_LOADLIBRARY);
    }
    if(api==W_GETPROCADDRESS) h=word(p,a+4);
    if(h==n->data&&api==W_GETMODULEUSAGE) return 1;
    if(n->dll.refs&&h==n->dll.sel) {
        NELeaf *dll=&n->dll;
        if(api==W_GETMODULEUSAGE) return dll->refs;
        if(api==W_GETPROCADDRESS) {
            int named=!!word(p,a+2);
            if(named&&string(p,a,name,sizeof name)<1) return 0;
            for(unsigned i=0;i<dll->used;i++) {
                if(named?!compare(name,dll->entry[i].name):word(p,a)==dll->entry[i].ordinal)
                    return pack(dll->entry[i].ip,dll->entry[i].cs);
            }
            return 0;
        }
        if(dll->refs==dll->pinned) return 0;
        if(!--dll->refs) {
            if(n->arena==((dll->base+n->seg[n->nseg-1].size+1)&~1u)) n->arena=dll->base;
            n->seg[--n->nseg]=(NESegment){0};
            *dll=(NELeaf){0};
        }
        return 1;
    }
    unsigned j=h-0x200;
    if(j>=sizeof libs/sizeof *libs) return 0;
    if(api==W_GETMODULEUSAGE) return n->lib_refs[j]+1;
    if(api==W_GETPROCADDRESS) {
        int named=!!word(p,a+2);
        if(named&&string(p,a,name,sizeof name)<1) return 0;
        for(unsigned i=0;i<NE_APIS;i++) {
            const NEImport *e=ne_imports+i;
            if(!compare(libs[j],import_dll(e))&&(named?!compare(name,import_name(e)):word(p,a)==e->ordinal)) {
                ne_bind(&n->imports,i);return pack(i,NE_GATE);
            }
        }
        return 0;
    }
    if(!n->lib_refs[j]) return 0;
    n->lib_refs[j]--;return 1;
}

/* A task-local profile overlay. The supplied boot volume is never edited. */
/* Shared until reboot. Store only copied strings, never guest pointers. */
enum { PROFILE_SLOTS=24 };
static struct {char path[64],section[40],key[40],value[80];} profile[PROFILE_SLOTS];
static unsigned profile_call(PC *p,unsigned api,unsigned a) {
    char path[64]="WIN.INI",section[40],key[40],fallback[80]="";
    int write=api==W_WRITEPROFILESTRING||api==W_WRITEPRIVATEPROFILESTRING;
    int number=api==W_GETPROFILEINT||api==W_GETPRIVATEPROFILEINT;
    if(api>=W_GETPRIVATEPROFILEINT) {
        if(string(p,a,path,sizeof path)<1) return 0;
        a+=4;
    }
    unsigned offset=write?4:number?2:10;
    if(!farval(p,a+offset+4)||string(p,a+offset+4,section,sizeof section)<1) return 0;
    /* Expose the built-in driver through the Win16 profile interface.
       Enumeration results include the final double NUL. */
    int drivers=!compare(path,"SYSTEM.INI")&&!compare(section,"MCI");
    int extensions=!compare(path,"WIN.INI")&&!compare(section,"MCI Extensions");
    const char *item=drivers?"WaveAudio":"wav";
    if(!farval(p,a+offset)) {
        if(write||number||(!drivers&&!extensions)) return 0;
        unsigned cap=word(p,a);
        if(cap<2) return 0;
        unsigned dest=mapped(p,farval(p,a+2),cap,1);
        if(!dest) return 0;
        unsigned len=0;
        while(item[len]&&len+2<cap) {p->ram[dest+len]=item[len];len++;}
        p->ram[dest+len]=p->ram[dest+len+1]=0;
        return len+!item[len];
    }
    if(string(p,a+offset,key,sizeof key)<1) return 0;
    if(!number&&!write&&(drivers||extensions)&&!compare(item,key))
        return copy_out(p,farval(p,a+2),drivers?"MCIWAVE.DRV":"WaveAudio",word(p,a));
    int slot=-1,unused=-1;
    for(int i=0;i<PROFILE_SLOTS;i++) {
        if(!profile[i].key[0]) unused=i;
        else if(!compare(path,profile[i].path)&&!compare(section,profile[i].section)&&
                !compare(key,profile[i].key)) {slot=i;break;}
    }
    if(write) {
        if(!farval(p,a)) {if(slot>=0) profile[slot].key[0]=0;return 1;}
        if(slot<0) slot=unused;
        if(slot<0||string(p,a,fallback,sizeof fallback)<0) return 0;
        for(int j=0;(profile[slot].value[j]=fallback[j])!=0;j++) {}
        for(int j=0;(profile[slot].key[j]=key[j])!=0;j++) {}
        for(int j=0;(profile[slot].section[j]=section[j])!=0;j++) {}
        for(int j=0;(profile[slot].path[j]=path[j])!=0;j++) {}
        return 1;
    }
    if(number) {
        if(slot<0) return word(p,a);
        char *s=profile[slot].value;
        int neg=*s=='-';
        unsigned value=0;
        if(neg) s++;
        while(*s>='0'&&*s<='9') value=value*10+(*s++-'0');
        return (uint16_t)(neg?-value:value);
    }
    if(slot<0&&farval(p,a+6)&&string(p,a+6,fallback,sizeof fallback)<0) return 0;
    return copy_out(p,farval(p,a+2),slot<0?fallback:profile[slot].value,word(p,a));
}

/* Aliases track a live descriptor, never a captured machine pointer.
   Preserve the source's access rights and prevent writable code aliases. */
static unsigned selector_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned arg=word(p,a);
    if(api==W_ALLOCSELECTOR||api==W_ALLOCSELECTORARRAY||api==W_ALLOCCSTODSALIAS) {
        unsigned count=api==W_ALLOCSELECTORARRAY?arg:1,src=api==W_ALLOCSELECTORARRAY?0:arg;
        if(!count||count>16||n->next_sel+8*count>=0xfff0) return 0;
        unsigned slots[16],free=0,limit=65535;
        if(src&&!ne_map(p,src,0,1,0)) return 0;
        for(unsigned i=0;i<16;i++) {
            if(!n->alias[i].id) slots[free++]=i;
            if(src&&n->alias[i].id==src) {limit=n->alias[i].limit;src=n->alias[i].source;}
        }
        if(free<count) return 0;
        unsigned first=n->next_sel;
        for(unsigned i=0;i<count;i++) {
            unsigned j=slots[i];
            n->alias[j].id=new_selector(n);n->alias[j].source=src;n->alias[j].limit=limit;
        }
        return first;
    }
    unsigned id=api==W_FREESELECTOR?arg:word(p,a+4);
    for(unsigned i=0;id&&i<16;i++) if(n->alias[i].id==id) {
        if(api==W_FREESELECTOR) {n->alias[i].id=0;return 0;}
        if(api==W_SETSELECTORLIMIT) {
            if(word(p,a+2)) return 1;
            n->alias[i].limit=arg;return 0;
        }
        unsigned base=farval(p,a);
        for(unsigned j=0;j<n->nseg;j++) if(base==n->seg[j].base) {
            n->alias[i].source=n->seg[j].sel;return id;
        }
        for(unsigned j=0;j<NE_GLOBALS;j++) if(n->global[j].sel&&base==n->global[j].base) {
            n->alias[i].source=n->global[j].sel;return id;
        }
        return 0;
    }
    return api==W_FREESELECTOR?id:api==W_SETSELECTORLIMIT;
}

static unsigned readable_span(PC *p,unsigned ref) {
    unsigned len=0;
    for(unsigned bit=65536;bit;bit>>=1) if(mapped(p,ref,len+bit,0)) len+=bit;
    return len;
}
