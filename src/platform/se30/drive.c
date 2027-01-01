#include <stdint.h>
#include "reservations.h"
extern int sony_io(void *,int);
extern int scsi_io(void *,void *,int);
typedef struct { uint16_t op; uint32_t addr,size; } Instruction;
_Static_assert(sizeof(Instruction)==10,"SCSI TIB packing");

/* Floppy desktop mode substitutes a sparse RAM disk for the entire SCSI
   device, including the partition map. No SCSI Manager call in this mode. */
_Static_assert(SE30_SLOTS<=65535 && SE30_SECTORS<=65536,"RAM sector fields overflow");
_Static_assert(12+2*SE30_SLOTS<=(SE30_BODY-SE30_MAP)*SE30_SECTOR,"RAM map overflow");
_Static_assert(SE30_BODY+SE30_SLOTS<=SE30_FLOPPY,"RAM body overflow");
static uint16_t index_map[SE30_SECTORS];
static uint8_t blocks[SE30_SLOTS][512];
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
    if(!count||lba>=SE30_FLOPPY||count>SE30_FLOPPY-lba) return -1;
    pb.drive=floppy_drive;pb.ref=-5;pb.buffer=p;pb.size=count*512;
    pb.mode=1;pb.offset=lba*512;
    int rc=sony_io(&pb,0);
    return rc?rc:(pb.actual==pb.size?0:-1);
}
int ram_boot(int external) {
    floppy_drive=external?2:1;
    ram_only=1;
    enum { MAP_BYTES=(SE30_BODY-SE30_MAP)*SE30_SECTOR };
    union {uint8_t b[MAP_BYTES];uint16_t w[MAP_BYTES/2];uint32_t l[MAP_BYTES/4];} map;
    if(floppy_read(SE30_MAP,SE30_BODY-SE30_MAP,map.b)||map.l[0]!=0x57365231) return 0;
    used=map.l[1];
    if(!used||used>SE30_SLOTS) return 0;
    for(unsigned i=0;i<used;i++) {
        unsigned sector=map.w[6+i];
        if(sector>=SE30_SECTORS||(i&&sector<=map.w[5+i])) return 0;
        index_map[sector]=i+1;
    }
    for(unsigned i=0;i<used;i+=48) {
        unsigned n=used-i>48?48:used-i;
        if(floppy_read(SE30_BODY+i,n,blocks[i])) return 0;
    }
    unsigned sum=0;
    for(unsigned i=0;i<used;i++) for(unsigned j=0;j<512;j++)
        sum=sum*33+blocks[i][j];
    *(volatile unsigned *)(SE30_TRACE+4*SE30_TRACE_USED)=used;
    return sum==map.l[2];
}
int ram_mode(void) { return ram_only; }
/* Read-through only while the executable loader owns the disk. Discard
   all tags before returning control, including on failed loads. */
typedef uint8_t Sector[512];
static Sector *cache;
static uint16_t tags[SE30_FLOPPY];
static unsigned slots,hits,reads;
int load_cache(unsigned count) {
    static unsigned token;
    volatile unsigned *trace=(volatile unsigned *)(SE30_TRACE+4*SE30_TRACE_TASK);
    if(!count) {
        if(!surrender(&scratch_lease,LOADER,token)) return 0;
        slots=0;cache=0;
        trace[35]=hits;trace[36]=reads;
        return 1;
    }
    if(slots||(count!=SE30_FLOPPY&&count!=SE30_CACHE_SLOTS)) return 0;
    /* Both modes own the loader tags and exclude generated code. */
    token=borrow_scratch(LOADER,SE30_CACHE_SLOTS*sizeof(Sector));
    if(!token) return 0;
    slots=count;
    extern void pc_discard_native(void);
    pc_discard_native();
    cache=count==SE30_FLOPPY?(Sector *)SE30_FULL_CACHE:(Sector *)SE30_CACHE;
    trace[34]=count;
    hits=reads=0;
    for(unsigned i=0;i<count;i++) tags[i]=0;
    return 1;
}
static int cached_read(unsigned lba,uint8_t *bytes) {
    if(!slots||lba>=SE30_FLOPPY) return floppy_read(lba,1,bytes);
    unsigned slot=slots==SE30_FLOPPY?lba:lba&(SE30_CACHE_SLOTS-1);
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
    if(slots) return -1;
    extern int sony_control(void *);
    /* Drive number, .Sony reference and ejectCode in a CntrlParam. */
    int16_t pb[40]={0};
    pb[11]=floppy_drive;pb[12]=-5;pb[13]=7;
    return sony_control(pb);
}
int disk_io(int id,uint32_t lba,uint8_t *bytes,int writing) {
    if(!id) return writing?-1:cached_read(lba,bytes);
    if(ram_only) {
        if(lba>=SE30_SECTORS) return -1;
        unsigned slot=index_map[lba];
        if(writing&&!slot) {
            if(used>=SE30_SLOTS) return -1;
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
