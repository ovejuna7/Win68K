#ifndef WIN68K_NATIVE_IMAGE_H
#define WIN68K_NATIVE_IMAGE_H
#include <stdint.h>

/* Install a fixed-address native image. The owner supplies storage and a
   bounded reader. No client can enter until the complete load succeeds. */
typedef int (*ImageRead)(void *,uint8_t *,unsigned);
static inline int native_install(uint8_t *base,unsigned capacity,unsigned bytes,
                                 unsigned resident,uint32_t check,ImageRead reader,void *source) {
    if(!base||!reader||((uintptr_t)base&3)||!bytes||bytes>resident||
       resident>capacity||(resident&3)||bytes>0x7fffffffu||
       resident>UINTPTR_MAX-(uintptr_t)base) return 0;
    int got=reader(source,base,bytes);
    uint32_t sum=0;
    if(got==(int)bytes)
        for(unsigned j=0;j<bytes;j++) sum=sum*33+base[j];
    int ok=got==(int)bytes&&sum==check;
    for(unsigned j=ok?bytes:0;j<resident;j++) base[j]=0;
    return ok;
}
#endif
