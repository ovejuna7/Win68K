/* DDB bits are 1 for white on the Windows display. Keep the native
   ink mask (1 for black) inside GDI. Source and destination are disjoint,
   checked spans. The 68030 permits unaligned longword accesses. */
#ifndef WIN68K_DDB_MODE
/* P005. Retain the portable tail and the selectable C comparison. */
#define WIN68K_DDB_MODE 2
#endif
static void ddb_copy(uint8_t *dst,const uint8_t *src,unsigned bytes) {
#if defined(__m68k__) && WIN68K_DDB_MODE == 2
    /* DDBs are at most 1024 by 1024 at one bit per pixel. */
    unsigned count=bytes>>2,word;
    if(count) {
        count--;
        __asm__ volatile("1: move.l (%1)+,%3\n\tnot.l %3\n\tmove.l %3,(%0)+\n\tdbra %2,1b"
          : "+a"(dst),"+a"(src),"+d"(count),"=&d"(word) : : "memory","cc");
        bytes&=3;
    }
#elif defined(__m68k__) && WIN68K_DDB_MODE == 1
    typedef uint32_t DdbWord __attribute__((__aligned__(1),__may_alias__));
    while(bytes>=4) {
        *(DdbWord *)dst=~*(const DdbWord *)src;
        dst+=4;src+=4;bytes-=4;
    }
#endif
    while(bytes--) *dst++=(uint8_t)~*src++;
}
