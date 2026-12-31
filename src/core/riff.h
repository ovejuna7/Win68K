#ifndef WIN68K_RIFF_H
#define WIN68K_RIFF_H
#include "fs.h"

/* Little-endian container fields stay separate from guest structures.
   The data extent excludes the even-byte pad and includes any form type. */
typedef struct {uint32_t id,size,type,offset;} RiffChunk;
enum { RIFF_ID=0x46464952, LIST_ID=0x5453494c, WAVE_ID=0x45564157,
       FMT_ID=0x20746d66, DATA_ID=0x61746164 };
static inline unsigned riff_u32(const uint8_t *b) {
    return b[0]|(unsigned)b[1]<<8|(unsigned)b[2]<<16|(unsigned)b[3]<<24;
}
static inline int riff_end(unsigned pos,unsigned size,unsigned limit,unsigned *end) {
    if(pos>limit||size>limit-pos||((size&1)&&size==limit-pos)) return 0;
    *end=pos+size+(size&1);
    return 1;
}
static int riff_find(File *f,RiffChunk *chunk,unsigned limit,unsigned flags) {
    if(limit>f->item.size) return 0;
    while(f->pos<=limit&&limit-f->pos>=8) {
        uint8_t b[8];
        if(read_file(f,b,8)!=8) return 0;
        RiffChunk found={riff_u32(b),riff_u32(b+4),0,f->pos};
        unsigned end;
        if(!riff_end(found.offset,found.size,limit,&end)) return 0;
        if(found.id==RIFF_ID||found.id==LIST_ID) {
            if(found.size<4||read_file(f,b,4)!=4) return 0;
            found.type=riff_u32(b);
        }
        if(!flags||(flags==0x10&&found.id==chunk->id)||
           (flags==0x20&&found.id==RIFF_ID&&chunk->type==found.type)||
           (flags==0x40&&found.id==LIST_ID&&chunk->type==found.type)) {
            *chunk=found;return 1;
        }
        if(!seek_file(f,end)) return 0;
    }
    return 0;
}
#endif
