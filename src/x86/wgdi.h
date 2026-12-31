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
static unsigned create_object(NE *n,WObject obj) {
    if(obj.type==BITMAP) {
        if(obj.box.w<=0||obj.box.h<=0||obj.box.w>1024||obj.box.h>1024) return 0;
        obj.bytes=((obj.box.w+15)/16)*2*obj.box.h;
        unsigned start=CLIENT_BYTES;
        for(;;) {
            unsigned next=start;
            if(start+obj.bytes>81920) return 0;
            for(int j=0;j<32;j++) {
                WObject *o=n->objects+j;
                if(o->type==BITMAP&&start<o->base+o->bytes&&o->base<start+obj.bytes) next=o->base+o->bytes;
            }
            if(next==start) break;
            start=next;
        }
        obj.base=start;
        memset(n->pixels+start,0,obj.bytes);
    }
    for(int j=0;j<32;j++) if(!n->objects[j].type) {n->objects[j]=obj;return 0x200+j;}
    return 0;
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
static Box device(NE *n,WDC *d) {
    WObject *o=object(n,d->bitmap);
    if(o) return o->box;
    if(d==n->dc+1) return (Box){0,0,n->screen.width,n->screen.height};
    if(d!=n->dc) return (Box){0,0,1,1};
    return (Box){0,0,smaller(512,n->window.w-8),smaller(342,n->window.h-24)};
}
static int pixel(NE *n,WDC *d,int x,int y,int ink) {
    if(!visible(device(n,d),x,y)) return -1;
    if(d==n->dc+1) {
        const uint8_t *row=n->screen.pixels+y*n->screen.stride;
        if(n->screen.depth==8) return row[x]==INK||row[x]==NAVY||row[x]==SHADOW;
        return !!(row[x>>3]&(128>>(x&7)));
    }
    WObject *o=object(n,d->bitmap);
    if(!o&&d!=n->dc) return 0;
    unsigned start=o?o->base:0,stride=o?((o->box.w+15)/16)*2:64;
    uint8_t *b=n->pixels+start+y*stride+(x>>3),mask=128>>(x&7);
    if(ink>=0&&visible(d->clip,x,y)) {
        if(ink) *b|=mask;else *b&=~mask;
        if(!o) n->dirty=n->has_pixels=1;
    }
    return !!(*b&mask);
}
static void draw_line(NE *n,WDC *d,int x,int y,int u,int v) {
    int sx=x<u?1:-1,sy=y<v?1:-1,dx=(u-x)*sx,dy=(y-v)*sy,e=dx+dy;
    if(d->pen==0x108) return;
    while(x!=u||y!=v) {
        int old=pixel(n,d,x,y,-1);
        int ink=pattern(n,d->pen,x,y);
        if(old>=0) pixel(n,d,x,y,d->rop==7?old^ink:d->rop==6?!old:ink);
        int t=2*e;
        if(t>=dy) {e+=dy;x+=sx;}
        if(t<=dx) {e+=dx;y+=sy;}
    }
}
static unsigned blit(NE *n,WDC *d,Box b,WDC *src,Box s,unsigned rop) {
    if(b.w<=0||b.h<=0||b.w>1024||b.h>1024) return 0;
    if(rop!=0xcc&&rop!=0x33&&rop!=0x66&&rop!=0x88&&rop!=0xee&&rop!=0xf0&&
        rop!=0&&rop!=255&&rop!=0x55&&rop!=0x5a) return 0;
    /* Read each source scanline once for packed monochrome magnification.
       Use the scalar path for clipping, overlap and other raster operations. */
    WObject *bitmap=src?object(n,src->bitmap):0;
    Box bounds=device(n,d);
    if(rop==0xcc&&bitmap&&d==n->dc&&b.x>=0&&!(b.x&7)&&!(b.w&7)&&b.y>=0&&
       b.x+b.w<=bounds.w&&b.y+b.h<=bounds.h&&visible(d->clip,b.x,b.y)&&
       visible(d->clip,b.x+b.w-1,b.y+b.h-1)&&s.w>0&&s.h>0&&s.x>=0&&s.y>=0&&
       s.x+s.w<=bitmap->box.w&&s.y+s.h<=bitmap->box.h) {
        int stride=(bitmap->box.w+15)/16*2,last=-1;
        uint16_t columns[512];
        for(int i=0;i<b.w;i++) columns[i]=s.x+i*s.w/b.w;
        for(int j=0;j<b.h;j++) {
            int row=s.y+j*s.h/b.h;
            uint8_t *out=n->pixels+(b.y+j)*64+b.x/8;
            if(row==last) {
                for(int i=0;i<b.w/8;i++) out[i]=out[i-64];
            } else {
                uint8_t *in=n->pixels+bitmap->base+row*stride;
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
static WDC *lookup_dc(NE *n,unsigned h) {
    return h>=DC&&h<DC+5&&(n->dc_live>>(h-DC)&1)?n->dc+h-DC:0;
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
        if(h&&h!=WINDOW&&h!=0x100) return 0;
        if(!(n->dc_live>>i&1)) n->dc[i]=default_dc();
        n->dc_live|=1u<<i;return DC+i;
    }
    case W_RELEASEDC:
        if(v<DC||v>DC+1||!lookup_dc(n,v)) return 0;
        if(!n->painting||v!=DC) n->dc_live&=~(1u<<(v-DC));
        return 1;
    case W_CREATECOMPATIBLEDC:
        if(h&&!d) return 0;
        for(int i=2;i<5;i++) if(!(n->dc_live>>i&1)) {
            n->dc_live|=1u<<i;n->dc[i]=default_dc();return DC+i;
        }
        return 0;
    case W_CREATEBITMAP:case W_CREATECOMPATIBLEBITMAP:{
        int raw=api==W_CREATEBITMAP;
        if(raw?(U(4)!=1||U(6)!=1):!d) return 0;
        unsigned id=create_object(n,(WObject){.type=BITMAP,.box={0,0,S(raw?10:2),S(raw?8:0)}});
        if(raw&&id&&D(0)) {
            WObject *b=object(n,id);unsigned addr=ptr(p,a,b->bytes,0);
            if(addr) move_bytes(n->pixels+b->base,p->ram+addr,b->bytes);
        }
        return id;
    }
    case W_CREATEPEN:case W_CREATESOLIDBRUSH:case W_CREATEHATCHBRUSH:
        if(api==W_CREATEHATCHBRUSH&&h>5) return 0;
        return create_object(n,(WObject){.type=api==W_CREATEPEN?PEN:BRUSH,.color=D(0),.hatch=api==W_CREATEHATCHBRUSH?(int)h+1:0});
    case W_DELETEDC:
        if(!d||h<DC+2) return 0;
        n->dc_live&=~(1u<<(h-DC));n->dc_saved&=~(1u<<(h-DC));return 1;
    case W_DELETEOBJECT:
        if(!o||!o->type) return 0;
        for(int i=0;i<5;i++) if(((n->dc_live>>i&1)&&selected(n->dc+i,h))||
            ((n->dc_saved>>i&1)&&selected(n->saved+i,h))) return 0;
        if(h==n->clip_snapshot) n->clip_snapshot=0;
          *o=(WObject){0};return 1;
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
    unsigned bit=1u<<(h-DC);
    switch(api) {
    case W_SELECTBITMAP:case W_SELECTOBJECT:{
        if(v==0x111&&h>=DC+2) {old=d->bitmap;d->bitmap=0;return old;}
        unsigned type=obj_type(n,v);
        if((api==W_SELECTBITMAP&&type!=BITMAP)||!type||(type==BITMAP&&h<DC+2)||type==REGION) return 0;
        uint16_t *slot=type==PEN?&d->pen:type==BRUSH?&d->brush:type==BITMAP?&d->bitmap:&d->font;
        old=*slot;*slot=v;return old?old:0x111;
    }
    case W_SAVEDC:
        if(n->dc_saved&bit) return 0;
        n->saved[h-DC]=*d;n->dc_saved|=bit;return 1;
    case W_RESTOREDC:
        if(!(n->dc_saved&bit)||(v!=65535&&v!=1)) return 0;
        *d=n->saved[h-DC];n->dc_saved&=~bit;return 1;
    case W_GETBKCOLOR:case W_SETBKCOLOR:old=d->bg;if(api==W_SETBKCOLOR) d->bg=D(0);return old;
    case W_GETTEXTCOLOR:case W_SETTEXTCOLOR:old=d->fg;if(api==W_SETTEXTCOLOR) d->fg=D(0);return old;
    #define PAIR(name,member) case W_GET##name:return (uint16_t)d->member; \
        case W_SET##name:old=(uint16_t)d->member;d->member=v;return old
    PAIR(ROP2,rop);PAIR(BKMODE,mode);PAIR(MAPMODE,map);PAIR(POLYFILLMODE,poly);
    PAIR(STRETCHBLTMODE,stretch);PAIR(TEXTALIGN,align);PAIR(TEXTCHARACTEREXTRA,extra);
    #undef PAIR
    case W_GETDEVICECAPS:switch(v) {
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
        memset(p->ram+v,0,31);putw16(p,v,16);putw16(p,v+2,13);putw16(p,v+4,3);
        putw16(p,v+10,8);putw16(p,v+12,8);putw16(p,v+14,400);
        p->ram[v+19]=32;p->ram[v+20]=126;p->ram[v+21]='?';p->ram[v+22]=32;return 1;
    case W_GETPIXEL:case W_SETPIXEL:{
        int off=api==W_GETPIXEL?0:4;
        int k=pixel(n,d,S(off+2)+d->vx-d->wx,S(off)+d->vy-d->wy,off?dark(D(0)):-1);
        return k<0?~0u:k?0:0xffffff;
    }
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
        if(src) {s.x=S(off-10);s.y=S(off-12);}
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
            else if(tool!=0x105&&tool!=0x108) pixel(n,d,x,y,pattern(n,tool,x-d->bx,y-d->by));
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
