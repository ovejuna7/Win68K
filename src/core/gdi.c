#include "desktop.h"
#include "../platform/m68k/mono_glyph.h"

static int smaller(int a,int b) { return a<b?a:b; }
static int larger(int a,int b) { return a>b?a:b; }
Box intersect(Box a,Box b) {
    int x=larger(a.x,b.x), y=larger(a.y,b.y);
    return (Box){x,y,larger(0,smaller(a.x+a.w,b.x+b.w)-x),
                      larger(0,smaller(a.y+a.h,b.y+b.h)-y)};
}

/* The caller supplies a screen-clipped region. One-bit rows are MSB first. */
void fill(Surface *s, Box clip, Box r, int color) {
    Box a=intersect(clip,r);
    if (!a.w || !a.h) return;
    int end=a.x+a.w;
    uint8_t *row=s->pixels+a.y*s->stride;
    if(s->depth==8) {
        for(int j=0;j<a.h;j++,row+=s->stride)
            for(int x=a.x;x<end;x++) row[x]=(uint8_t)color;
        return;
    }
    int first=a.x>>3, last=(end-1)>>3;
    unsigned left=255u>>(a.x&7),right=255u<<(7-((end-1)&7));
    if(first==last) left&=right;
    uint32_t pattern=color==TEAL?((a.y&1)?0x55555555u:0xaaaaaaaau):
        (color==INK||color==NAVY||color==SHADOW)?0xffffffffu:0;
    uint32_t toggle=color==TEAL?0xffffffffu:0;
    for(int j=0;j<a.h;j++,row+=s->stride,pattern^=toggle) {
        row[first]=(uint8_t)((row[first]&~left)|(pattern&left));
        int i=first+1;
#ifdef __m68k__
        /* GCC -Os emits a memcpy call for each fixed-size copy here.
           68030 and 68040 support longword stores at byte boundaries. */
        typedef uint32_t Span __attribute__((__aligned__(1),__may_alias__));
        for(;i+4<=last;i+=4) *(Span *)(row+i)=pattern;
#endif
        for(;i<last;i++) row[i]=(uint8_t)pattern;
        if(first!=last) row[last]=(uint8_t)((row[last]&~right)|(pattern&right));
    }
}

static void glyph_row(Surface *s,Box c,int x,int y,int scale,int color,unsigned bits) {
    if(y<c.y || y>=c.y+c.h) return;
    uint8_t *row=s->pixels+y*s->stride;
    for(int i=0;i<5;i++,x+=scale) {
        if(!(bits&(16u>>i))) continue;
        for(int k=x;k<x+scale;k++) {
            if(k<c.x || k>=c.x+c.w) continue;
            if(s->depth==8) row[k]=(uint8_t)color;
            else {
                uint8_t mask=(uint8_t)(128u>>(k&7));
                if(color==NAVY || color==INK || color==SHADOW) row[k>>3]|=mask;
                else row[k>>3]&=(uint8_t)~mask;
            }
        }
    }
}

/* Original 5 by 7 lettering, encoded as rows. */
static const uint8_t letters[][7]={
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,2,12},
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,14},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
};

void label(Surface *s, Box clip, int x,int y,const char *str,int color,int scale) {
    if(y>=clip.y+clip.h || y+7*scale<=clip.y) return;
    for(;*str;str++,x+=6*scale) {
        if(x>=clip.x+clip.w) break;
        if(x+5*scale<=clip.x) continue;
        static const char symbols[]=".:\\/-><_+=%()?[]!,*'";
        static const uint8_t marks[][7]={
            {0,0,0,0,0,6,6},{0,6,6,0,6,6,0},{16,16,8,4,2,1,1},
            {1,1,2,4,8,16,16},{0,0,0,31,0,0,0},{16,8,4,2,4,8,16},
            {1,2,4,8,4,2,1},{0,0,0,0,0,0,31},{0,4,4,31,4,4,0},
            {0,0,31,0,31,0,0},{25,25,2,4,8,19,19},{2,4,8,8,8,4,2},
            {8,4,2,2,2,4,8},{14,17,1,2,4,0,4},{14,8,8,8,8,8,14},
            {14,2,2,2,2,2,14},{4,4,4,4,4,0,4},{0,0,0,0,6,4,8},
            {0,4,21,14,21,4,0},{4,4,8,0,0,0,0}
        };
        char c=*str;
        if(c>='a'&&c<='z') c-=32;
        if(c==' ') continue;
        const uint8_t *glyph;
        if(c>='A'&&c<='Z') glyph=letters[c-'A'+10];
        else if(c>='0'&&c<='9') glyph=letters[c-'0'];
        else {
            int i=0;
            while(symbols[i]&&symbols[i]!=c) i++;
            glyph=marks[symbols[i]?i:13];
        }
#if WIN68K_GLYPH_MODE
        if(scale==1&&s->depth==1&&x>=clip.x&&y>=clip.y&&x+5<=clip.x+clip.w&&y+7<=clip.y+clip.h&&
           x>=0&&y>=0&&y+7<=s->height&&(x>>3)+1<s->stride) {
            mono_glyph(s->pixels+y*s->stride+(x>>3),s->stride,11-(x&7),glyph,
                       color==NAVY||color==INK||color==SHADOW);
#ifdef WIN68K_GLYPH_BENCH
            glyph_hits++;
#endif
            continue;
        }
#endif
#ifdef WIN68K_GLYPH_BENCH
        glyph_fallback++;
#endif
        for(int j=0;j<7;j++)
            for(int k=0;k<scale;k++)
                glyph_row(s,clip,x,y+j*scale+k,scale,color,glyph[j]);
    }
}
