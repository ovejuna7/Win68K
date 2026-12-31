#include <stddef.h>
#include "pc.h"
extern void *memset(void *,int,size_t);

static void cursor(PC *p,unsigned pos) {
    if(pos>=25*p->cols) pos=0;
    p->pending=1;
    p->dirty[p->cursor/p->cols]=1;
    p->cursor=pos;
    p->dirty[pos/p->cols]=1;
    putw16(p,0x450,(pos/p->cols)*256+pos%p->cols);
}
void pc_mode(PC *p,unsigned mode) {
    unsigned m=mode&127;
    p->tracked=0;
    if(m>6) { fault(p,BAD_INT,0x1000|m);return; }
    p->hconfig=0;p->mode=m;p->cols=m<2||m==4||m==5?40:80;
    p->palette=m==6?15:0x30;p->control=m==6?0x1e:m==5?0xe:m==4?0xa:9;
    p->dirty_all=1;p->shape=0x607;
    if(!(mode&128)) {
        if(m>3) memset(p->cga,0,sizeof p->cga);
        else for(unsigned i=0;i<sizeof p->cga;i+=2) {
            p->cga[i]=32;p->cga[i+1]=7;
        }
    }
    wr(p,0x449,m);putw16(p,0x44a,p->cols);
    putw16(p,0x463,0x3d4);wr(p,0x465,p->control);wr(p,0x466,p->palette);
    cursor(p,0);
}
void video_write(PC *p,unsigned a,unsigned x) {
    unsigned off=a-HGC;
    if(p->hconfig) {
        if(off>=32768&&!(p->hconfig&2)) {fault(p,BAD_MEM,a);return;}
        if(p->herc[off]==x) return;
        p->herc[off]=x;
        if((off>>15)==p->hpage) {
            unsigned y=(off&8191)/90*4+((off>>13)&3);
            if(y<348) p->pending=p->dirty[y]=1;
        }
    } else if(a-CGA<16384) {
        unsigned i=a-CGA;
        if(p->cga[i]==x) return;
        p->cga[i]=x;
        unsigned y=p->mode<4?i/(2*p->cols):(i&8191)/80*2+(i>>13);
        if(y<(p->mode<4?25u:200u)) {
            if(p->mode==4||p->mode==5) {
                unsigned x=((i&8191)-(y>>1)*80)>>1;
                if(!p->x1) {
                    p->x0=x;p->x1=x+1;p->y0=y;p->y1=y+1;
                } else {
                    if(x<p->x0) p->x0=x;
                    if(x>=p->x1) p->x1=x+1;
                    if(y<p->y0) p->y0=y;
                    if(y>=p->y1) p->y1=y+1;
                }
            }
            p->pending=p->dirty[y]=1;
        }
    } else fault(p,BAD_MEM,a);
}
void pc_out(PC *p,unsigned port,unsigned data) {
    switch(port) {
    case 0x3b4:case 0x3d4:p->index=data&31;break;
    case 0x3b5:case 0x3d5:
        p->crtc[p->index]=data;
        if(p->mode<4&&(p->index==14||p->index==15)) cursor(p,p->crtc[14]*256+p->crtc[15]);
        break;
    case 0x3d8:
        p->control=data;p->dirty_all=1;
        p->mode=data&2?(data&16?6:data&4?5:4):(data&1?3:1);
        p->cols=(p->mode==3||p->mode==6)?80:40;
        wr(p,0x465,data);wr(p,0x449,p->mode);putw16(p,0x44a,p->cols);break;
    case 0x3d9:p->palette=data;wr(p,0x466,data);p->dirty_all=1;break;
    case 0x3bf:
        p->hconfig=data&3;
        if(!p->hconfig) { pc_mode(p,3);break; }
        p->dirty_all=1;break;
    case 0x3b8:
        p->tracked=0;p->hmode=data;p->hpage=(data&128)&&(p->hconfig&2);
        if((data&2)&&(p->hconfig&1)) p->mode=7;
        p->dirty_all=1;break;
    case 0x61:p->speaker=data;break;
    case 0x43:
        if((data&0xf0)!=0xb0) { fault(p,BAD_PORT,port);break; }
        p->phase=0;break;
    case 0x42:
        if(!p->phase) p->low=data;
        else { p->pit=p->low+data*256;if(!p->pit) p->pit=65536; }
        p->phase^=1;break;
    default:fault(p,BAD_PORT,port);
    }
}
unsigned pc_in(PC *p,unsigned port) {
    unsigned t=p->ticks*17+(p->io_count++);
    switch(port) {
    case 0x3ba:return ((t&16)?128:0)|(t&1);
    case 0x3da:return ((t&16)?8:0)|(t&1);
    case 0x3d8:return p->control;
    case 0x3d9:return p->palette;
    case 0x3d5:case 0x3b5:return p->crtc[p->index];
    case 0x61:return p->speaker;
    case 0x60:return p->scan;
    default:fault(p,BAD_PORT,port);return 0;
    }
}
void pc_time(PC *p,unsigned tick) {
    unsigned blink=(tick/9)&1;
    p->ticks=tick;
    putw16(p,0x46c,tick);putw16(p,0x46e,tick>>16);
    if(p->blink!=blink&&p->mode<4) {
        p->pending=1;
        p->dirty[p->cursor/p->cols]=1;
        for(unsigned i=0;i<p->cols*25;i++) if(p->cga[i*2+1]&128) p->dirty[i/p->cols]=1;
    }
    p->blink=blink;
}
void pc_key(PC *p,unsigned ascii,unsigned scan) {
    unsigned next=(p->tail+1)&15;
    p->scan=scan;
    if(next==p->head||scan>=128) return;
    p->key[p->tail]=(scan<<8)|ascii;
    putw16(p,0x41e + 2*p->tail,p->key[p->tail]);
    p->tail=next;p->waiting=0;
    putw16(p,0x41c,0x1e + 2*p->tail);
}
static void scroll(PC *p,unsigned lines,unsigned attr,unsigned tl,unsigned br,int down) {
    int left=lo(tl),top=hi(tl),right=lo(br),bottom=hi(br);
    if(right>=(int)p->cols) right=p->cols-1;
    if(bottom>24) bottom=24;
    int delta=lines?(int)lines:25;
    for(int i=0;i<=bottom-top;i++) {
        int y=down?bottom-i:top+i,src=y+(down?-delta:delta);
        for(int x=left;x<=right;x++) {
            unsigned v=src<top||src>bottom?32+attr*256:word(p,CGA+2*(src*p->cols+x));
            putw16(p,CGA+2*(y*p->cols+x),v);
        }
    }
}
static int video(PC *p) {
    uint16_t *r=p->r;
    unsigned fn=hi(r[AX]),al=lo(r[AX]),pos=p->cursor;
    if(fn==0) {pc_mode(p,al);return 1;}
    if(fn==15) {r[AX]=256*p->cols+p->mode;r[BX]&=255;return 1;}
    if(fn==11) {
        unsigned c=lo(r[BX]);
        pc_out(p,0x3d9,hi(r[BX])?(p->palette&31)|((c&1)<<5):(p->palette&32)|(c&31));
        return 1;
    }
    if(p->mode>=4) {
        if((fn!=12&&fn!=13)||p->mode==7) return 0;
        unsigned x=r[CX],y=r[DX],bits=p->mode==6?1:2;
        if(x>=640/bits||y>=200) return 1;
        unsigned a=CGA+(y&1)*8192+y/2*80+x*bits/8,shift=8-bits-(x*bits%8);
        unsigned mask=(1<<bits)-1,c=rd(p,a),v=(al&mask)<<shift;
        if(fn==13) setlo(r,(c>>shift)&mask);
        else wr(p,a,al&128?c^v:(c&~(mask<<shift))|v);
        return 1;
    }
    switch(fn) {
    case 1:p->shape=r[CX];p->pending=p->dirty[pos/p->cols]=1;break;
    case 2:cursor(p,hi(r[DX])*p->cols+lo(r[DX]));break;
    case 3:r[CX]=p->shape;r[DX]=word(p,0x450);break;
    case 6:case 7:scroll(p,al,hi(r[BX]),r[CX],r[DX],fn==7);break;
    case 8:r[AX]=word(p,CGA+2*pos);break;
    case 9:case 10:
        for(unsigned i=0;i<r[CX]&&i+pos<25*p->cols;i++) {
            wr(p,CGA+2*(i+pos),al);
            if(fn==9) wr(p,CGA+2*(i+pos)+1,r[BX]);
        }
        break;
    case 14:
        if(al==13) pos-=pos%p->cols;
        else if(al==10) pos+=p->cols;
        else if(al==8) { if(pos) pos--; }
        else if(al>=32) wr(p,CGA+2*pos++,al);
        if(pos>=p->cols*25) { scroll(p,1,7,0,0x184f,0);pos-=p->cols; }
        cursor(p,pos);break;
    default:return 0;
    }
    return 1;
}
static unsigned limit(int v,int a,int b) {return v<a?a:v>b?b:v;}
void pc_mouse(PC *p,int x,int y,int pressed) {
    Box v=p->view;
    if(v.w<2||v.h<2) return;
    p->buttons=pressed;
    if(p->tracked&&p->last_x==x&&p->last_y==y) return;
    p->last_x=x;p->last_y=y;p->tracked=1;
    int wide=p->mode==7;
    unsigned mx=limit((x-v.x)*(wide?719:639)/(v.w-1),p->xmin,p->xmax);
    unsigned my=limit((y-v.y)*(wide?347:199)/(v.h-1),p->ymin,p->ymax);
    p->dx+=(int)mx-(int)p->mx;p->dy+=(int)my-(int)p->my;
    p->mx=mx;p->my=my;
}
int bios(PC *p,unsigned n) {
    uint16_t *r=p->r;
    unsigned fn=hi(r[AX]);
    switch(n) {
    case 0x10:return video(p);
    case 0x11:r[AX]=0x21;break;
    case 0x12:r[AX]=p->capacity/1024;break;
    case 0x16:
        if(fn==2) { setlo(r,p->modifiers);break; }
        if(fn!=0&&fn!=1&&fn!=16&&fn!=17) return 0;
        if(p->head==p->tail) {
            if(fn&1) p->flags|=ZF;
            else {p->waiting=1;p->ip=p->start;}
        } else {
            r[AX]=p->key[p->head];p->flags&=~ZF;
            if(!(fn&1)) {
                p->head=(p->head+1)&15;
                putw16(p,0x41a,0x1e + 2*p->head);
            }
        }
        break;
    case 0x1a:
        if(fn) return 0;
        r[CX]=p->ticks>>16;r[DX]=p->ticks;setlo(r,0);break;
    case 0x33:
        switch(r[AX]) {
        case 0:r[AX]=65535;r[BX]=2;p->mouse_on=0;
            p->xmin=p->ymin=0;p->xmax=p->mode==7?719:639;p->ymax=p->mode==7?347:199;p->tracked=0;p->dx=p->dy=0;break;
        case 1:p->mouse_on=1;break;
        case 2:p->mouse_on=0;break;
        case 3:r[BX]=p->buttons;r[CX]=p->mx;r[DX]=p->my;break;
        case 4:p->mx=limit(r[CX],p->xmin,p->xmax);p->my=limit(r[DX],p->ymin,p->ymax);break;
        case 7:if(r[CX]<=r[DX]) {p->xmin=r[CX];p->xmax=r[DX];p->mx=limit(p->mx,p->xmin,p->xmax);}break;
        case 8:if(r[CX]<=r[DX]) {p->ymin=r[CX];p->ymax=r[DX];p->my=limit(p->my,p->ymin,p->ymax);}break;
        case 11:r[CX]=p->dx;r[DX]=p->dy;p->dx=p->dy=0;break;
        default:return 0;
        }
        break;
    default:return 0;
    }
    return 1;
}
