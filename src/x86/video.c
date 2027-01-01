/* Rendering never writes back to the PC bus. A Surface holds Mac pixels. */
#include "pc.h"
#include "../platform/m68k/mono_bits.h"

#include "cga_palette.h"
void pc_palette(PC *p,uint32_t *table,int enter) {
    for(int i=0;i<16;i++) {
        if(enter) { p->saved[i]=table[i];table[i]=pc_rgb[i]; }
        else table[i]=p->saved[i];
    }
}
static int color(PC *p,int c) {
    if(p->mode==7) return c?15:0;
    if(p->mode==6) return c?(p->palette&15):0;
    if(!c) return p->palette&15;
    int alt=p->mode==5?c!=2:!!(p->palette&32);
    return 2*c+alt+((p->palette&16)>>1);
}
static int dark(int index,int x,int y) {
    static const uint8_t threshold[]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
    static const uint8_t light[]={0,2,6,8,3,5,6,11,5,7,11,13,8,10,14,16};
    return threshold[(y&3)*4+(x&3)]>=light[index];
}
static void text_line(PC *p,Surface *s,int row) {
    Box v=p->view;
    int cw=v.w/p->cols,ch=v.h/25,y=v.y+ch*row;
    for(unsigned i=0;i<p->cols;i++) {
        unsigned cell=p->cols*row+i,attr=p->cga[2*cell+1];
        char str[2]={(char)p->cga[2*cell],0};
        int x=v.x+cw*i,bg=(attr>>4)&7,fg=attr&15;
        if(s->depth==1) {
            int invert=bg&&(!fg||bg>=fg);
            bg=invert?WHITE:INK;fg=invert?INK:WHITE;
        }
        if(s->depth==8) {bg+=p->color_base;fg+=p->color_base;}
        fill(s,v,(Box){x,y,cw,ch},bg);
        if(!(attr&128)||!p->blink) label(s,v,x,y+(ch-7)/2,str,fg,1);
        if(cell==p->cursor&&!p->blink&&!(p->shape&0x2000))
            fill(s,v,(Box){x,y+ch-2,cw,1},fg);
    }
}
/* Four dither phases. The left pixel in each nibble is the MSB. */
static void patterns(PC *p) {
    for(int y=0;y<4;y++) {
        int nibble[4][4];
        for(int i=0;i<4;i++) for(int j=0;j<4;j++)
            nibble[i][j]=dark(color(p,j),i,y)<<(3-i);
        for(int b=0;b<256;b++)
            p->packed[y][b]=nibble[0][b>>6]|nibble[1][b>>4&3]|nibble[2][b>>2&3]|nibble[3][b&3];
    }
}
static void graphics_line(PC *p,Surface *s,int y,int sy,int width) {
    Box v=p->view;
    const uint8_t *line=p->mode==7?
        p->herc+p->hpage*32768+(sy&3)*8192+sy/4*90:p->cga+(sy&1)*8192+sy/2*80;
    uint8_t *row=s->pixels+(v.y+y)*s->stride;
    int bits=width==320?2:1;
    int enabled=(p->mode==7?p->hmode:p->control)&8;
    if(s->depth==1&&bits==1&&!(v.w&7)&&!(v.x&7)&&enabled&&!p->reference&&
       (p->mode==7||(p->palette&15)==15)) {
        row+=v.x/8;
        for(int x=0;x<v.w;x+=8) {
            unsigned out=0;
            for(int i=x;i<x+8;i++) {
                unsigned sx=p->mapping[i];
                out=out*2+((line[sx>>3]>>(7-(sx&7)))&1);
            }
            *row++=~out;
        }
        return;
    }
    if(s->depth==1&&width==320&&v.w==320&&!(v.x&7)&&enabled&&!p->reference) {
        const uint8_t *lut=p->packed[y&3];
        row+=v.x/8;
        for(int i=0;i<40;i++) row[i]=(lut[line[i*2]]<<4)|lut[line[i*2+1]];
        return;
    }
    for(int x=0;x<v.w;x++) {
        int sx=v.w>=width?x*width/v.w:x*(width-1)/(v.w-1),b=sx*bits;
        int c=(line[b/8]>>(8-bits-b%8))&((1<<bits)-1);
        int index=enabled?color(p,c):0;
        int dx=x+v.x;
        if(s->depth==8) row[dx]=p->color_base+index;
        else if(dark(index,x,y)) row[dx/8]|=128>>(dx&7);
        else row[dx/8]&=~(128>>(dx&7));
    }
}
Box pc_draw(PC *p,Surface *s) {
    Box screen={0,0,s->width,s->height},empty={0};
    if(s->width<480||s->height<250||(s->depth!=1&&s->depth!=8)||
        s->stride<(s->width*s->depth+7)/8) return empty;
    if(!p->pending&&!p->dirty_all) return empty;
    int full=p->dirty_all,txt=p->mode<4;
    int width=p->mode==7?720:p->mode==6?640:320,height=p->mode==7?348:200;
    int w=width,h=height;
    if(txt) { w=480;h=300; if(h>s->height) h=250; }
    else if(s->width>=640&&s->height>=400&&height==200) {
        w=640;h=p->aspect&&s->height>=480?480:400;
    }
    if(w>s->width) w=s->width;
    if(h>s->height) h=s->height;
    Box v={(s->width-w)/2,(s->height-h)/2,w,h};
    if(p->view.w!=w||p->view.h!=h) p->tracked=0;
    p->view=v;
    /* A pair of mode 4/5 aperture bytes is exactly one output byte
       when presenting at 1:1. Keep indexed and scaled paths independent. */
    if(!full&&p->x1&&width==320&&!txt&&s->depth==1&&v.w==320&&v.h==200&&
       !(v.x&7)&&(p->control&8)&&!p->reference) {
        for(unsigned y=p->y0;y<p->y1;y++) {
            if(!p->dirty[y]) continue;
            const uint8_t *src=p->cga+(y&1)*8192+y/2*80;
            uint8_t *dst=s->pixels+(v.y+y)*s->stride+v.x/8;
            const uint8_t *lut=p->packed[y&3];
            for(unsigned x=p->x0;x<p->x1;x++) dst[x]=lut[src[2*x]]*16+lut[src[2*x+1]];
            p->dirty[y]=0;
        }
        Box bounds={v.x+8*p->x0,v.y+p->y0,8*(p->x1-p->x0),p->y1-p->y0};
        p->x1=p->pending=0;
        return bounds;
    }
    p->x1=0;
    if(full&&width>320&&s->depth==1) {
        for(int x=0;x<w;x++) p->mapping[x]=x*(width-1)/(w-1);
    }
    if(full&&width==320&&!txt&&s->depth==1) patterns(p);
    if(full) fill(s,screen,screen,s->depth==1?INK:p->color_base);
    int top=h,last=-1;
    for(int y=0;y<(txt?25:h);y++) {
        int sy=txt||h==height?y:h>=height?y*height/h:y*(height-1)/(h-1);
        if(!full&&!p->dirty[sy]) continue;
        if(txt) text_line(p,s,y); else graphics_line(p,s,y,sy,width);
        if(top>y) top=y;
        last=y;
    }
    for(unsigned i=0;i<sizeof p->dirty;i++) p->dirty[i]=0;
    p->pending=p->dirty_all=0;
    if(full) return screen;
    if(last<0) return empty;
    int step=txt?h/25:1;
    return (Box){v.x,v.y+top*step,w,(last-top+1)*step};
}

/* Retained Win16 drawing state. Positions and text are supplied by
   CreateWindow and TextOut, in window and client coordinates. */
static void centered(Surface *s,Box clip,Box r,const char *text,int color) {
    int len=0;
    while(text[len]) len++;
    label(s,intersect(clip,r),r.x+(r.w-len*6+1)/2,r.y+(r.h-7)/2,text,color,1);
}
void ne_client(NE *n,Surface *s,Box box) {
    if(!n->has_pixels) return;
    int pitch=ne_pitch(n);
    Box clip=intersect(box,(Box){0,0,s->width,s->height});
    if(s->depth==1&&!(box.x&7)&&box.x>=0&&box.y>=0&&clip.w==box.w&&clip.h==box.h&&box.w<=8*pitch&&box.h<=342) {
        for(int y=0;y<box.h;y++) {
            uint8_t *out=s->pixels+(y+box.y)*s->stride+box.x/8,*in=n->pixels+y*pitch;
            for(int i=0;i<box.w/8;i++) out[i]=in[i];
            if(box.w&7) out[box.w/8]|=in[box.w/8]&(255u<<(8-(box.w&7)));
        }
        return;
    }
#if WIN68K_BITS_MODE
    /* The client is cleared before compositing. Keep frames, menu pixels
       and partial edge bytes intact even when the window extends offscreen. */
    if(s->depth==1&&s->stride>=(s->width+7)/8) {
        clip=intersect(clip,(Box){box.x,box.y,8*pitch,342});
        if(clip.w<=0||clip.h<=0) return;
        for(int j=0;j<clip.h;j++) {
            int y=j+clip.y;
            mono_bits(s->pixels+y*s->stride,clip.x,
                      n->pixels+(y-box.y)*pitch,clip.x-box.x,clip.w);
        }
        return;
    }
#endif
    for(int y=0;y<box.h&&y<342;y++) {
        for(int x=0;x<box.w&&x<8*pitch;) {
            int start=x;
            while(x<box.w&&x<8*pitch&&(n->pixels[y*pitch+x/8]&(128>>(x&7)))) x++;
            if(x>start) fill(s,clip,(Box){box.x+start,box.y+y,x-start,1},INK);
            x++;
        }
    }
}
void ne_menu(NE *n,Surface *s,Box clip) {
    if(n->find.ref&&!n->modal) {
        Box b=n->find.box;
        clip=intersect(clip,n->window);
        fill(s,clip,b,INK);fill(s,clip,(Box){b.x+1,b.y+1,258,58},WHITE);
        fill(s,clip,(Box){b.x+2,b.y+2,256,12},INK);
        label(s,clip,b.x+6,b.y+4,"Find",WHITE,1);
        label(s,clip,b.x+6,b.y+20,"Find what:",INK,1);
        label(s,intersect(clip,b),b.x+75,b.y+20,n->find.query,INK,1);
        label(s,clip,b.x+100,b.y+40,"[Find Next]",INK,1);
        label(s,clip,b.x+182,b.y+40,"[Cancel]",INK,1);
    }
    if(n->caret_shown) {
        Box b=n->caret==1?(Box){n->window.x+4,n->window.y+20,0,0}:ne_control(n,n->caret-2);
        fill(s,clip,(Box){b.x+n->cx,b.y+n->cy,n->cw?n->cw:1,n->ch?n->ch:16},INK);
    }
    if(!n->menu&&!n->popup.handle) return;
    for(unsigned i=0;i<n->menu_count;i++) {
        if(n->popup.handle) {
            if(n->popup.handle!=0x300u+n->item[i].parent) continue;
        } else if(n->item[i].parent&&n->item[i].parent!=n->menu_open) continue;
        Box b=ne_item(n,i);
        int active=n->popup.selected==i+1||n->menu_open==i+1||(n->item[i].flags&128);
        fill(s,clip,b,active?NAVY:WHITE);
        label(s,clip,b.x+4,b.y+4,n->item[i].label,active?WHITE:INK,1);
        if(n->item[i].parent) fill(s,clip,(Box){b.x+b.w-1,b.y,1,b.h},INK);
    }
}
int ne_special(NE *n,unsigned i,Surface *s,Box clip) {
    WControl *c=n->control+i;
    Box b=ne_control(n,i);
    unsigned style=c->style&15;
    const char *text=i?c->text:n->button;
    clip=intersect(clip,b);
    if(!n->modal&&n->edit.owner==i+2&&n->edit.text) {
        unsigned low=n->edit.pos,high=n->edit.mark;
        if(low>high) {low=n->edit.mark;high=n->edit.pos;}
        int x=b.x+2,y=b.y+2-10*n->edit.first;
        fill(s,clip,b,WHITE);
        for(unsigned k=0;k<=n->edit.len&&y<clip.y+clip.h;k++) {
            char ch=n->edit.text[k];
            if(y+10>clip.y&&x<clip.x+clip.w) {
                int selected=k>=low&&k<high;
                if(selected) fill(s,clip,(Box){x,y,6,10},INK);
                if(low==high&&k==low&&n->focus==i+2&&!n->inactive)
                    fill(s,clip,(Box){x-1,y,1,10},INK);
                if(ch>=32) {char glyph[]={ch,0};label(s,clip,x,y,glyph,selected?WHITE:INK,1);}
            }
            if(ch=='\n') {y+=10;x=b.x+2;}
            else if(ch!='\r') x+=ch=='\t'?24:6;
        }
        return 1;
    }
    if(c->edit==7) {fill(s,clip,b,SHADOW);return 1;}
    if(c->edit==6) {
        WDirectory *d=directory_rows(n,c);
        fill(s,clip,b,INK);
        fill(s,clip,(Box){b.x+1,b.y+1,b.w-2,b.h-2},WHITE);
        if(d) for(unsigned j=d->top;j<d->count;j++) {
            int y=b.y+2+(j-d->top)*13;
            if(y+11>=b.y+b.h) break;
            int sel=c->checked==j+1;
            if(sel) fill(s,clip,(Box){b.x+1,y,b.w-2,13},NAVY);
            label(s,clip,b.x+3,y,list_row(d,j),sel?WHITE:INK,1);
        }
        return 1;
    }
    if(c->edit==5) {
        fill(s,clip,b,WHITE);
        label(s,clip,b.x+2,b.y+3,text,INK,1);
        label(s,clip,b.x+b.w-10,b.y+3,"v",INK,1);
        return 1;
    }
    if(c->edit==4) {
        Box area=control_client(c);
        if((c->bars&MDI_FRAME)&&c->parent>=2&&c->parent-2u<i) {
            int active=n->control[c->parent-2].checked==i+2;
            fill(s,clip,b,INK);
            if(!area.w||!area.h) return 1;
            Box title={b.x+2,b.y+2,area.w,15};
            fill(s,clip,title,active?NAVY:SILVER);
            label(s,intersect(clip,title),title.x+3,title.y+2,c->text,active?WHITE:INK,1);
            fill(s,clip,(Box){b.x+2,b.y+18,area.w,area.h},WHITE);
            return 1;
        }
        for(int v=0;v<2;v++) if(c->bars&(1<<v)) {
            Box bar=v?(Box){b.x+area.w,b.y,12,area.h}:(Box){b.x,b.y+area.h,area.w,12};
            int span=(v?area.h:area.w)-36;
            if(span<=0) continue;
            fill(s,clip,bar,INK);
            fill(s,clip,(Box){bar.x+1,bar.y+1,bar.w-2,bar.h-2},WHITE);
            label(s,clip,bar.x+3,bar.y+2,v?"^":"<",INK,1);
            label(s,clip,bar.x+bar.w-9,bar.y+bar.h-10,v?"v":">",INK,1);
            int *r=n->scroll[v];
            int pos=12;
            if(span<=1024&&r[1]>r[0]&&r[2]>=r[0]&&r[2]<=r[1])
                pos+=(r[2]-r[0])*span/(r[1]-r[0]);
            fill(s,clip,(Box){bar.x+(v?2:pos),bar.y+(v?pos:2),v?8:12,v?12:8},INK);
        }
        return 1;
    }
    if(c->edit==2) {
        if(style==3) return 1; /* Icon rendering is not available. */
        if(style==7||style==4) {fill(s,clip,b,INK);return 1;}
        char line[64];int j=0,y=b.y+3;
        for(int k=0;;k++) {
            char ch=text[k];
            if(!ch||ch=='\n'||ch=='\t') {
                if(ch=='\t'&&j<61) {line[j++]=' ';line[j++]=' ';continue;}
                int left=style==2?b.w-j*6-1:style==1?(b.w-j*6)/2:1;
                line[j]=0;label(s,clip,b.x+left,y,line,INK,1);
                if(!ch) break;
                y+=10;j=0;
            } else if(ch!='\r'&&ch!='&'&&j<63) line[j++]=ch;
        }
        return 1;
    }
    if(c->edit||style<2||style>9) return 0;
    char title[64];int len=0;
    for(int k=0;text[k];k++) if(text[k]!='&') title[len++]=text[k];
    title[len]=0;
    if(style==7) {
        fill(s,clip,(Box){b.x,b.y+4,b.w,1},INK);
        fill(s,clip,(Box){b.x,b.y+4,1,b.h-4},INK);
        fill(s,clip,(Box){b.x+b.w-1,b.y+4,1,b.h-4},INK);
        fill(s,clip,(Box){b.x,b.y+b.h-1,b.w,1},INK);
        fill(s,clip,(Box){b.x+7,b.y,len*6+4,9},WHITE);
        label(s,clip,b.x+9,b.y,title,INK,1);
    } else {
        int y=b.y+(b.h-10)/2;
        fill(s,clip,(Box){b.x,y,10,10},INK);fill(s,clip,(Box){b.x+1,y+1,8,8},WHITE);
        if(c->checked) label(s,clip,b.x+2,y+1,"X",INK,1);
        label(s,clip,b.x+14,y+1,title,INK,1);
    }
    return 1;
}
Box ne_draw(PC *p,Surface *s) {
    NE *n=&p->ne;
    Box screen={0,0,s->width,s->height},w=n->window;
    if(!n->dirty||n->painting) return (Box){0};
    n->dirty=0;
    fill(s,screen,screen,TEAL);
    if(!n->visible) return screen;
    fill(s,screen,(Box){w.x+3,w.y+3,w.w,w.h},SHADOW);
    fill(s,screen,w,INK);
    fill(s,screen,(Box){w.x+1,w.y+1,w.w-2,w.h-2},SILVER);
    fill(s,screen,(Box){w.x+3,w.y+3,w.w-6,w.h-6},INK);
    Box title={w.x+4,w.y+4,w.w-8,15};
    fill(s,screen,title,ne_caption_active(n)?NAVY:SHADOW);
    centered(s,screen,(Box){w.x+19,w.y+4,w.w-38,15},n->title,ne_caption_active(n)?WHITE:INK);
    fill(s,screen,(Box){w.x+4,w.y+4,14,15},SILVER);
    fill(s,screen,(Box){w.x+6,w.y+10,10,3},INK);
    Box client={w.x+4,w.y+20,w.w-8,w.h-24},clip=intersect(screen,client);
    fill(s,screen,client,WHITE);
    if(n->menu) {client.y+=16;client.h-=16;}
    ne_client(n,s,client);
    for(unsigned i=0;i<n->runs;i++)
        label(s,clip,client.x+n->run[i].x,client.y+n->run[i].y,n->run[i].text,INK,1);
    for(unsigned i=0;i<n->children;i++) {
        if(ne_child_hidden(n,i)||ne_special(n,i,s,clip)) continue;
        Box b=ne_control(n,i);
        const char *text=i?n->control[i].text:n->button;
        if(n->control[i].edit) {
            fill(s,clip,b,INK);fill(s,clip,(Box){b.x+1,b.y+1,b.w-2,b.h-2},n->control[i].edit==3?SILVER:WHITE);
            label(s,clip,b.x+2,b.y+4,text,INK,1);continue;
        }
        int d=n->capture==(i?4+(int)i:1);
        char caption[sizeof n->button];
        int j=0,mark=-1;
        for(int i=0;text[i];i++)
            if(text[i]=='&') mark=j;else caption[j++]=text[i];
        caption[j]=0;
        fill(s,clip,b,INK);
        fill(s,clip,(Box){b.x+2+d,b.y+2+d,b.w-5,b.h-5},SILVER);
        centered(s,clip,(Box){b.x+d,b.y+d,b.w,b.h},caption,INK);
        if(mark>=0&&mark<j)
            fill(s,clip,(Box){b.x+(b.w-j*6+1)/2+6*mark+d,b.y+(b.h-7)/2+8+d,5,1},INK);
    }
    ne_menu(n,s,clip);
    return screen;
}
