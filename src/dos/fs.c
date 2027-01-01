/* DOS/68K. All on-disk fields decoded bytewise, including FAT12 pairs. */
#include "fs.h"
#include "../core/se30_layout.h"
static unsigned le(const uint8_t *b) { return b[0]+256u*b[1]; }
static unsigned be(const uint8_t *b) { return b[1]+256u*b[0]; }
static uint32_t big(const uint8_t *b) { return (be(b)<<16)|be(b+2); }
static void little(uint8_t *b,unsigned v) { b[0]=v; b[1]=v>>8; }
static void network(uint8_t *b,unsigned v) {
    b[0]=v>>24; b[1]=v>>16; b[2]=v>>8; b[3]=v;
}
static void bytes(uint8_t *d,const uint8_t *s,unsigned n) { while(n--) *d++=*s++; }
char upper(char c) { return c>='a'&&c<='z'?c-32:c; }
int compare(const char *a,const char *b) {
    while(*a && upper(*a)==upper(*b)) { a++; b++; }
    return upper(*a)-upper(*b);
}
/* The desktop floppy stores a sorted list of populated sectors followed by
   their contents. Read the original system partition directly from A:.
   The running C: can have different settings and newly created files. */
enum { BOOT_START=SE30_SYSTEM, BOOT_LENGTH=SE30_HFS-SE30_SYSTEM, BOOT_SLOTS=SE30_SLOTS };
static uint16_t boot_map[BOOT_SLOTS];
static unsigned boot_count;
static int boot_sector(unsigned block,uint8_t *data) {
    unsigned low=0,high=boot_count;
    while(low<high) {
        unsigned i=(low+high)/2;
        if(boot_map[i]<block) low=i+1;
        else high=i;
    }
    if(low<boot_count && boot_map[low]==block)
        return !disk_io(0,SE30_BODY+low,data,0);
    for(int i=0;i<512;i++) data[i]=0;
    return 1;
}
static int boot_volume(Volume *v,uint8_t *b) {
    if(disk_io(0,SE30_MAP,b,0)||big(b)!=0x57365231) return 0; /* W6R1 */
    unsigned count=big(b+4);
    if(!count||count>BOOT_SLOTS) return 0;
    for(unsigned i=0;i<count;i++) {
        unsigned offset=12+2*i;
        if(!(offset%512) && disk_io(0,SE30_MAP+offset/512,b,0)) return 0;
        unsigned block=be(b+offset%512);
        if(block>=SE30_SECTORS || (i&&block<=boot_map[i-1])) return 0;
        boot_map[i]=block;
    }
    boot_count=count;
    v->start=BOOT_START; v->length=BOOT_LENGTH;
    return boot_sector(BOOT_START,b) && le(b+19)==BOOT_LENGTH &&
           big(b+3)==0x57494e36 && big(b+7)==0x384b2020;
}
static int sector(Volume *v,unsigned n,uint8_t *data,int write) {
    if(v->drive==FLOPPY && v->start==BOOT_START)
        return !write && n<v->length && boot_sector(v->start+n,data);
    return n<v->length && (!write || v->writable) &&
           !disk_io(v->drive!=FLOPPY,v->start+n,data,write);
}
/* Original HFS inline extents. Do not silently truncate an overflow fork. */
static int extent(Volume *v,const uint8_t *p,unsigned n,uint8_t *data) {
    for(int i=0;i<3;i++,p+=4) {
        unsigned span=be(p+2)*v->unit;
        if(n<span) return sector(v,v->base+be(p)*v->unit+n,data,0);
        n-=span;
    }
    return 0;
}
int mount(Volume *v,int drive) {
    uint8_t b[512];
    v->drive=drive; v->format=0; v->writable=0;
    v->start=0; v->length=2880;
    if(drive!=FLOPPY) {
        if(disk_io(1,0,b,0)||be(b)!=0x4552||be(b+2)!=512) return 0;
        unsigned total=big(b+4);
        for(int i=1;;i++) {
            if(i>63||disk_io(1,i,b,0)||be(b)!=0x504d) return 0;
            b[80]=0;
            const char *type=drive==MAC?"Apple_HFS":drive==EXCHANGE?"DOS_FAT_12":"DOS_FAT_16";
            if(!compare((char *)b+48,type)) break;
            if((unsigned)i>=big(b+4)) return 0;
        }
        v->start=big(b+8); v->length=big(b+12);
        if(v->start>=total || v->length>total-v->start || total>0x200000) return 0;
    }
    if(drive==MAC) {
        if(!sector(v,2,b,0)||be(b)!=0x4244 || big(b+20)%512) return 0;
        v->unit=big(b+20)/512; v->base=be(b+28);
        bytes(v->catalog,b+150,12);
        if(!v->unit||v->unit>1024||!extent(v,v->catalog,0,b)||be(b+32)!=512) return 0;
        v->leaf=big(b+24); v->nodes=big(b+36);
        if(!v->leaf||v->leaf>=v->nodes||v->nodes>v->length) return 0;
        v->format=1;
        return 1;
    }
    if(!sector(v,0,b,0)) return 0;
    if(drive==FLOPPY && be(b)==0x4c4b && b[10]==6 &&
       big(b+11)==0x57696e36 && be(b+15)==0x384b && !boot_volume(v,b)) return 0;
    if(le(b+11)!=512||!b[13]||b[16]!=2) return 0;
    v->table=le(b+14); v->blocks=le(b+22); v->unit=b[13];
    v->root=v->table+2*v->blocks; v->rootlen=(le(b+17)+15)/16;
    v->base=v->root+v->rootlen;
    unsigned length=le(b+19);
    if(!v->table||!v->rootlen||v->blocks>32||length>v->length||length<=v->base) return 0;
    v->length=length; v->clusters=(length-v->base)/v->unit;
    unsigned bits=v->clusters<4085?12:16;
    int wide=drive==SYSTEM || (drive==FLOPPY && v->start==BOOT_START);
    if((v->clusters+2)*bits>v->blocks*4096 || bits!=(wide?16:12)) return 0;
    /* Enable creation only on our generated volumes. */
    v->writable=big(b+3)==0x57494e36 && big(b+7)==0x384b2020 &&
        le(b+41)==0x574b && le(b+39)==length &&
        ((drive==EXCHANGE&&v->start==SE30_EXCHANGE&&length==SE30_FLOPPY)||
         (drive==SYSTEM&&v->start==BOOT_START&&length==BOOT_LENGTH));
    for(unsigned i=0;i<v->blocks;i++) if(!sector(v,v->table+i,v->fat+512*i,0)) return 0;
    v->format=bits;
    return 1;
}
static int valid(Volume *v,unsigned k) { return k>=2 && k<v->clusters+2; }
static unsigned link_at(Volume *v,unsigned k,int set,unsigned value) {
    uint8_t *p=v->fat+(v->format==16?k*2:k+k/2);
    unsigned word=le(p);
    if(v->format==16) {
        if(set) little(p,value);
        return word;
    }
    unsigned shift=4*(k&1);
    if(set) little(p,(word&~(4095u<<shift))|((value&4095)<<shift));
    return (word>>shift)&4095;
}
/* Check allocation capacity before acknowledging buffered writes. */
int fat_room(Volume *v,unsigned size) {
    if(!v->writable||(v->format!=12&&v->format!=16)||!v->unit) return 0;
    for(unsigned i=2;size&&i<v->clusters+2;i++) {
        if(link_at(v,i,0,0)) continue;
        if(size<=512*v->unit) return 1;
        size-=512*v->unit;
    }
    return !size;
}
static uint32_t data_at(Volume *v,unsigned k) { return v->base+(k-2)*v->unit; }
static int mac_list(Volume *v,unsigned parent,Entry *out) {
    uint8_t b[512];
    int count=0;
    unsigned node=v->leaf,left=v->nodes;
    while(node) {
        if(!left--||node>=v->nodes||!extent(v,v->catalog,node,b)||b[8]!=255||be(b+10)>64) return -1;
        for(unsigned i=0;i<be(b+10);i++) {
            unsigned offset=be(b+510-i*2);
            if(offset<14||offset>505) return -1;
            uint8_t *key=b+offset;
            if(big(key+2)!=parent||!key[6]) continue;
            unsigned j=offset+((key[0]+2)&~1u);
            if(key[6]>31||key[0]<6+key[6]||j+10>512||count==MAX_FILES) return -1;
            uint8_t *p=b+j;
            if(*p!=1 && *p!=2) continue;
            Entry *e=out+count++;
            *e=(Entry){0};
            for(int l=0;l<key[6];l++) e->name[l]=upper(key[7+l]);
            if(*p==1) { e->folder=1; e->id=big(p+6); }
            else {
                if(j+98>512) return -1;
                e->id=big(p+20); e->size=big(p+26); e->resource=big(p+36);
                bytes(e->finder,p+4,16); bytes(e->finder+16,p+56,16);
                bytes(e->extents,p+74,24);
            }
        }
        node=big(b);
    }
    return count;
}
int list(Volume *v,uint32_t folder,Entry *out) {
    if(!v->format) return -1;
    if(v->format==1) return mac_list(v,folder?folder:2,out);
    unsigned k=folder,left=v->clusters;
    int count=0;
    do {
        if(folder && (!valid(v,k)||!left--)) return -1;
        unsigned start=folder?data_at(v,k):v->root,n=folder?v->unit:v->rootlen;
        for(unsigned i=0;i<n;i++) {
            uint8_t b[512];
            if(!sector(v,start+i,b,0)) return -1;
            for(uint8_t *p=b;p<b+512;p+=32) {
                if(!p[0]) return count;
                if(p[0]==229||p[0]=='.'||(p[11]&10)) continue;
                if(count==MAX_FILES) return -1;
                Entry *e=out+count++;
                *e=(Entry){0};
                char *s=e->name;
                for(int j=0;j<11;j++) if(p[j]!=' ') {
                    if(j==8) *s++='.';
                    *s++=upper(p[j]);
                }
                e->folder=(p[11]&16)!=0;
            e->date=le(p+24);e->time=le(p+22);
                e->id=le(p+26); e->size=le(p+28)|(le(p+30)<<16);
            }
        }
        if(!folder) break;
        k=link_at(v,k,0,0);
    } while(k<(v->format==12?4088u:65528u));
    return count;
}
int open_file(File *f,Volume *v,const Entry *item,int fork) {
    if(!v->format||item->folder||(fork&&v->format!=1)) return 0;
    *f=(File){v,*item,0,fork};
    return 1;
}
static unsigned length(File *f) { return f->fork?f->item.resource:f->item.size; }
int seek_file(File *f,uint32_t n) {
    if(!f->vol||n>length(f)) return 0;
    f->pos=n;
    return 1;
}
int read_file(File *f,uint8_t *buf,unsigned n) {
    uint8_t b[512];
    Volume *v=f->vol;
    if(!v) return -1;
    if(n>length(f)-f->pos) n=length(f)-f->pos;
    unsigned done=0;
    while(done<n) {
        unsigned sector_no=f->pos/512;
        if(v->format==1) {
            if(!extent(v,f->item.extents+12*f->fork,sector_no,b)) return -1;
        } else {
            unsigned k=f->item.id,skip=sector_no/v->unit;
            if(skip>=v->clusters) return -1;
            while(skip-- && valid(v,k)) k=link_at(v,k,0,0);
            if(!valid(v,k)||!sector(v,data_at(v,k)+sector_no%v->unit,b,0)) return -1;
        }
        unsigned offset=f->pos%512,chunk=512-offset;
        if(chunk>n-done) chunk=n-done;
        bytes(buf+done,b+offset,chunk);
        done+=chunk; f->pos+=chunk;
    }
    return (int)done;
}
void close_file(File *f) { f->vol=0; }

#include "copy.inc"

/* Only for the generated WINDOWS directory. Stage complete replacement files
   in their inactive banks, then switch all changed entries in one sector. */
int profiles(Volume *v,uint8_t data[7][3072],unsigned changes,unsigned visible) {
    uint8_t dir[512];
    if(v->drive!=SYSTEM||v->format!=16||!v->writable||v->unit!=2||
       v->base!=97||link_at(v,48,0,0)!=65535||!sector(v,data_at(v,48),dir,0)) return 0;
    if(!same(dir+64,(const uint8_t *)"PROGMAN INI",11)) return 0;
    for(int i=0;i<7;i++) {
        uint8_t *active=dir+64+32*i,*backup=active+7*32;
        unsigned k=le(active+26),other=le(backup+26),first=49+(i?3*i-2:0);
        if(!((k==first&&other==first+19)||(other==first&&k==first+19))) return 0;
        if(changes && !(changes&(1u<<i))) continue;
        unsigned cluster=changes?other:k,count=i?3:1;
        for(unsigned j=0;j<count;j++)
            if(link_at(v,cluster+j,0,0)!=(j+1<count?cluster+j+1:65535)) return 0;
        for(unsigned j=0;j<count*2;j++)
            if(!sector(v,data_at(v,cluster)+j,data[i]+j*512,changes!=0)) return 0;
        if(changes) {
            little(active+26,other); little(backup+26,k);
            active[11]=(visible&(1u<<i))?32:34;
        }
    }
    return !changes||sector(v,data_at(v,48),dir,1);
}
