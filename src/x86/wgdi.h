/* One-bit device backend. DOS display storage belongs to GDI for the
   lifetime of an NE task. Color conversion is confined to pixel I/O. */
enum { PEN=1,BRUSH,BITMAP,REGION,FONT,CLIENT_BYTES=64*342 };
static WDC default_dc(void) {
    return (WDC){.pen=0x107,.brush=0x100,.font=0x10d,.ww=1,.wh=1,.vw=1,.vh=1,
        .map=1,.rop=13,.mode=2,.poly=1,.stretch=1,.bg=0xffffff,.clip={0,0,512,342}};
}
static WObject *object(NE *n,unsigned h) {
    return h>=0x200&&h<0x220?n->objects+(h-0x200):0;
}
static unsigned obj_type(NE *n,unsigned h) {
    WObject *o=object(n,h);
    return o?o->type:h<0x100||h>0x110?0:h<=0x105?BRUSH:h<=0x108?PEN:FONT;
}
/* Bitmap offsets above the resident framebuffer refer to a disjoint
   unmapped span in this task's arena. Charge only used bytes. */
enum { RESIDENT_RASTER=81920 };
static uint8_t *bitmap_data(NE *n,unsigned off) {
    return off<RESIDENT_RASTER?n->pixels+off:n->workspace+n->spill+(off-RESIDENT_RASTER);
}
static unsigned create_object(NE *n,WObject obj) {
    unsigned slot=0;
    while(slot<32&&n->objects[slot].type) slot++;
    if(slot==32) return 0;
    if(obj.type==BITMAP) {
        if(obj.box.w<=0||obj.box.h<=0||obj.box.w>1024||obj.box.h>1024) return 0;
        obj.bytes=((obj.box.w+15)/16)*2*obj.box.h;
        /* A bitmap can precede CreateWindow. Keep room for a client
           up to 640 pixels wide until the initial extent is known. */
        unsigned start=(n->window.w?ne_pitch(n):80)*342;
        for(;;) {
            if(start<RESIDENT_RASTER&&start+obj.bytes>RESIDENT_RASTER) start=RESIDENT_RASTER;
            unsigned next=start;
            for(int j=0;j<32;j++) {
                WObject *o=n->objects+j;
                if(o->type==BITMAP&&start<o->base+o->bytes&&o->base<start+obj.bytes) next=o->base+o->bytes;
            }
            if(next==start) break;
            start=next;
        }
        if(start>=RESIDENT_RASTER) {
            unsigned used=start-RESIDENT_RASTER+obj.bytes;
            if(used>n->spill_bytes) {
                unsigned base=n->spill_bytes?n->spill:n->arena;
                unsigned end;
                if(!n->workspace||base>n->arena||n->spill_bytes!=n->arena-base||
                   !arena_end(base,used,1,n->workspace_size,&end)) return 0;
                for(unsigned j=0;j<NE_GLOBALS;j++)
                    if(n->global[j].handle&&n->global[j].base<end) return 0;
                n->spill=base;n->spill_bytes=used;n->arena=end;
            }
        }
        obj.base=start;
        memset(bitmap_data(n,start),0,obj.bytes);
    }
    n->objects[slot]=obj;return 0x200+slot;
}
static int selected(WDC *d,unsigned h) {
    return d->pen==h||d->brush==h||d->bitmap==h||d->font==h;
}
static int dark(unsigned color) {return (color&255)+2*((color>>8)&255)+((color>>16)&255)<512;}
static int pattern(NE *n,unsigned h,int x,int y) {
    WObject *o=object(n,h);
    if(!o) return h==0x104||h==0x107||((h==0x101||h==0x102||h==0x103)&&((x+y)&1));
    if(o->hatch==7) return !!(n->patterns[h-0x200][y&7]&(128>>(x&7)));
    int a=!(x&7),b=!(y&7),c=!((x+y)&7),d=!((x-y)&7);
    int mask[]={1,b,a,d,c,a||b,c||d};
    return dark(o->color)&&mask[o->hatch];
}
static int visible(Box b,int x,int y) {
    return x>=b.x&&y>=b.y&&x<b.x+b.w&&y<b.y+b.h;
}
static int custom_child(NE *n,unsigned id) {
    return id>=BUTTON&&id<BUTTON+n->children&&n->control[id-BUTTON].edit==4;
}
static Box device(NE *n,WDC *d) {
    if(d->owner&&custom_child(n,d->owner)) {
        Box b=control_client(n->control+d->owner-BUTTON);
        return (Box){0,0,b.w,b.h};
    }
    WObject *o=object(n,d->bitmap);
    if(o) return o->box;
    if(d==n->dc+1) return (Box){0,0,n->screen.width,n->screen.height};
    if(d!=n->dc) return (Box){0,0,1,1};
    return (Box){0,0,smaller(ne_pitch(n)*8,n->window.w-8),smaller(342,n->window.h-24)};
}
static int pixel(NE *n,WDC *d,int x,int y,int ink) {
    if(!visible(device(n,d),x,y)) return -1;
    if(d==n->dc+1) {
        const uint8_t *row=n->screen.pixels+y*n->screen.stride;
        if(n->screen.depth==8) return row[x]==INK||row[x]==NAVY||row[x]==SHADOW;
        return !!(row[x>>3]&(128>>(x&7)));
    }
    WObject *o=object(n,d->bitmap);
    if(d->owner) {
        if(!custom_child(n,d->owner)) return -1;
        Box b=ne_child_bounds(n,d->owner-BUTTON);
        if(!visible(d->clip,x,y)) ink=-1;
        WDC *parent=n->dc;
        Box saved=parent->clip;
        parent->clip=device(n,parent);
        int value=pixel(n,parent,x+b.x,y+b.y,ink);
        parent->clip=saved;
        return value;
    }
    if(!o&&d!=n->dc) return 0;
    unsigned start=o?o->base:0,stride=o?((o->box.w+15)/16)*2:ne_pitch(n);
    uint8_t *b=bitmap_data(n,start)+y*stride+(x>>3),mask=128>>(x&7);
    if(ink>=0&&visible(d->clip,x,y)) {
        if(ink) *b|=mask;else *b&=~mask;
        if(!o) n->dirty=n->has_pixels=1;
    }
    return !!(*b&mask);
}
/* Win16 ROP2 is a four-bit truth table on white=1 device bits.
   Our packed surfaces store black=1. */
static int pen_mix(unsigned rop,int ink,int old) {
    return !(((rop-1)>>((!ink)*2+!old))&1);
}
static void draw_line(NE *n,WDC *d,int x,int y,int u,int v) {
    int dx=d->vx-d->wx,dy=d->vy-d->wy;
    x+=dx;u+=dx;y+=dy;v+=dy;
    RasterLine line=line_start(x,y,u,v);
    if(d->pen==0x108) return;
    while(x!=u||y!=v) {
        int old=pixel(n,d,x,y,-1);
        int ink=pattern(n,d->pen,x,y);
        if(old>=0) pixel(n,d,x,y,pen_mix(d->rop,ink,old));
        line_step(&line);x=line.x;y=line.y;
    }
}
#include "../platform/m68k/mono_row.h"
#include "../platform/m68k/mono_ddb.h"
#include "../platform/m68k/mono_bits.h"
#ifdef WIN68K_ROW_BENCH
static unsigned packed_calls,scaled_calls;
#ifdef WIN68K_BITS_BENCH
static unsigned bits_calls,generic_calls;
#endif
#endif
static unsigned blit(NE *n,WDC *d,Box b,WDC *src,Box s,unsigned rop) {
    if(b.w<=0||b.h<=0||b.w>1024||b.h>1024) return 0;
    if(rop!=0x22&&rop!=0xcc&&rop!=0x33&&rop!=0x66&&rop!=0x88&&rop!=0xee&&rop!=0xf0&&
        rop!=0&&rop!=255&&rop!=0x55&&rop!=0x5a) return 0;
    /* Read each source scanline once for packed monochrome magnification.
       Use the scalar path for clipping, overlap and other raster operations. */
    WObject *bitmap=src?object(n,src->bitmap):0;
    Box bounds=device(n,d);
    WObject *target=object(n,d->bitmap);
    if(d->owner&&custom_child(n,d->owner)&&src!=n->dc&&(!src||!src->owner)) {
        Box child=ne_child_bounds(n,d->owner-BUTTON);
        WDC saved=n->dc[0];
        n->dc[0]=*d;n->dc[0].owner=0;
        Box clip=intersect(d->clip,(Box){0,0,child.w,child.h});
        clip.x+=child.x;clip.y+=child.y;b.x+=child.x;b.y+=child.y;
        n->dc[0].clip=clip;
        unsigned ok=blit(n,n->dc,b,src,s,rop);
        n->dc[0]=saved;
        return ok;
    }
    if((rop==0||rop==255||rop==0xf0)&&(d==n->dc||(target&&target->type==BITMAP))) {
        WObject *brush=object(n,d->brush);
        if(rop!=0xf0||d->brush==0x100||d->brush==0x104||
           (brush&&brush->type==BRUSH&&!brush->hatch)) {
            int ink=rop==0xf0?pattern(n,d->brush,0,0):!rop;
            unsigned stride=target?(target->box.w+15)/16*2:ne_pitch(n);
            Surface dst={bitmap_data(n,target?target->base:0),bounds.w,bounds.h,stride,1};
            fill(&dst,intersect(bounds,d->clip),b,ink?INK:WHITE);
            if(!target) n->dirty=n->has_pixels=1;
            return 1;
        }
    }
#if WIN68K_BITS_MODE
    /* A disjoint scratch row permits bitfield copies even when horizontal
       spans overlap. Walk bottom-up only if the target is below the source.
       Keep clipped/offscreen and transformed copies on the checked fallback. */
    if(rop==0xcc&&src==d&&s.w==b.w&&s.h==b.h&&d!=n->dc+1&&
       (d==n->dc||d->owner||(target&&target->type==BITMAP))&&
       b.x>=0&&b.y>=0&&s.x>=0&&s.y>=0&&
       b.x+b.w<=bounds.w&&b.y+b.h<=bounds.h&&s.x+s.w<=bounds.w&&s.y+s.h<=bounds.h&&
       visible(d->clip,b.x,b.y)&&visible(d->clip,b.x+b.w-1,b.y+b.h-1)) {
        if(d->owner) {
            if(!custom_child(n,d->owner)) return 0;
            Box child=ne_child_bounds(n,d->owner-BUTTON),root=device(n,n->dc);
            if(child.x<0||child.y<0||child.x+bounds.w>root.w||child.y+bounds.h>root.h)
                goto scalar;
            s.x+=child.x;s.y+=child.y;b.x+=child.x;b.y+=child.y;
        }
        unsigned pitch=target?(target->box.w+15)/16*2:ne_pitch(n);
        uint8_t *base=bitmap_data(n,target?target->base:0);
        uint8_t row[128]={0};
        for(int j=0;j<b.h;j++) {
            int y=b.y>s.y?b.h-j-1:j;
            mono_bits(row,0,base+(s.y+y)*pitch,s.x,b.w);
            mono_bits(base+(b.y+y)*pitch,b.x,row,0,b.w);
        }
        if(!target) n->dirty=n->has_pixels=1;
        return 1;
    }
    /* Preserve the existing packed and scaled dispatch below. */
    if(rop==0xcc&&src&&src!=d&&s.w==b.w&&s.h==b.h&&
       ((target&&bitmap&&target!=bitmap&&target->type==BITMAP&&bitmap->type==BITMAP)||
        (src==n->dc&&target)||(d==n->dc&&bitmap&&(b.x&7||b.w&7||s.x&7)))) {
        Box from=device(n,src);
        Box source_clip={b.x-s.x,b.y-s.y,from.w,from.h};
        Box rect=intersect(intersect(intersect(bounds,d->clip),b),source_clip);
        if(rect.w&&rect.h) {
            unsigned ds=target?(target->box.w+15)/16*2:ne_pitch(n);
            unsigned ss=bitmap?(bitmap->box.w+15)/16*2:ne_pitch(n);
            unsigned x=rect.x+s.x-b.x,y=rect.y+s.y-b.y;
            uint8_t *to=bitmap_data(n,target?target->base:0)+rect.y*ds;
            const uint8_t *data=bitmap_data(n,bitmap?bitmap->base:0)+y*ss;
            for(int j=0;j<rect.h;j++) mono_bits(to+ds*j,rect.x,data+ss*j,x,rect.w);
            if(d==n->dc) n->dirty=n->has_pixels=1;
        }
#ifdef WIN68K_ROW_BENCH
        scaled_calls++;
#ifdef WIN68K_BITS_BENCH
        bits_calls++;
#endif
#endif
        return 1;
    }
#else
    (void)target;
#endif

    if(rop==0xcc&&bitmap&&d==n->dc&&b.x>=0&&!(b.x&7)&&!(b.w&7)&&b.y>=0&&
       b.x+b.w<=bounds.w&&b.y+b.h<=bounds.h&&visible(d->clip,b.x,b.y)&&
       visible(d->clip,b.x+b.w-1,b.y+b.h-1)&&s.w>0&&s.h>0&&s.x>=0&&s.y>=0&&
       s.x+s.w<=bitmap->box.w&&s.y+s.h<=bitmap->box.h) {
        int stride=(bitmap->box.w+15)/16*2,last=-1;
#if WIN68K_ROW_MODE
        if(s.w==b.w&&s.h==b.h&&!(s.x&7)&&bitmap->type==BITMAP&&bitmap->base>=CLIENT_BYTES) {
            const uint8_t *from=bitmap_data(n,bitmap->base)+s.y*stride+s.x/8;
            uint8_t *to=n->pixels+b.y*ne_pitch(n)+b.x/8;
            for(int y=0;y<b.h;y++) mono_row(to+y*ne_pitch(n),from+y*stride,b.w/8);
#ifdef WIN68K_ROW_BENCH
            packed_calls++;
#endif
            n->dirty=n->has_pixels=1;
            return 1;
        }
#endif
#ifdef WIN68K_ROW_BENCH
        scaled_calls++;
#endif
        uint16_t columns[640];
        for(int i=0;i<b.w;i++) columns[i]=s.x+i*s.w/b.w;
        for(int j=0;j<b.h;j++) {
            int row=s.y+j*s.h/b.h;
            uint8_t *out=n->pixels+(b.y+j)*ne_pitch(n)+b.x/8;
            if(row==last) {
                for(int i=0;i<b.w/8;i++) out[i]=out[i-ne_pitch(n)];
            } else {
                uint8_t *in=bitmap_data(n,bitmap->base)+row*stride;
                unsigned bits=0;
                for(int i=0;i<b.w;i++) {
                    int x=columns[i];
                    bits=bits*2+((in[x/8]>>(7-(x&7)))&1);
                    if((i&7)==7) out[i/8]=bits;
                }
                last=row;
            }
        }
        n->dirty=n->has_pixels=1;
        return 1;
    }
#if WIN68K_BITS_MODE
scalar:;
#endif
#ifdef WIN68K_BITS_BENCH
    generic_calls++;
#endif
    int reverse_y=src==d&&b.y>s.y,reverse_x=src==d&&b.x>s.x;
    for(int j=0;j<b.h;j++) for(int i=0;i<b.w;i++) {
        int x=reverse_x?b.w-1-i:i,y=reverse_y?b.h-1-j:j;
        int dx=b.x+x,dy=b.y+y,old=pixel(n,d,dx,dy,-1);
        if(old<0||!visible(d->clip,dx,dy)) continue;
        int bit=src?pixel(n,src,s.x+x*s.w/b.w,s.y+y*s.h/b.h,-1):0;
        if(bit<0) continue;
        int pat=pattern(n,d->brush,dx-d->bx,dy-d->by);
        int index=(!pat)*4+(!bit)*2+(!old);
        pixel(n,d,dx,dy,!((rop>>index)&1));
    }
    return 1;
}
/* Reserve the low bit of allocated HDCs for guest-side tagging.
   The original root and screen tokens retain their ABI values. */
static unsigned dc_handle(unsigned i) {return i<2?DC+i:2*i+2;}
static unsigned dc_index(unsigned h) {return h<=DC+1?h-DC:(h>>1)-1;}
static WDC *lookup_dc(NE *n,unsigned h) {
    unsigned i=dc_index(h);
    return i<NE_DCS&&dc_handle(i)==h&&(n->dc_live>>i&1)?n->dc+i:0;
}
static unsigned child_dc(NE *n,unsigned id) {
    if(!custom_child(n,id)) return 0;
    for(unsigned i=2;i<NE_DCS;i++) if(!(n->dc_live>>i&1)) {
        n->dc_live|=1u<<i;
        n->dc[i]=default_dc();n->dc[i].owner=id;
        n->dc[i].clip=device(n,n->dc+i);
        return dc_handle(i);
    }
    return 0;
}
/* Scan runs within the clipped monochrome device. Mark a scratch mask
   before applying the brush so failed allocations cannot leave half a fill. */
static unsigned flood(NE *n,WDC *d,int x,int y,unsigned rgb,unsigned mode) {
    Box b=intersect(device(n,d),d->clip);
    int seek=mode?dark(rgb):!dark(rgb);
    if(mode>1||d==n->dc+1||!visible(b,x,y)||b.w>1024||b.h>1024||
       pixel(n,d,x,y,-1)!=seek||d->brush==0x105||!n->workspace) return 0;
    unsigned stride=(b.w+7)/8,bytes=stride*b.h;
    unsigned limit=n->workspace_size;
    unsigned top;
    if(!arena_end(n->arena,bytes,4,limit,&top)) return 0;
    for(unsigned i=0;i<NE_GLOBALS;i++)
        if(n->global[i].handle&&n->global[i].base<limit) limit=n->global[i].base;
    if(top>limit||limit-top<4) return 0;
    uint8_t *mask=n->workspace+n->arena;
    uint16_t *stack=(uint16_t *)(void *)(n->workspace+top);
    unsigned count=0,slots=(limit-top)/2;
    memset(mask,0,bytes);
    #define MARK(i,j) mask[((j)-b.y)*stride+(((i)-b.x)>>3)]
    #define BIT_AT(i) (128>>(((i)-b.x)&7))
    #define INSIDE(i,j) (!(MARK(i,j)&BIT_AT(i))&&pixel(n,d,i,j,-1)==seek)
    stack[count++]=x;stack[count++]=y;
    while(count) {
        y=stack[--count];x=stack[--count];
        if(!INSIDE(x,y)) continue;
        while(x>b.x&&INSIDE(x-1,y)) x--;
        int run[2]={0,0};
        for(;x<b.x+b.w&&INSIDE(x,y);x++) {
            MARK(x,y)|=BIT_AT(x);
            for(int i=0;i<2;i++) {
                int v=y+2*i-1;
                int next=v>=b.y&&v<b.y+b.h&&INSIDE(x,v);
                if(next&&!run[i]) {
                    if(count+2>slots) return 0;
                    stack[count++]=x;stack[count++]=v;
                }
                run[i]=next;
            }
        }
    }
    for(y=b.y;y<b.y+b.h;y++) for(x=b.x;x<b.x+b.w;x++)
        if(MARK(x,y)&BIT_AT(x)) pixel(n,d,x,y,pen_mix(d->rop,pattern(n,d->brush,x-d->bx,y-d->by),seek));
    #undef INSIDE
    #undef BIT_AT
    #undef MARK
    return 1;
}
static void system_metrics(PC *p,unsigned v) {
    memset(p->ram+v,0,31);putw16(p,v,16);putw16(p,v+2,13);putw16(p,v+4,3);
    putw16(p,v+10,8);putw16(p,v+12,8);putw16(p,v+14,400);
    p->ram[v+19]=32;p->ram[v+20]=126;p->ram[v+21]='?';p->ram[v+22]=32;
}
static unsigned gdi_call(PC *p,unsigned api,unsigned a,unsigned bytes) {
    NE *n=&p->ne;
    #define U(i) word(p,a+(i))
    #define S(i) ((int16_t)U(i))
    #define D(i) farval(p,a+(i))
    unsigned h=U(bytes-2),v=U(0),old=0;
    WObject *o=object(n,v);
    WDC *d=lookup_dc(n,h);
    WRect r;
    switch(api) {
    case W_GETDC:case W_GETWINDOWDC:{
        unsigned i=h==WINDOW?0:1;
        if(h&&h!=WINDOW&&h!=0x100) return child_dc(n,h);
        if(!(n->dc_live>>i&1)) {
              n->dc[i]=default_dc();if(!i) n->dc[i].clip.w=ne_pitch(n)*8;
          }
        if(n->dc_refs[i]==65535) return 0;
        n->dc_refs[i]++;n->dc_live|=1u<<i;return dc_handle(i);
    }
    case W_RELEASEDC:
        if(!lookup_dc(n,v)) return 0;
        if(v>DC+1&&(!n->dc[dc_index(v)].owner||h!=n->dc[dc_index(v)].owner)) return 0;
        if(v<=DC+1) {
            if(!n->dc_refs[v-DC]) return 0;
            if(--n->dc_refs[v-DC]||(n->painting&&v==DC)) return 1;
        }
        n->dc_live&=~(1u<<(dc_index(v)));
        return 1;
    case W_CREATEDC:case W_CREATEIC:{
        char driver[32];
        if(!D(12)||checked_string(p,a+12,driver,sizeof driver)<1||compare(driver,"DISPLAY")||
           D(8)||D(4)||D(0)) return 0;
        h=0;
    } /* fall through */
    case W_CREATECOMPATIBLEDC:
        if(h&&!d) return 0;
        for(int i=2;i<NE_DCS;i++) if(!(n->dc_live>>i&1)) {
            n->dc_live|=1u<<i;n->dc[i]=default_dc();return dc_handle(i);
        }
        return 0;
    case W_CREATEBITMAP:case W_CREATECOMPATIBLEBITMAP:{
        int raw=api==W_CREATEBITMAP;
        if(raw?(U(4)!=1||U(6)!=1):!d) return 0;
        unsigned id=create_object(n,(WObject){.type=BITMAP,.box={0,0,S(raw?10:2),S(raw?8:0)}});
        if(raw&&id&&D(0)) {
            WObject *b=object(n,id);unsigned addr=ptr(p,a,b->bytes,0);
            if(addr) ddb_copy(bitmap_data(n,b->base),p->ram+addr,b->bytes);
        }
        return id;
    }
    case W_CREATEPEN:case W_CREATESOLIDBRUSH:case W_CREATEHATCHBRUSH:
        if(api==W_CREATEHATCHBRUSH&&h>5) return 0;
        return create_object(n,(WObject){.type=api==W_CREATEPEN?PEN:BRUSH,.color=D(0),.hatch=api==W_CREATEHATCHBRUSH?(int)h+1:0});
    case W_DELETEDC:
        if(!d||h<DC+2) return 0;
        n->dc_live&=~(1u<<(dc_index(h)));n->dc_saved&=~(1u<<(dc_index(h)));return 1;
    case W_DELETEOBJECT:
        if(!o||!o->type) return 0;
        for(int i=0;i<NE_DCS;i++) if(((n->dc_live>>i&1)&&selected(n->dc+i,h))||
            ((n->dc_saved>>i&1)&&selected(n->saved+i,h))) return 0;
        if(h==n->clip_snapshot) n->clip_snapshot=0;
        *o=(WObject){0};
        if(n->spill_bytes&&n->arena==n->spill+n->spill_bytes) {
            unsigned used=0;
            for(unsigned i=0;i<32;i++) {
                WObject *item=n->objects+i;
                if(item->type==BITMAP&&item->base>=RESIDENT_RASTER&&item->base+item->bytes-RESIDENT_RASTER>used)
                    used=item->base+item->bytes-RESIDENT_RASTER;
            }
            n->spill_bytes=used;n->arena=n->spill+used;
            if(!used&&!p->out_bitmap&&p->bitmap_stage&&n->arena==p->bitmap_stage+65536) {
                n->arena=p->bitmap_stage;p->bitmap_stage=0;
            }
        }
        return 1;
    case W_CREATERECTRGN:case W_CREATERECTRGNINDIRECT:case W_SETRECTRGN:
        r=api==W_CREATERECTRGNINDIRECT?read_rect(p,a):(WRect){S(6),S(4),S(2),S(0)};
        if(api==W_SETRECTRGN) {
            o=object(n,h);if(!o||o->type!=REGION) return 0;
            o->box=(Box){r.x,r.y,r.r-r.x,r.b-r.y};return 1;
        }
        return create_object(n,(WObject){.type=REGION,.box={r.x,r.y,r.r-r.x,r.b-r.y}});
    case W_GETRGNBOX:case W_PTINREGION:case W_RECTINREGION:case W_OFFSETRGN:case W_EQUALRGN:{
        WObject *g=object(n,h);
        if(!g||g->type!=REGION) return 0;
        Box b=g->box;
        if(api==W_PTINREGION) return visible(b,S(2),S(0));
        if(api==W_EQUALRGN) return o&&o->type==REGION&&b.x==o->box.x&&b.y==o->box.y&&b.w==o->box.w&&b.h==o->box.h;
        r=(WRect){b.x,b.y,b.x+b.w,b.y+b.h};
        if(api==W_RECTINREGION) return !empty(overlap(r,read_rect(p,a)));
        if(api==W_GETRGNBOX) write_rect(p,a,r);
        else {g->box.x+=S(2);g->box.y+=S(0);}
        return empty(r)?1:2;
    }
    default:break;
    }
    if(!d) return 0;
    unsigned bit=1u<<(dc_index(h));
    switch(api) {
    case W_SELECTBITMAP:case W_SELECTOBJECT:{
        if(v==0x111&&h>=DC+2) {old=d->bitmap;d->bitmap=0;return old;}
        unsigned type=obj_type(n,v);
        if((api==W_SELECTBITMAP&&type!=BITMAP)||!type||(type==BITMAP&&(h<DC+2||d->owner))||type==REGION) return 0;
        uint16_t *slot=type==PEN?&d->pen:type==BRUSH?&d->brush:type==BITMAP?&d->bitmap:&d->font;
        old=*slot;*slot=v;return old?old:0x111;
    }
    case W_SAVEDC:
        if(n->dc_saved&bit) return 0;
        n->saved[dc_index(h)]=*d;n->dc_saved|=bit;return 1;
    case W_RESTOREDC:
        if(!(n->dc_saved&bit)||(v!=65535&&v!=1)) return 0;
        *d=n->saved[dc_index(h)];n->dc_saved&=~bit;return 1;
    case W_GETBKCOLOR:case W_SETBKCOLOR:old=d->bg;if(api==W_SETBKCOLOR) d->bg=D(0);return old;
    case W_GETTEXTCOLOR:case W_SETTEXTCOLOR:old=d->fg;if(api==W_SETTEXTCOLOR) d->fg=D(0);return old;
    #define PAIR(name,member) case W_GET##name:return (uint16_t)d->member; \
        case W_SET##name:old=(uint16_t)d->member;d->member=v;return old
    PAIR(ROP2,rop);PAIR(BKMODE,mode);PAIR(MAPMODE,map);PAIR(POLYFILLMODE,poly);
    PAIR(STRETCHBLTMODE,stretch);PAIR(TEXTALIGN,align);PAIR(TEXTCHARACTEREXTRA,extra);
    #undef PAIR
    case W_GETDEVICECAPS:switch(v) {
        case 4:return 181;case 6:return 121; /* 72 dpi, millimetres */
        case 8:return 512;case 10:return 342;case 12:case 14:return 1;
        case 24:return 2;case 88:case 90:return 72;default:return 0;
    }
    case W_GETTEXTEXTENT:case W_GETTEXTEXTENTPOINT:{
        unsigned off=api==W_GETTEXTEXTENT?0:4;
        if(!ptr(p,a+off+2,U(off),0)) return 0;
        old=pack(U(off)*(8+d->extra),16);
        if(!off) return old;
        v=ptr(p,a,4,1);if(v) {putw16(p,v,old);putw16(p,v+2,16);}return !!v;
    }
    case W_GETTEXTMETRICS:
        v=ptr(p,a,31,1);if(!v) return 0;
        system_metrics(p,v);return 1;
    case W_GETPIXEL:case W_SETPIXEL:{
        int off=api==W_GETPIXEL?0:4;
        int k=pixel(n,d,S(off+2)+d->vx-d->wx,S(off)+d->vy-d->wy,off?dark(D(0)):-1);
        return k<0?~0u:k?0:0xffffff;
    }
    case W_EXTFLOODFILL:
        return flood(n,d,S(8)+d->vx-d->wx,S(6)+d->vy-d->wy,D(2),v);
    case W_LINETO:
        draw_line(n,d,d->x,d->y,S(2),S(0));d->x=S(2);d->y=S(0);return 1;
    case W_POLYLINE:
        if(v<2||v>1024) return 0;
        old=ptr(p,a+2,v*4,0);if(!old) return 0;
        for(unsigned i=1;i<v;i++,old+=4)
            draw_line(n,d,(int16_t)word(p,old),(int16_t)word(p,old+2),(int16_t)word(p,old+4),(int16_t)word(p,old+6));
        return 1;
    case W_INTERSECTCLIPRECT:case W_GETCLIPBOX:case W_OFFSETCLIPRGN:case W_PTVISIBLE:case W_RECTVISIBLE:{
        Box b=d->clip,dev=device(n,d);
        r=overlap((WRect){b.x,b.y,b.x+b.w,b.y+b.h},(WRect){0,0,dev.w,dev.h});
        if(api==W_INTERSECTCLIPRECT) r=overlap(r,(WRect){S(6),S(4),S(2),S(0)});
        if(api==W_OFFSETCLIPRGN) {r.x+=S(2);r.r+=S(2);r.y+=S(0);r.b+=S(0);}
        if(api==W_GETCLIPBOX) write_rect(p,a,r);
        else if(api==W_PTVISIBLE) return S(2)>=r.x&&S(2)<r.r&&S(0)>=r.y&&S(0)<r.b;
        else if(api==W_RECTVISIBLE) return !empty(overlap(r,read_rect(p,a)));
        else d->clip=(Box){r.x,r.y,r.r-r.x,r.b-r.y};
        return empty(r)?1:2;
    }
    case W_PATBLT:case W_BITBLT:case W_STRETCHBLT:{
        int off=bytes-4;
        WDC *src=api==W_PATBLT?0:lookup_dc(n,U(off-8));
        if(!src&&api!=W_PATBLT) return 0;
        Box b={S(off)+d->vx-d->wx,S(off-2)+d->vy-d->wy,S(off-4),S(off-6)};
        Box s={0,0,b.w,b.h};
        if(src) {s.x=S(off-10)+src->vx-src->wx;s.y=S(off-12)+src->vy-src->wy;}
        if(api==W_STRETCHBLT) {s.w=S(6);s.h=S(4);}
        return blit(n,d,b,src,s,U(2)&255);
    }
    case W_ROUNDRECT:case W_RECTANGLE:case W_ELLIPSE:case W_FILLRECT:case W_INVERTRECT:case W_FRAMERECT:{
        int rx=0,ry=0;
        if(api==W_ROUNDRECT) {rx=S(2)/2;ry=S(0)/2;a+=4;}
        int shape=api==W_RECTANGLE||api==W_ELLIPSE||api==W_ROUNDRECT;
        r=shape?(WRect){S(6),S(4),S(2),S(0)}:read_rect(p,a+(api==W_INVERTRECT?0:2));
        int w=r.r-r.x,ht=r.b-r.y;
        if(empty(r)||w>1024||ht>1024) return 0;
        r.x+=d->vx-d->wx;r.r+=d->vx-d->wx;
        r.y+=d->vy-d->wy;r.b+=d->vy-d->wy;
        if(api==W_FILLRECT&&d==n->dc) {
            WObject *brush=object(n,v);
            if(v==0x100||v==0x104||(brush&&brush->type==BRUSH&&!brush->hatch)) {
                Surface dst={n->pixels,ne_pitch(n)*8,342,ne_pitch(n),1};
                fill(&dst,intersect(device(n,d),d->clip),(Box){r.x,r.y,w,ht},pattern(n,v,0,0)?INK:WHITE);
                n->dirty=n->has_pixels=1;
                return 1;
            }
        }
        for(int y=r.y;y<r.b;y++) for(int x=r.x;x<r.r;x++) {
            int edge=x==r.x||y==r.y||x+1==r.r||y+1==r.b;
            if(api==W_ROUNDRECT&&rx>0&&ry>0) {
                int u=rx-smaller(x-r.x,r.r-1-x),t=ry-smaller(y-r.y,r.b-1-y);
                if(u>0&&t>0) {
                    int dx=u*256/rx,dy=t*256/ry;
                    if(dx*dx+dy*dy>65536) continue;
                    edge=dx*dx+dy*dy>=65536-131072/larger(rx,ry);
                }
            }
            if(api==W_ELLIPSE) {
                int dx=(2*(x-r.x)+1-w)*512/w,dy=(2*(y-r.y)+1-ht)*512/ht;
                if(dx*dx+dy*dy>262144) continue;
                edge=dx*dx+dy*dy>262144-1048576/larger(w,ht);
            }
            if(api==W_FRAMERECT&&!edge) continue;
            unsigned tool=shape?(edge?d->pen:d->brush):v;
            if(api==W_INVERTRECT) pixel(n,d,x,y,!pixel(n,d,x,y,-1));
            else if(tool!=0x105&&tool!=0x108) {
                int ink=pattern(n,tool,x-d->bx,y-d->by);
                if(shape&&d->rop!=13) {
                    int old=pixel(n,d,x,y,-1);
                    if(old<0) continue;
                    ink=pen_mix(d->rop,ink,old);
                }
                pixel(n,d,x,y,ink);
            }
        }
        return 1;
    }
    case W_DPTOLP:case W_LPTODP:{
        unsigned b=ptr(p,a+2,v*4,1);if(!b) return 0;
        for(unsigned i=0;i<v;i++,b+=4) {
            int x=(int16_t)word(p,b),y=(int16_t)word(p,b+2);
            if(!d->ww||!d->wh||!d->vw||!d->vh) return 0;
            if(api==W_LPTODP) {
                x=(x-d->wx)*d->vw/d->ww+d->vx;y=(y-d->wy)*d->vh/d->wh+d->vy;
            } else {
                x=(x-d->vx)*d->ww/d->vw+d->wx;y=(y-d->vy)*d->wh/d->vh+d->wy;
            }
            putw16(p,b,x);putw16(p,b+2,y);
        }
        return 1;
    }
    default:break;
    }
    int16_t *x=0,*y=0;
    switch(api) {
    case W_GETCURRENTPOSITION:case W_GETCURRENTPOSITIONEX:case W_MOVETO:case W_MOVETOEX:x=&d->x;y=&d->y;break;
    case W_GETBRUSHORG:case W_SETBRUSHORG:x=&d->bx;y=&d->by;break;
    case W_GETWINDOWORG:case W_GETWINDOWORGEX:case W_SETWINDOWORG:case W_SETWINDOWORGEX:
    case W_OFFSETWINDOWORG:case W_OFFSETWINDOWORGEX:x=&d->wx;y=&d->wy;break;
    case W_GETVIEWPORTORG:case W_GETVIEWPORTORGEX:case W_SETVIEWPORTORG:case W_SETVIEWPORTORGEX:
    case W_OFFSETVIEWPORTORG:case W_OFFSETVIEWPORTORGEX:x=&d->vx;y=&d->vy;break;
    case W_GETWINDOWEXT:case W_GETWINDOWEXTEX:case W_SETWINDOWEXT:x=&d->ww;y=&d->wh;break;
    case W_GETVIEWPORTEXT:case W_GETVIEWPORTEXTEX:case W_SETVIEWPORTEXT:x=&d->vw;y=&d->vh;break;
    default:fault(p,BAD_API,ne_imports[api].ordinal);return 0;
    }
    old=pack(*x,*y);
    int ex=api>=W_GETCURRENTPOSITIONEX;
    if(ex&&D(0)) {
        unsigned b=ptr(p,a,4,1);if(!b) return 0;
        putw16(p,b,*x);putw16(p,b+2,*y);
    }
    if(bytes==(ex?10u:6u)) {
        int add=api==W_OFFSETWINDOWORG||api==W_OFFSETWINDOWORGEX||api==W_OFFSETVIEWPORTORG||api==W_OFFSETVIEWPORTORGEX;
        *x=(add?*x:0)+S(bytes-4);*y=(add?*y:0)+S(bytes-6);
    }
    return ex?1:old;
    #undef U
    #undef S
    #undef D
}
