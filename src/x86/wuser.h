/* USER geometry uses half-open signed edges. Convert to Box only at
   the native drawing boundary, keeping inverted coordinates intact. */
typedef struct { int x,y,r,b; } WRect;
static int empty(WRect r) {return r.x>=r.r||r.y>=r.b;}
static int smaller(int a,int b) {return a<b?a:b;}
static int larger(int a,int b) {return a>b?a:b;}
static WRect overlap(WRect a,WRect b) {
    WRect c={larger(a.x,b.x),larger(a.y,b.y),smaller(a.r,b.r),smaller(a.b,b.b)};
    return empty(c)?(WRect){0}:c;
}
static WRect read_rect(PC *p,unsigned a) {
    unsigned x=ptr(p,a,8,0);
    return (WRect){(int16_t)word(p,x),(int16_t)word(p,x+2),(int16_t)word(p,x+4),(int16_t)word(p,x+6)};
}
static int write_rect(PC *p,unsigned a,WRect r) {
    unsigned x=ptr(p,a,8,1);
    if(!x) return 0;
    putw16(p,x,r.x);putw16(p,x+2,r.y);putw16(p,x+4,r.r);putw16(p,x+6,r.b);
    return 1;
}
static unsigned rect_call(PC *p,unsigned api,unsigned a) {
    WRect x={0},y;
    int dx=(int16_t)word(p,a+2),dy=(int16_t)word(p,a);
    switch(api) {
    case W_SETRECT:x=(WRect){(int16_t)word(p,a+6),(int16_t)word(p,a+4),dx,dy};a+=8;break;
    case W_SETRECTEMPTY:break;
    case W_COPYRECT:x=read_rect(p,a);a+=4;break;
    case W_ISRECTEMPTY:return empty(read_rect(p,a));
    case W_PTINRECT:x=read_rect(p,a+4);
        return dy>=x.x&&dy<x.r&&dx>=x.y&&dx<x.b;
    case W_OFFSETRECT:case W_INFLATERECT:
        a+=4;x=read_rect(p,a);x.r+=dx;x.b+=dy;
        x.x+=api==W_OFFSETRECT?dx:-dx;x.y+=api==W_OFFSETRECT?dy:-dy;break;
    default:
        x=read_rect(p,a+4);y=read_rect(p,a);
        if(api==W_EQUALRECT) return x.x==y.x&&x.y==y.y&&x.r==y.r&&x.b==y.b;
        if(api==W_INTERSECTRECT) x=overlap(x,y);
        else if(empty(x)) x=empty(y)?(WRect){0}:y;
        else if(!empty(y)) x=(WRect){smaller(x.x,y.x),smaller(x.y,y.y),larger(x.r,y.r),larger(x.b,y.b)};
        return write_rect(p,a+8,x)&&!empty(x);
    }
    return write_rect(p,a,x);
}
static unsigned win_value(NE *n,int index,unsigned bytes,int set,unsigned value) {
    if(index==-16||index==-20) {
        unsigned *s=index==-16?&n->style:&n->extended,old=*s;
        if(set) *s=value;
        return old;
    }
    if(index==-4) return pack(n->proc,n->proc_cs);
    if(index==-6) return n->data;
    if(index<0||(unsigned)index+bytes>n->extra_size) return 0;
    unsigned old=0;
    for(unsigned i=0;i<bytes;i++) {
        old|=(unsigned)n->extra[index+i]<<(8*i);
        if(set) n->extra[index+i]=value>>(8*i);
    }
    return old;
}
static int valid_window(NE *n,unsigned h) {
    return h==WINDOW?n->window.w!=0:h>=BUTTON&&h<BUTTON+n->children;
}
static char *window_text(NE *n,unsigned h) {
    return h==WINDOW?n->title:h==BUTTON?n->button:n->control[h-BUTTON].text;
}
static unsigned control_id(NE *n,unsigned parent,unsigned id) {
    for(unsigned i=0;i<n->children;i++) {
        WControl *c=n->control+i;
        if((c->parent?c->parent:WINDOW)==parent&&c->id==id) return BUTTON+i;
    }
    return 0;
}
static unsigned window_data(NE *n,unsigned id,int index,unsigned bytes,int set,unsigned value) {
    if(id==WINDOW) return win_value(n,index,bytes,set,value);
    if(!valid_window(n,id)) return 0;
    WControl *c=n->control+id-BUTTON;
    if(index==-12) {
        unsigned old=c->id;
        if(set) c->id=(uint16_t)value;
        return old;
    }
    if(index==-8) return c->parent==65535?0:c->parent?c->parent:WINDOW;
    if(index==-6) return n->data;
    if(index==-16) {
        unsigned old=pack(c->style,c->style_hi);
        if(set) {c->style=value;c->style_hi=value>>16;}
        return old;
    }
    if(c->edit!=4||index<0||(unsigned)index+bytes>sizeof c->extra) return 0;
    const uint8_t *cls=n->classes[c->cls].raw;
    if((unsigned)index+bytes>cls[8]+256u*cls[9]) return 0;
    unsigned old=0;
    for(unsigned i=0;i<bytes;i++) {
        old|=(unsigned)c->extra[index+i]<<(8*i);
        if(set) c->extra[index+i]=value>>(8*i);
    }
    return old;
}
static unsigned system_colors[]={0xc0c0c0,0x808000,0x800000,0x808080,0xffffff,0xffffff,0,0,0,0xffffff,
             0xc0c0c0,0xc0c0c0,0x808080,0x800000,0xffffff,0xc0c0c0,0x808080,0x808080,0,0xffffff,0xffffff};
static unsigned window_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned h=word(p,a),v=0;
    int x=0,y=0;
    switch(api) {
    case W_GETWINDOWLONG:case W_GETWINDOWWORD:
        return window_data(n,word(p,a+2),(int16_t)h,api==W_GETWINDOWLONG?4:2,0,0);
    case W_SETWINDOWLONG:case W_SETWINDOWWORD:{
        unsigned size=api==W_SETWINDOWLONG?4:2;
        return window_data(n,word(p,a+size+2),(int16_t)word(p,a+size),size,1,size==2?h:farval(p,a));
    }
    case W_GETWINDOWRECT:case W_GETCLIENTRECT:case W_CLIENTTOSCREEN:case W_SCREENTOCLIENT:{
        h=word(p,a+4);
        if(!valid_window(n,h)) return 0;
        Box b=n->window;
        if(h!=WINDOW) {
            Box c=ne_child_bounds(n,h-BUTTON);
            b=(Box){b.x+4+c.x,b.y+20+(n->menu?16:0)+c.y,c.w,c.h};
        }
        if(api==W_GETWINDOWRECT) return write_rect(p,a,(WRect){b.x,b.y,b.x+b.w,b.y+b.h});
        if(h==WINDOW) {b.x+=4;b.y+=20;b.w-=8;b.h-=24;if(n->menu) {b.y+=16;b.h-=16;}}
        else {
            const WControl *c=n->control+h-BUTTON;
            Box area=control_client(c);
            b.x+=area.x-c->box.x;b.y+=area.y-c->box.y;
            b.w=area.w;b.h=area.h;
        }
        if(api==W_GETCLIENTRECT) return write_rect(p,a,(WRect){0,0,b.w,b.h});
        x=b.x;y=b.y;
        if(api==W_SCREENTOCLIENT) {x=-x;y=-y;}
        v=ptr(p,a,4,1);
        if(v) {putw16(p,v,word(p,v)+x);putw16(p,v+2,word(p,v+2)+y);}
        return !!v;
    }
    case W_GETWINDOWTEXT:case W_GETCLASSNAME:case W_GETDLGITEMTEXT:{
        unsigned id=api==W_GETDLGITEMTEXT?control_id(n,word(p,a+8),word(p,a+6)):word(p,a+6);
        if(!valid_window(n,id)) return 0;
        return copy_out(p,farval(p,a+2),api==W_GETCLASSNAME?(id==WINDOW?n->class_name:
            n->control[id-BUTTON].edit?"EDIT":"BUTTON"):window_text(n,id),h);
    }
    case W_SETWINDOWTEXT:case W_SETDLGITEMTEXT:{
        unsigned id=api==W_SETDLGITEMTEXT?control_id(n,word(p,a+6),word(p,a+4)):word(p,a+4);
        if(!valid_window(n,id)) return 0;
        n->dirty=1;
        char *text=window_text(n,id);
        for(unsigned i=0;i<63;i++) {
            unsigned b=ne_address(p,word(p,a+2),word(p,a)+i,1,0);
            if(!b) return 0;
            if(!(text[i]=p->ram[b])) return 1;
        }
        text[63]=0;return 1;
    }
    case W_GETWINDOWTEXTLENGTH:
        if(valid_window(n,h)) while(window_text(n,h)[v]) v++;
        return v;
    case W_GETPARENT:
        if(h<BUTTON||h>=BUTTON+n->children) return 0;
        if(n->control[h-BUTTON].parent==65535) return 0;
        return n->control[h-BUTTON].parent?n->control[h-BUTTON].parent:WINDOW;
    case W_ISCHILD:
        while(h>=BUTTON&&h<BUTTON+n->children) {
            unsigned parent=n->control[h-BUTTON].parent;
            if(parent>=h) return 0;
            h=parent?parent:WINDOW;
            if(h==word(p,a+2)) return 1;
        }
        return 0;
    case W_ISWINDOW:return valid_window(n,h);
    case W_ISWINDOWVISIBLE:return valid_window(n,h)&&n->visible&&(h==WINDOW||!ne_child_hidden(n,h-BUTTON));
    case W_ENABLEWINDOW:{
        unsigned id=word(p,a+2);
        if(!valid_window(n,id)) return 0;
        uint64_t bit=1ULL<<id;
        v=!!(n->disabled&bit);
        if(h) n->disabled&=~bit;else n->disabled|=bit;
        n->dirty=1;return !!v;
    }
    case W_ISWINDOWENABLED:return valid_window(n,h)&&!(n->disabled>>h&1);
    case W_GETDLGITEM:return control_id(n,word(p,a+2),h);
    case W_GETDLGCTRLID:return valid_window(n,h)&&h>=BUTTON?n->control[h-BUTTON].id:0;
    case W_CHECKDLGBUTTON:case W_ISDLGBUTTONCHECKED:{
        unsigned id=control_id(n,word(p,a+2+2*(api==W_CHECKDLGBUTTON)),word(p,a+2*(api==W_CHECKDLGBUTTON)));
        if(!id) return 0;
        if(api==W_ISDLGBUTTONCHECKED) return n->control[id-BUTTON].checked;
        n->control[id-BUTTON].checked=h;n->dirty=1;return 1;
    }
    case W_GETCAPTURE:return n->captured;
    case W_SETCAPTURE:v=n->captured;if(valid_window(n,h)) n->captured=h;return v;
    case W_RELEASECAPTURE:n->captured=0;return 1;
    case W_SETFOCUS:v=n->focus;if(!h||valid_window(n,h)) n->focus=h;return v;
    case W_GETFOCUS:return n->focus;
    case W_GETACTIVEWINDOW:return n->visible&&!n->inactive?WINDOW:0;
    case W_GETDESKTOPHWND:case W_GETDESKTOPWINDOW:return 0x100;
    case W_SETDOUBLECLICKTIME:n->double_click=h?h:500;return 1;
    case W_GETDOUBLECLICKTIME:return n->double_click?n->double_click:500;
    case W_GETCURSORPOS:v=ptr(p,a,4,1);if(v) {putw16(p,v,n->mx);putw16(p,v+2,n->my);}return !!v;
    case W_SETCURSORPOS:n->mx=word(p,a+2);n->my=h;return 1;
    case W_SETCURSOR:v=n->cursor;n->cursor=h;return v;
    case W_GETCURSOR:return n->cursor;
    case W_SHOWCURSOR:n->cursor_count+=h?1:-1;return (uint16_t)n->cursor_count;
    case W_GETSYSTEMMETRICS:{
        static const int metrics[]={512,342,16,16,18,1,1,4,4,16,16,32,32,32,32,18,512,342,0,1,16,16,0,0,0,0,0,112,36,18,18,4,4};
        return h<sizeof metrics/sizeof *metrics?metrics[h]:0;
    }
    case W_GETSYSCOLOR:{
        return h<21?system_colors[h]:0;
    }
    case W_SETSCROLLRANGE:case W_GETSCROLLRANGE:case W_SETSCROLLPOS:case W_GETSCROLLPOS:{
        unsigned bar=word(p,a+(api==W_SETSCROLLRANGE?6:api==W_GETSCROLLRANGE?8:api==W_SETSCROLLPOS?4:0));
        if(bar==2) {
            unsigned id=word(p,a+(api==W_SETSCROLLRANGE?8:api==W_GETSCROLLRANGE?10:api==W_SETSCROLLPOS?6:2));
            if(!valid_window(n,id)||id<BUTTON) return 0;
            bar=n->control[id-BUTTON].box.h>n->control[id-BUTTON].box.w;
        }
        if(bar>1) return 0;
        int *s=n->scroll[bar];
        if(api==W_SETSCROLLRANGE) {s[0]=(int16_t)word(p,a+4);s[1]=(int16_t)word(p,a+2);}
        if(api==W_GETSCROLLRANGE) {
            unsigned loaddr=ptr(p,a+4,2,1),hiaddr=ptr(p,a,2,1);
            if(loaddr&&hiaddr) {putw16(p,loaddr,s[0]);putw16(p,hiaddr,s[1]);}
        }
        v=s[2];
        if(api==W_SETSCROLLPOS) s[2]=larger(s[0],smaller(s[1],(int16_t)word(p,a+2)));
        return (uint16_t)v;
    }
    default:fault(p,BAD_API,ne_imports[api].ordinal);return 0;
    }
}
