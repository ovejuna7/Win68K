/* Fully visible 5x7 monochrome glyph. The adapter checks the extra
   byte touched by the word merge. The low unused bits are preserved. */
#ifndef WIN68K_GLYPH_MODE
#define WIN68K_GLYPH_MODE 0
#endif
#ifdef WIN68K_GLYPH_BENCH
unsigned glyph_hits,glyph_fallback;
#endif
#if WIN68K_GLYPH_MODE
static inline void mono_glyph(uint8_t *dst,unsigned stride,unsigned shift,
                              const uint8_t *glyph,int ink) {
#if WIN68K_GLYPH_MODE == 2
    unsigned rows=6,mask;
    if(ink) {
        __asm__ volatile("1: moveq #0,%0\n\tmove.b (%1)+,%0\n\tlsl.w %4,%0\n\tor.w %0,(%2)\n\t"
                         "adda.l %5,%2\n\tdbra %3,1b"
            : "=&d"(mask),"+&a"(glyph),"+&a"(dst),"+&d"(rows)
            : "d"(shift),"d"(stride) : "memory","cc");
    } else {
        __asm__ volatile("1: moveq #0,%0\n\tmove.b (%1)+,%0\n\tlsl.w %4,%0\n\tnot.w %0\n\tand.w %0,(%2)\n\t"
                         "adda.l %5,%2\n\tdbra %3,1b"
            : "=&d"(mask),"+&a"(glyph),"+&a"(dst),"+&d"(rows)
            : "d"(shift),"d"(stride) : "memory","cc");
    }
#else
    typedef uint16_t GlyphWord __attribute__((__aligned__(1),__may_alias__));
    for(int i=0;i<7;i++,dst+=stride) {
        GlyphWord *word=(GlyphWord *)dst;
        unsigned mask=(unsigned)glyph[i]<<shift;
        if(ink) *word|=mask;
        else *word&=~mask;
    }
#endif
}
#endif
