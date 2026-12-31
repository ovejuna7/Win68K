#include "display.h"

int display_init(Display *v, Surface video, Surface scene) {
    if(!video.pixels || !scene.pixels || video.pixels==scene.pixels ||
       video.width!=scene.width || video.height!=scene.height ||
       video.depth!=scene.depth || (video.depth!=1 && video.depth!=8) ||
       video.stride<(video.width*video.depth+7)/8 ||
       scene.stride<(scene.width*scene.depth+7)/8) return 0;
    v->video=video;
    v->cursor=v->outline=(Box){0,0,0,0};
    v->written=0;
    v->pointer=0;
    return 1;
}

/* Only completed bytes reach video RAM. Preserve the reserved low bits at
   the right edge of a non-byte-aligned monochrome display. */
static void flush(Display *v, Surface *s, Box b) {
    if(!b.w || !b.h) return;
    int start=s->depth==1?b.x>>3:b.x;
    int end=s->depth==1?(b.x+b.w+7)>>3:b.x+b.w;
    int partial=s->depth==1 && (s->width&7) && end==(s->width+7)/8;
    int limit=end-partial;
    const uint8_t *src=s->pixels+b.y*s->stride;
    volatile uint8_t *dst=v->video.pixels+b.y*v->video.stride;
    unsigned n=0;
    for(int j=0;j<b.h;j++) {
        for(int i=start;i<limit;i++) {
            uint8_t a=src[i];
            if(dst[i]!=a) { dst[i]=a; n++; }
        }
        if(partial) {
            unsigned mask=255u<<(8-(s->width&7));
            uint8_t old=dst[limit];
            uint8_t a=(uint8_t)((old&~mask)|(src[limit]&mask));
            if(old!=a) { dst[limit]=a; n++; }
        }
        src+=s->stride;
        dst+=v->video.stride;
    }
    v->written+=n;
}

/* The rubber band is reversible in both supported formats. The indexed
   palette pairs paper/ink, navy/silver and teal/white. */
static void invert_index(uint8_t *row,int x) {
    if(row[x]<SHADOW) row[x]^=1;
}
static void outline_edges(Display *v,Surface *s,Box r,int copy) {
    if(!r.w) return;
    if(copy) {
        flush(v,s,(Box){r.x,r.y,r.w,1});
        flush(v,s,(Box){r.x,r.y+r.h-1,r.w,1});
        flush(v,s,(Box){r.x,r.y+1,1,r.h-2});
        flush(v,s,(Box){r.x+r.w-1,r.y+1,1,r.h-2});
        return;
    }
    uint8_t *top=s->pixels+r.y*s->stride;
    uint8_t *bottom=top+(r.h-1)*s->stride;
    if(s->depth==1) {
        int right=r.x+r.w-1, leftByte=r.x>>3, rightByte=right>>3;
        for(int i=leftByte;i<=rightByte;i++) {
            unsigned mask=255;
            if(i==leftByte) mask>>=r.x&7;
            if(i==rightByte) mask&=255u<<(7-(right&7));
            top[i]^=(uint8_t)mask;
            bottom[i]^=(uint8_t)mask;
        }
        uint8_t a=(uint8_t)(128u>>(r.x&7)),b=(uint8_t)(128u>>(right&7));
        for(uint8_t *row=top+s->stride;row<bottom;row+=s->stride) {
            row[leftByte]^=a;
            row[rightByte]^=b;
        }
        return;
    }
    for(int x=r.x;x<r.x+r.w;x++) {
        invert_index(top,x);
        invert_index(bottom,x);
    }
    for(uint8_t *row=top+s->stride;row<bottom;row+=s->stride) {
        invert_index(row,r.x);
        invert_index(row,r.x+r.w-1);
    }
}

/* Black border, white inside. Hotspot is the top left pixel. */
static const uint16_t shape[16]={
    0x8000,0xc000,0xe000,0xf000,0xf800,0xfc00,0xfe00,0xff00,
    0xff80,0xffc0,0xffe0,0xfc00,0xde00,0x8e00,0x0700,0x0600
};
static const uint16_t white[16]={
    0,0,0x4000,0x6000,0x7000,0x7800,0x7c00,0x7e00,
    0x7f00,0x7f80,0x7800,0x6c00,0x4400,0x0600,0x0200,0
};
static void cursor(Surface *s,Box b,uint8_t *save,int restore,const uint8_t *pointer) {
    if(!b.w) return;
    int first=s->depth==1?b.x>>3:b.x;
    int end=s->depth==1?(b.x+b.w+7)>>3:b.x+b.w;
    for(int j=0;j<b.h;j++) {
        uint8_t *row=s->pixels+(b.y+j)*s->stride;
        for(int i=first;i<end;i++) {
            if(restore) row[i]=*save++;
            else *save++=row[i];
        }
        if(restore) continue;
        for(int i=0;i<b.w;i++) {
            int x=b.x+i,bit=0x8000>>i;
            int light;
            if(pointer) {
                int pos=j*4+i/8,mask=128>>(i%8);
                if(pointer[pos]&mask) continue;
                light=pointer[pos+128]&mask;
            } else {
                if(!(shape[j]&bit)) continue;
                light=white[j]&bit;
            }
            if(s->depth==8) row[x]=(uint8_t)(light?WHITE:INK);
            else {
                uint8_t mask=(uint8_t)(128u>>(x&7));
                if(light) row[x>>3]&=(uint8_t)~mask;
                else row[x>>3]|=mask;
            }
        }
    }
}

void present(Display *v,Surface s,Box dirty,int x,int y,int visible,Box outline) {
    Box bounds={0,0,s.width,s.height};
    Box next=visible?intersect(bounds,(Box){x,y,v->pointer?12:11,v->pointer?20:16}):(Box){0,0,0,0};
    uint8_t saved[12*20];
    v->written=0;
    outline=intersect(bounds,outline);
    if(outline.w<2 || outline.h<2) outline=(Box){0,0,0,0};
    outline_edges(v,&s,outline,0);
    cursor(&s,next,saved,0,v->pointer);
    flush(v,&s,intersect(bounds,dirty));
    outline_edges(v,&s,v->outline,1);
    outline_edges(v,&s,outline,1);
    flush(v,&s,v->cursor);
    flush(v,&s,next);
    cursor(&s,next,saved,1,v->pointer);
    outline_edges(v,&s,outline,0);
    v->cursor=next;
    v->outline=outline;
}
