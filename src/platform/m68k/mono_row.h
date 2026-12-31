/* Disjoint checked MSB-first rows, 0..64 bytes. No alignment required.
   Mode 0 keeps the scaler, 1 uses C, 2 selects the 68030 candidate.
   No stack scratch. Inline constraints leave A5 and the ABI intact. */
#ifndef WIN68K_ROW_MODE
#define WIN68K_ROW_MODE 1
#endif
static inline void mono_row(uint8_t *dst,const uint8_t *src,unsigned bytes) {
#if WIN68K_ROW_MODE == 2
#if defined(WIN68K_ROW_BENCH) && WIN68K_ROW_UNROLL
    /* P004 candidate. Four consecutive transfers per DBRA. No extra
       clobbers or overread, including when the tail is empty. */
    unsigned blocks=bytes>>4;
    if(blocks) {
        blocks--;
        __asm__ volatile("1: move.l (%1)+,(%0)+\n\tmove.l (%1)+,(%0)+\n\t"
                         "move.l (%1)+,(%0)+\n\tmove.l (%1)+,(%0)+\n\tdbra %2,1b"
            : "+a"(dst),"+a"(src),"+d"(blocks) : : "memory","cc");
        bytes&=15;
    }
#endif
    unsigned count=bytes>>2;
    if(count) {
        count--;
        __asm__ volatile("1: move.l (%1)+,(%0)+\n\tdbra %2,1b"
            : "+a"(dst),"+a"(src),"+d"(count) : : "memory","cc");
    }
    bytes&=3;
#elif defined(__m68k__)
    typedef uint32_t RowWord __attribute__((__aligned__(1),__may_alias__));
    while(bytes>=4) {
        *(RowWord *)dst=*(const RowWord *)src;
        dst+=4;src+=4;bytes-=4;
    }
#endif
    while(bytes--) *dst++=*src++;
}
