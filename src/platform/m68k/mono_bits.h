/* Disjoint one-bit surfaces, checked extents and strides. Both offsets
   count from the high bit. The caller owns clipping and raster policy. */
#ifndef WIN68K_BITS_MODE
#define WIN68K_BITS_MODE 1
#endif
static inline void mono_bits(uint8_t *dst,unsigned dx,const uint8_t *src,unsigned sx,unsigned length) {
#if WIN68K_BITS_MODE == 2
    while(length) {
        unsigned width=length<32?length:32,chunk;
        __asm__ volatile("bfextu (%1){%2:%3},%0\n\tbfins %0,(%4){%5:%3}"
            : "=&d"(chunk) : "a"(src),"d"(sx),"d"(width),"a"(dst),"d"(dx) : "memory","cc");
        dx+=width;sx+=width;length-=width;
    }
#else
    while(length) {
        unsigned left=dx&7,shift=sx&7,width=8-left;
        if(width>length) width=length;
        unsigned bits=src[sx>>3]<<8;
        if(shift+width>8) bits|=src[(sx>>3)+1];
        unsigned mask=(255u>>left)&(255u<<(8-left-width));
        unsigned value=bits>>(8+left-shift);
        dst[dx>>3]=(dst[dx>>3]&~mask)|(value&mask);
        dx+=width;sx+=width;length-=width;
    }
#endif
}
