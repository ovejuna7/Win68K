#include "pc.h"
#include <stddef.h>
extern void *memset(void *,int,size_t);

int executable(const char *s) {
    const char *ext=s;
    while(*s) { if(*s=='.') ext=s; s++; }
    return !compare(ext,".COM") || !compare(ext,".EXE");
}

/* Separate iterator, so launching never changes the desktop selection. */
int pc_open(PC *p,File *f,const char *path) {
    int drive=p->drive;
    unsigned dir=p->folder;
    if(*path && path[1]==':') { drive=upper(*path)-'A'; path+=2; dir=0; }
    if(drive<0||drive>3) return 15;
    if(*path=='\\'||*path=='/') { dir=0; path++; }
    Volume *v=p->vol+drive;
    if(!v->format&&!mount(v,drive)) return 15;
    Entry entries[MAX_FILES];
    for(int depth=0;depth<=MAX_DEPTH;depth++) {
        char name[32];
        int n=0;
        while(*path && *path!='\\' && *path!='/') {
            if(n==31) return 3;
            name[n++]=*path++;
        }
        name[n]=0;
        int count=list(v,dir,entries),i=0;
        while(i<count&&compare(entries[i].name,name)) i++;
        if(i>=count) return *path?3:2;
        if(!*path) {
            if(!open_file(f,v,entries+i,0)) return 5;
            if(!p->psp) { p->drive=drive; p->folder=dir; }
            return 0;
        }
        if(!entries[i].folder) return 3;
        dir=entries[i].id; path++;
    }
    return 3;
}
/* Only the primary 384 KiB arena may lend its tail to another task.
   Keep every scratch allocator on the same side of the live end guard. */
int pc_compact(PC *p,int compact) {
    NE *n=&p->ne;
    if(!n->active||n->workspace!=p->ram||n->workspace_size!=p->capacity||
       (p->capacity!=RAM&&p->capacity!=COMPACT_RAM)) return 0;
    if(compact) {
        if(n->arena>COMPACT_RAM) return 0;
        for(unsigned i=0;i<NE_GLOBALS;i++) {
            NEBlock *b=n->global+i;
            if(b->handle&&(b->base>COMPACT_RAM||b->size>COMPACT_RAM-b->base)) return 0;
        }
    } else if(p->capacity==COMPACT_RAM) {
        if(p->peer) return 0;
        memset(p->ram+COMPACT_RAM,0,RAM-COMPACT_RAM);
    }
    n->workspace_size=p->capacity=compact?COMPACT_RAM:RAM;
    return 1;
}
/* A previous instance is an opaque peer handle, never a selector in
   the caller. The two resident PCs may use identical selector numbers. */
void pc_pair(PC *p,PC *first) {
    if(!first||p==first||p->peer||first->peer||p->stop||first->stop||
       !first->ne.active||!p->ne.active) return;
    p->peer=first;first->peer=p;
    p->ne.tasks=first->ne.tasks=2;
    if(p->image_volume&&p->image_volume==first->image_volume&&p->image_id==first->image_id&&
       p->image_size==first->image_size&&!compare(p->ne.path,first->ne.path))
    {
        p->previous=0xf000+first->ne.task;
        ne_share_hooks(first,p);
    }
}
void pc_close(PC *p) {
    ne_shell_window(p,0);
    p->ne.journal.record=p->ne.journal.play=p->ne.journal.active=p->ne.journal.message=0;
    p->ne.filter_hook[0]=p->ne.filter_hook[1]=0;
    p->ne.keyboard_hook[0]=p->ne.keyboard_hook[1]=0;
    if(p->peer) {
        PC *other=p->peer;
        other->peer=p->peer=0;other->previous=p->previous=0;
        other->ne.tasks=p->ne.tasks=1;
    }
    for(int i=0;i<8;i++) close_file(p->files+i);
    close_file(&p->media);
    if(p->wave.playing&&p->wave.stop) p->wave.stop();
    p->wave.playing=0;
}
static unsigned le(const uint8_t *b) { return b[0]+256u*b[1]; }
static int load_image(PC *p,File *f,unsigned seg) {
    unsigned size=f->item.size,base=seg*16,start=base+256,load=seg+16;
    uint8_t h[64];
    if(seg<0x100 || seg>(p->capacity-65536)/16 || !size) return 8;
    int got=read_file(f,h,sizeof h);
    if(got<1) return 11;
    p->s[CS]=p->s[SS]=seg; p->ip=256;p->r[SP]=65534;
    p->end=p->capacity/16;
    if(got<2 || (le(h)!=0x5a4d && le(h)!=0x4d5a)) {
        const char *ext=f->item.name;
        while(*ext&&*ext!='.') ext++;
        if(!compare(ext,".EXE")||size>0xff00||!seek_file(f,0)) return 11;
        return read_file(f,p->ram+start,size)==(int)size?0:11;
    }
    if(got<28||!le(h+4)||le(h+2)>511||le(h+26)) return 11;
    unsigned bytes=le(h+4)*512u-(le(h+2)?512-le(h+2):0);
    unsigned header=le(h+8)*16,rel=le(h+24),count=le(h+6);
    if(header<28||bytes>size||header>=bytes||(count&&(rel<28||rel+4*count>header))) return 11;
    if(got==64) {
        uint8_t sig[2];
        unsigned off=le(h+60)+65536u*le(h+62);
        if(off>=28&&off<=size-2&&seek_file(f,off)&&read_file(f,sig,2)==2) {
            unsigned id=le(sig);
            if(id==0x454e) {p->ne.psp_base=base;return ne_load(p,f,off);}
            if(id==0x454c||id==0x584c||id==0x4550) return 11;
        }
    }
    unsigned image=bytes-header,paras=(image+15)/16;
    unsigned min=le(h+10),max=le(h+12);
    if(min>max || load+paras+min>p->capacity/16) return 8;
    if(load+paras+max<p->end) p->end=load+paras+max;
    unsigned ss=le(h+14),sp=le(h+16),cs=le(h+22),ip=le(h+20);
    unsigned stack=ss*16+(sp?sp:65536);
    if(cs*16+ip>=image||stack>(p->end-load)*16||(sp&&sp<2)) return 11;
    if(!seek_file(f,header)||read_file(f,p->ram+start,image)!=(int)image) return 11;
    if(!seek_file(f,rel)) return 11;
    for(unsigned i=0;i<count;i++) {
        uint8_t item[4];
        if(read_file(f,item,4)!=4) return 11;
        unsigned target=le(item)+16*le(item+2);
        if(target+2>image) return 11;
        putw16(p,start+target,word(p,start+target)+load);
    }
    p->s[CS]=cs+load;p->ip=ip;
    p->s[SS]=ss+load;p->r[SP]=sp;
    return 0;
}
int pc_load(PC *p,uint8_t *memory,unsigned capacity,Volume *v,int drive,unsigned dir,const char *name,const char *args,unsigned seg) {
    memset(p,0,sizeof *p);
    if(!memory||(capacity!=RAM&&capacity!=FULL_RAM&&capacity!=COMPACT_RAM)) {
        fault(p,LOAD_ERROR,8);return 0;
    }
    p->ram=memory;p->capacity=capacity;
    memset(memory,0,capacity);
    p->vol=v;p->drive=drive;p->folder=dir;
    File file;
    int error=pc_open(p,&file,name);
    if(!error) { error=load_image(p,&file,seg); close_file(&file); }
    if(error) {fault(p,LOAD_ERROR,error);return 0;}
    unsigned base=seg*16;
    p->psp=seg;p->show=1;
    if(!p->ne.active) p->s[DS]=p->s[ES]=seg;
    p->flags=0x202; p->dta=base+128;
    putw16(p,base,0x20cd);putw16(p,base+2,p->end);
    putw16(p,base+0x2c,seg-8);
    wr(p,base-126,1);
    for(int i=0;i<100&&name[i];i++) wr(p,base-124+i,name[i]);
    unsigned n=0;
    if(*args&&!p->ne.active) wr(p,base+129+n++,' ');
    while(*args&&n<126) wr(p,base+129+n++,*args++);
    wr(p,base+128,n);wr(p,base+129+n,p->ne.active?0:13);
    putw16(p,0x413,p->capacity/1024);
    putw16(p,0x41a,0x1e);putw16(p,0x41c,0x1e);
    if(p->ne.active) {p->mouse_on=1;return 1;}
    pc_mode(p,3);p->dirty_all=p->pending=p->dirty[0]=0;
    p->xmax=639;p->ymax=199;
    p->block[0]=seg;p->length[0]=p->end-seg;
    return 1;
}
static void output(PC *p,unsigned c) {
    if(p->used<sizeof(p->output)-1) p->output[p->used++]=c;
}
static int alloc_mem(PC *p,unsigned fn) {
    unsigned size=p->r[BX],best=0,pos=p->psp;
    int free_slot=-1;
    for(int i=1;i<16;i++) if(!p->block[i]) free_slot=i;
    for(int i=0;i<16;i++) if(p->block[i]) {
        unsigned from=p->block[i],limit=p->capacity/16;
        for(int j=0;j<16;j++) if(p->block[j]>from&&p->block[j]<limit) limit=p->block[j];
        if(fn==0x48) {
            unsigned gap=limit-from-p->length[i];
            if(gap>best) { best=gap;pos=limit-gap; }
        } else if(from==p->s[ES]) {
            if(fn==0x49) {
                if(!i) return 9;
                p->block[i]=0;return 0;
            }
            if(!size||size>limit-from) {p->r[BX]=limit-from;return 8;}
            p->length[i]=size;
            if(!i) putw16(p,from*16+2,from+size);
            return 0;
        }
    }
    if(fn!=0x48) return 9;
    if(!size||size>best||free_slot<0) { p->r[BX]=free_slot<0?0:best;return 8; }
    p->block[free_slot]=pos;p->length[free_slot]=size;p->r[AX]=pos;
    return 0;
}
/* Restrict guest file creation to a fresh root TXT on the RAM scratch
   disk. Until explicit close, no directory entry or cluster is changed. */
int pc_create_output(PC *p,const char *s) {
    return pc_check_output(p,s,0,1);
}
unsigned pc_reserve_stage(PC *p,unsigned size) {
    unsigned start=p->ne.arena,end;
    if(!start||!arena_end(start,size,1,p->capacity,&end)) return 0;
    for(unsigned j=0;j<NE_GLOBALS;j++)
        if(p->ne.global[j].handle&&p->ne.global[j].base<end) return 0;
    p->ne.arena=end;return start;
}
int pc_check_output(PC *p,const char *s,unsigned size,int create) {
    int d=p->drive;
    if(s[0]&&s[1]==':') {d=upper(s[0])-'A';s+=2;}
    if(!ram_mode()||d!=EXCHANGE||p->out_name[0]) return 5;
    if(*s=='\\') s++;
    unsigned i=0;
    while(i<8&&((upper(s[i])>='A'&&upper(s[i])<='Z')||
        (s[i]>='0'&&s[i]<='9')||s[i]=='_')) i++;
    int bitmap=p->ne.active&&!compare(s+i,".BMP");
    if(!i||(!bitmap&&compare(s+i,".TXT"))||!mount(p->vol+d,d)) return 5;
    File f;
    char path[16]="B:\\";
    for(unsigned j=0;j<i+5;j++) path[3+j]=s[j];
    int error=pc_open(p,&f,path);
    if(!error) close_file(&f);
    if(error!=2||!p->vol[d].writable) return 5;
    if(!fat_room(p->vol+d,size)) return 112;
    if(!create) return 0;
    if(bitmap&&!p->bitmap_stage) {
        /* One reusable write buffer per graphics task. Not mapped to a
           guest selector. Only charged when a BMP is actually created. */
        p->bitmap_stage=pc_reserve_stage(p,65536);
        if(!p->bitmap_stage) return 8;
    }
    p->out_pos=0;
    for(unsigned j=0;j<i+5;j++) p->out_name[j]=upper(s[j]);
    p->out_drive=d;p->out_size=0;p->out_bitmap=bitmap;p->r[AX]=13;
    return 0;
}
static int matches(const char *pat,const char *name) {
    while(*pat) {
        char c=upper(*pat++);
        if(c=='*') {
            if(!*pat) return 1;
            while(*name&&*name!='.') name++;
            if(!*name&&!compare(pat,".*")) return 1;
        } else if(!*name||(c!='?'&&c!=upper(*name))) return 0;
        else name++;
    }
    return !*name;
}
static int search(PC *p,const char *start) {
    if(start) {
        unsigned d=p->drive,dir=p->folder;
        if(start[0]&&start[1]==':') {d=upper(*start)-'A';dir=0;start+=2;}
        if(*start=='\\') {dir=0;start++;}
        if(d>3||(!p->vol[d].format&&!mount(p->vol+d,d))) return 15;
        int n=0;
        while(*start&&n<13) p->pattern[n++]=*start++;
        if(*start||!n) return 3;
        p->pattern[n]=0;p->find_index=0;p->find_dir=dir;p->find_drive=d;
    }
    if(!*p->pattern||p->dta>p->capacity-43) return 18;
    Entry items[MAX_FILES];
    int count=list(p->vol+p->find_drive,p->find_dir,items);
    while(count>0&&p->find_index<(unsigned)count) {
        Entry *e=items+p->find_index++;
        if(e->folder||!matches(p->pattern,e->name)) continue;
        unsigned a=p->dta;
        wr(p,a+21,32);putw16(p,a+22,e->time);putw16(p,a+24,e->date);
        putw16(p,a+26,e->size);putw16(p,a+28,e->size>>16);
        for(int i=0;i<13;i++) wr(p,a+30+i,i==12?0:e->name[i]);
        return 0;
    }
    return 18;
}
static int service(PC *p,unsigned fn) {
    uint16_t *r=p->r;
    unsigned sub=lo(r[AX]),a=linear(p->s[DS],r[DX]),n=r[CX],h=r[BX];
    File *f=h>=5&&h<13&&p->files[h-5].vol?p->files+h-5:0;
    if(fn==0x3c||fn==0x4e) {
        unsigned i=0;
        while(i<128&&a+i<p->capacity&&p->ram[a+i]) i++;
        if(i==128||a+i>=p->capacity) return 3;
        const char *path=(const char *)p->ram+a;
        return fn==0x3c?pc_create_output(p,path):search(p,path);
    }
    switch(fn) {
    case 0x4f:return search(p,0);
    case 0:case 0x4c:p->code=fn?sub:0;p->stop=DONE;break;
    case 1:case 6:case 7:case 8:case 0x0b:{
        if(fn==6&&lo(r[DX])!=0xff) {output(p,lo(r[DX]));setlo(r,r[DX]);break;}
        if(fn==0x0b) {setlo(r,p->head==p->tail?0:255);break;}
        if(fn==6&&p->head==p->tail) {p->flags|=ZF;setlo(r,0);break;}
        unsigned saved=r[AX];
        r[AX]=0;bios(p,0x16);
        if(p->waiting) r[AX]=saved;
        else {
            r[AX]=(saved&0xff00)|lo(r[AX]);
            if(fn==1) output(p,lo(r[AX]));
        }
        break;
    }
    case 2:output(p,lo(r[DX]));setlo(r,r[DX]);break;
    case 9:
        for(unsigned i=0;i<65536&&!p->stop;i++) {
            unsigned c=rd(p,a+i);
            if(c=='$') { setlo(r,c);return 0; }
            output(p,c);
        }
        return 13;
    case 0xe:
        if(lo(r[DX])<4) { p->drive=lo(r[DX]);p->folder=0; }
        setlo(r,4);break;
    case 0x19:setlo(r,p->drive);break;
    case 0x1a:p->dta=a;break;
    case 0x25:putw16(p,4*sub,r[DX]);putw16(p,4*sub+2,p->s[DS]);break;
    case 0x2a:{
        /* Deterministic epoch, 1 January 1992 (Wednesday), until RTC sync.
           A 32-bit millisecond counter spans fewer than 50 days. */
        unsigned day=(p->ne.active?p->ne.time:p->ticks*55u)/86400000u;
        r[CX]=1992;r[DX]=day<31?0x101+day:0x201+day-31;
        setlo(r,(3+day)%7);break;
    }
    case 0x2c:{
        unsigned ms=p->ne.active?p->ne.time:p->ticks*55u,sec=ms/1000;
        if(p->ne.active) {p->ne.time_reads++;p->ne.last_time=ms;}
        r[CX]=((sec/3600%24)<<8)|(sec/60%60);
        r[DX]=((sec%60)<<8)|(ms/10%100);break;
    }
    case 0x2f:p->s[ES]=p->dta>>4;r[BX]=p->dta&15;break;
    case 0x30:r[AX]=5;r[BX]=0xff00;r[CX]=0;break;
    case 0x35:r[BX]=word(p,4*sub);p->s[ES]=word(p,4*sub+2);break;
    case 0x41:return 5;
    case 0x3d:{
        if(sub&3) return 5;
        if(a>=p->capacity) return 5;
        unsigned i=0;
        while(i<128&&a+i<p->capacity&&p->ram[a+i]) i++;
        if(i==128||a+i==p->capacity) return 3;
        for(i=0;i<8;i++) if(!p->files[i].vol) {
            r[AX]=i+5;
            return pc_open(p,p->files+i,(char *)p->ram+a);
        }
        return 4;
    }
    case 0x3e:
        if(h==13&&p->out_name[0]) {
            if(p->ne.active) return 5;
            const char *err=save_text(p->vol+p->out_drive,p->out_name,p->out_buf,p->out_size,0);
            p->out_name[0]=0;
            return err?5:0;
        }
        if(!f) return 6;
        close_file(f);break;
    case 0x3f:{
        if(!f) return 6;
        uint8_t *dest=guest_buffer(p->ram,p->capacity,a,n,G_WRITE);
        if(!dest||n+r[DX]>65536) return 5;
        int count=read_file(f,dest,n);
        if(count<0) return 30;
        r[AX]=count;break;
    }
    case 0x40:
        if(h==13&&p->out_name[0]) {
            if(p->ne.active||n>sizeof p->out_buf-p->out_size||a>p->capacity-n||n+r[DX]>65536) return 5;
            for(unsigned i=0;i<n;i++) p->out_buf[p->out_size++]=p->ram[a+i];
            r[AX]=n;break;
        }
        if(h!=1&&h!=2) return f?5:6;
        if(a>p->capacity-n||n+r[DX]>65536) return 5;
        for(unsigned i=0;i<n;i++) output(p,p->ram[a+i]);
        r[AX]=n;break;
    case 0x42:{
        if(!f) return 6;
        if(sub>2) return 1;
        unsigned off=(n<<16)|r[DX],base=sub==0?0:sub==1?f->pos:f->item.size;
        if((int32_t)off<0 && 0u-off>base) return 25;
        if(!seek_file(f,base+off)) return 25;
        r[AX]=f->pos;r[DX]=f->pos>>16;break;
    }
    case 0x44:if(sub) return 1;if(h>4&&!f) return 6;r[DX]=h<5?0x80d3:0;break;
    case 0x47:if(p->folder||r[DX]>4) return 3;wr(p,linear(p->s[DS],r[SI]),0);break;
    case 0x48:case 0x49:case 0x4a:return alloc_mem(p,fn);
    case 0x51:case 0x62:r[BX]=p->psp;break;
    default:return 1;
    }
    return 0;
}
void pc_int(PC *p,unsigned num) {
    if(num==0x20) p->stop=DONE;
    else if(num==0x21) {
        int error=service(p,hi(p->r[AX]));
        p->flags&=~CF;
        if(error) { p->flags|=CF;p->r[AX]=error; }
    } else if(!bios(p,num)) fault(p,BAD_INT,(num<<8)|hi(p->r[AX]));
}
