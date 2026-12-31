#include <stdint.h>
extern int sony_io(void *,int);
extern int scsi_io(void *,void *,int);
typedef struct { uint16_t op; uint32_t addr,size; } Instruction;
_Static_assert(sizeof(Instruction)==10,"SCSI TIB packing");

/* Floppy desktop mode substitutes a sparse RAM disk for the entire SCSI
   device, including the partition map. No SCSI Manager call in this mode. */
enum { VIRTUAL_SECTORS=25408, CACHE_BLOCKS=960 };
static uint16_t index_map[VIRTUAL_SECTORS];
static uint8_t blocks[CACHE_BLOCKS][512];
static int ram_only,floppy_drive=1;
static unsigned used;
static int floppy_read(unsigned lba,unsigned count,uint8_t *p) {
    struct {
        uint8_t prefix[22];
        int16_t drive,ref;
        uint8_t flags[6];
        void *buffer;
        uint32_t size,actual;
        uint16_t mode;
        uint32_t offset;
        uint8_t extra[30];
    } pb={0};
    if(!count||lba+count>2880) return -1;
    pb.drive=floppy_drive;pb.ref=-5;pb.buffer=p;pb.size=count*512;
    pb.mode=1;pb.offset=lba*512;
    int rc=sony_io(&pb,0);
    return rc?rc:(pb.actual==pb.size?0:-1);
}
int ram_boot(int external) {
    floppy_drive=external?2:1;
    ram_only=1;
    union {uint8_t b[2048];uint16_t w[1024];uint32_t l[512];} map;
    if(floppy_read(126,4,map.b)||map.l[0]!=0x57365231) return 0;
    used=map.l[1];
    if(!used||used>CACHE_BLOCKS) return 0;
    for(unsigned i=0;i<used;i++) {
        unsigned sector=map.w[6+i];
        if(sector>=VIRTUAL_SECTORS||index_map[sector]) return 0;
        index_map[sector]=i+1;
    }
    for(unsigned i=0;i<used;i+=48) {
        unsigned n=used-i>48?48:used-i;
        if(floppy_read(130+i,n,blocks[i])) return 0;
    }
    unsigned sum=0;
    for(unsigned i=0;i<used;i++) for(unsigned j=0;j<512;j++)
        sum=sum*33+blocks[i][j];
    *(volatile unsigned *)0xf0110=used;
    return sum==map.l[2];
}
int ram_mode(void) { return ram_only; }
/* Read-through only while the executable loader owns the disk. Discard
   all tags before returning control, including on failed loads. */
typedef uint8_t Sector[512];
static Sector *cache;
static uint16_t tags[2880];
static unsigned slots,hits,reads;
void load_cache(unsigned count) {
    volatile unsigned *trace=(volatile unsigned *)0xf0140;
    slots=count;
    if(!count) {
        trace[35]=hits;trace[36]=reads;
        return;
    }
    cache=count==2880?(Sector *)0x500000:(Sector *)0x120000;
    trace[34]=count;
    hits=reads=0;
    for(unsigned i=0;i<count;i++) tags[i]=0;
}
static int cached_read(unsigned lba,uint8_t *bytes) {
    if(!slots||lba>=2880) return floppy_read(lba,1,bytes);
    unsigned slot=slots==2880?lba:lba&255;
    if(tags[slot]!=lba+1) {
        reads++;
        tags[slot]=0;
        int rc=floppy_read(lba,1,cache[slot]);
        if(rc) return rc;
        tags[slot]=lba+1;
    } else hits++;
    for(unsigned i=0;i<512;i++) bytes[i]=cache[slot][i];
    return 0;
}
int eject_floppy(void) {
    slots=0;
    extern int sony_control(void *);
    /* Drive number, .Sony reference and ejectCode in a CntrlParam. */
    int16_t pb[40]={0};
    pb[11]=floppy_drive;pb[12]=-5;pb[13]=7;
    return sony_control(pb);
}
int disk_io(int id,uint32_t lba,uint8_t *bytes,int writing) {
    if(!id) return writing?-1:cached_read(lba,bytes);
    if(ram_only) {
        if(lba>=VIRTUAL_SECTORS) return -1;
        unsigned slot=index_map[lba];
        if(writing&&!slot) {
            if(used>=CACHE_BLOCKS) return -1;
            slot=index_map[lba]=++used;
        }
        for(unsigned i=0;i<512;i++) {
            if(writing) blocks[slot-1][i]=bytes[i];
            else bytes[i]=slot?blocks[slot-1][i]:0;
        }
        return 0;
    }
    if(lba>=0x200000) return -1;
    uint8_t cdb[6]={writing?10:8,(uint8_t)(lba>>16),(uint8_t)(lba>>8),(uint8_t)lba,1,0};
    Instruction tib[2]={{1,(uintptr_t)bytes,512},{7,0,0}};
    return scsi_io(cdb,tib,writing);
}
