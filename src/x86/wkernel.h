/* Native services behind the checked Pascal bridge. Offsets in local[]
   are DGROUP-relative so moving DGROUP does not invalidate a handle. */
#include <stddef.h>
extern void *memset(void *,int,size_t);
static unsigned farval(PC *p,unsigned a) {return word(p,a)+65536u*word(p,a+2);}
static unsigned pack(unsigned lo16,unsigned hi16) {return (uint16_t)lo16+(hi16<<16);}
static unsigned mapped(PC *p,unsigned farptr,unsigned len,int write) {
    return ne_map(p,farptr>>16,(uint16_t)farptr,len,write);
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
    NEBlock *blocks=local?n->local:n->global;
    unsigned first=local?n->top:n->arena,limit=local?n->top+n->heap:p->capacity,best=0;
    while(first<limit) {
        unsigned end=limit,next=limit;
        for(NEBlock *b=blocks;b<blocks+NE_BLOCKS;b++) {
            if(b==skip||!b->handle||b->base<first||b->base>=end) continue;
            end=b->base;next=b->base+b->size;
        }
        if(size&&end-first>=size) return first;
        if(end-first>best) best=end-first;
        first=next;
    }
    return size?0:best;
}
static unsigned heap_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    int local=api<=W_LOCALCOMPACT;
    NEBlock *blocks=local?n->local:n->global,*b=0;
    unsigned h=word(p,a),size=0,flags=0;
    int alloc=api==W_LOCALALLOC||api==W_GLOBALALLOC;
    int resize=api==W_LOCALREALLOC||api==W_GLOBALREALLOC;
    if(api==W_LOCALCOMPACT||api==W_GLOBALCOMPACT) return hole(p,local,0,0);
    if(resize) h=word(p,a+(local?4:6));
    for(unsigned i=0;i<NE_BLOCKS;i++) {
        NEBlock *x=blocks+i;
        if(alloc?!x->handle:(h&&x->handle&&(x->handle==h||
           (api==W_LOCALHANDLE&&x->base==h)||(!local&&x->sel==h)))) {b=x;break;}
    }
    if(!b) {
        if(api==W_GLOBALHANDLE||api==W_GLOBALHANDLENORIP)
            for(unsigned i=0;i<n->nseg;i++) if(n->seg[i].sel==h) return pack(h,h);
        return api==W_LOCALFREE||api==W_GLOBALFREE?h:0;
    }
    if(alloc||resize) {
        size=local?word(p,a+2*resize):farval(p,a+2*resize);
        flags=word(p,a+(resize?0:local?2:4));
        if(!size||size>65536||b->locks) return 0;
        size=(size+1)&~1u;
        unsigned pos=hole(p,local,size,b);
        if(!pos) return 0;
        unsigned base=local?ne_map(p,n->data,0,n->top+n->heap,1):0;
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
        if(b->locks==255) return 0;
        if((b->flags&2)||api==W_GLOBALPAGELOCK) b->locks++;
        if(api==W_GLOBALPAGELOCK) return b->locks;
        return local?b->base:pack(0,b->sel);
    case W_LOCALUNLOCK:case W_GLOBALUNLOCK:case W_GLOBALUNWIRE:case W_GLOBALUNFIX:case W_GLOBALPAGEUNLOCK:
        if(b->locks) b->locks--;
        return b->locks;
    case W_LOCALSIZE:case W_GLOBALSIZE:return b->size;
    case W_LOCALFLAGS:case W_GLOBALFLAGS:return b->locks|(b->flags&0xf00);
    case W_LOCALHANDLE:return b->handle;
    default:return pack(b->handle,b->sel);
    }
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
static unsigned file_call(PC *p,unsigned api,unsigned a) {
    if(api==W__LCREAT) {
        char path[64];
        if(word(p,a)||string(p,a+2,path,sizeof path)<1||pc_create_output(p,path)) return 65535;
        return 13;
    }
    if(api==W__LCLOSE&&word(p,a)==13&&p->out_name[0]) {
        const char *error=save_text(p->vol+p->out_drive,p->out_name,p->output_file,p->out_size,0);
        p->out_name[0]=0;return error?65535:0;
    }
    int huge=api==W__HREAD||api==W__HWRITE;
    unsigned size=huge?farval(p,a):word(p,a);
    if(api==W__LWRITE||api==W__HWRITE) {
        if(word(p,a+(huge?8:6))!=13||!p->out_name[0]||size>sizeof p->output_file-p->out_size) return huge?~0u:65535;
        unsigned src=ptr(p,a+(huge?4:2),size,0);
        if(!src) return huge?~0u:65535;
        move_bytes(p->output_file+p->out_size,p->ram+src,size);p->out_size+=size;
        return size;
    }
    if(api==W__LOPEN) {
        unsigned nhandles=p->ne.handles;
        char path[128];
        if((word(p,a)&3)||string(p,a+2,path,sizeof path)<1) return 65535;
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
static const char *const libs[]={"KERNEL","USER","GDI","KEYBOARD","TOOLHELP"};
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
        for(unsigned i=0;i<5;i++) if(!compare(name,libs[i])) {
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
                    return pack(dll->entry[i].ip,dll->sel);
            }
            return 0;
        }
        if(dll->refs==dll->pinned) return 0;
        if(!--dll->refs) {
            n->arena=dll->base;
            n->seg[--n->nseg]=(NESegment){0};
            *dll=(NELeaf){0};
        }
        return 1;
    }
    unsigned j=h-0x200;
    if(j>=5) return 0;
    if(api==W_GETMODULEUSAGE) return n->lib_refs[j]+1;
    if(api==W_GETPROCADDRESS) {
        int named=!!word(p,a+2);
        if(named&&string(p,a,name,sizeof name)<1) return 0;
        for(unsigned i=0;i<NE_APIS;i++) {
            const NEImport *e=ne_imports+i;
            if(!compare(libs[j],e->dll)&&(named?!compare(name,e->name):word(p,a)==e->ordinal)) {
                ne_bind(&n->imports,i);return pack(i,NE_GATE);
            }
        }
        return 0;
    }
    if(!n->lib_refs[j]) return 0;
    n->lib_refs[j]--;return 1;
}

/* A task-local profile overlay. The supplied boot volume is never edited. */
static unsigned profile_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    char path[64]="WIN.INI",section[40],key[40],fallback[80]="";
    int write=api==W_WRITEPROFILESTRING||api==W_WRITEPRIVATEPROFILESTRING;
    int number=api==W_GETPROFILEINT||api==W_GETPRIVATEPROFILEINT;
    if(api>=W_GETPRIVATEPROFILEINT) {
        if(string(p,a,path,sizeof path)<1) return 0;
        a+=4;
    }
    unsigned offset=write?4:number?2:10;
    if(!farval(p,a+offset)||!farval(p,a+offset+4)||
       string(p,a+offset,key,sizeof key)<1||string(p,a+offset+4,section,sizeof section)<1) return 0;
    int slot=-1,unused=-1;
    for(int i=0;i<8;i++) {
        if(!n->profile[i].key[0]) unused=i;
        else if(!compare(path,n->profile[i].path)&&!compare(section,n->profile[i].section)&&
                !compare(key,n->profile[i].key)) {slot=i;break;}
    }
    if(write) {
        if(!farval(p,a)) {if(slot>=0) n->profile[slot].key[0]=0;return 1;}
        if(slot<0) slot=unused;
        if(slot<0||string(p,a,n->profile[slot].value,sizeof fallback)<0) return 0;
        for(int j=0;(n->profile[slot].key[j]=key[j])!=0;j++) {}
        for(int j=0;(n->profile[slot].section[j]=section[j])!=0;j++) {}
        for(int j=0;(n->profile[slot].path[j]=path[j])!=0;j++) {}
        return 1;
    }
    if(number) {
        if(slot<0) return word(p,a);
        char *s=n->profile[slot].value;
        int neg=*s=='-';
        unsigned value=0;
        if(neg) s++;
        while(*s>='0'&&*s<='9') value=value*10+(*s++-'0');
        return (uint16_t)(neg?-value:value);
    }
    if(slot<0&&farval(p,a+6)&&string(p,a+6,fallback,sizeof fallback)<0) return 0;
    return copy_out(p,farval(p,a+2),slot<0?fallback:n->profile[slot].value,word(p,a));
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
        for(unsigned j=0;j<NE_BLOCKS;j++) if(n->global[j].sel&&base==n->global[j].base) {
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
