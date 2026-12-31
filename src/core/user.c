#include "desktop.h"

static int inside(Box b,int x,int y) {
    return x>=b.x && y>=b.y && x<b.x+b.w && y<b.y+b.h;
}
static Box bounds(Desktop *d) { return (Box){0,0,d->screen.width,d->screen.height}; }
static Box button(Box w) { return (Box){w.x+51,w.y+79,76,24}; }
static Box icon(Box w) { return (Box){w.x+14,w.y+31,62,53}; }

static void damage(Desktop *d,Box b) {
    Box a=d->dirty;
    if(a.w) {
        int x=a.x<b.x?a.x:b.x,y=a.y<b.y?a.y:b.y;
        int r=a.x+a.w>b.x+b.w?a.x+a.w:b.x+b.w;
        int t=a.y+a.h>b.y+b.h?a.y+a.h:b.y+b.h;
        b=(Box){x,y,r-x,t-y};
    }
    d->dirty=intersect(bounds(d),b);
}
static void activate(Desktop *d,int id) {
    if(id==COUNTER) d->open=1;
    if(d->focus!=id) {
        damage(d,d->window[MAIN_GROUP]);
        damage(d,d->window[COUNTER]);
        d->focus=id;
    }
}

int desktop_init(Desktop *d,Surface s) {
    if(!s.pixels || s.width<320 || s.height<220 || s.width>2048 || s.height>1536 ||
       (s.depth!=1 && s.depth!=8) || s.stride<(s.width*s.depth+7)/8 || s.stride>8192)
        return 0;
    int x=(s.width-320)/2, y=(s.height-192)/2;
    d->screen=s;
    d->window[MAIN_GROUP]=(Box){x-12,y-6,248,151};
    d->window[COUNTER]=(Box){x+138,y+68,178,119};
    d->open=1; d->focus=COUNTER;
    d->count=d->pressed=d->capture=0;
    d->paints=0; d->dirty=bounds(d);
    return 1;
}

static void add(Desktop *d) {
    int old=d->count;
    d->count=(d->count+1)%10000;
    /* Cover both centered strings, including the 9999 to 0 transition. */
    int n=old>d->count?old:d->count;
    int half=n>=1000?36:n>=100?27:n>=10?18:9;
    Box w=d->window[COUNTER];
    damage(d,(Box){w.x+90-half,w.y+39,2*half,21});
}
Box drag_position(const Desktop *d,int x,int y) {
    Box w=d->window[d->focus];
    int nx=x-d->dx, ny=y-d->dy;
    w.x=nx<0?0:nx>d->screen.width-w.w?d->screen.width-w.w:nx;
    w.y=ny<0?0:ny>d->screen.height-w.h?d->screen.height-w.h:ny;
    return w;
}
void desktop_event(Desktop *d,int event,int x,int y) {
    Box *w=&d->window[d->focus];
    if(event==ESC_KEY) {
        if(d->pressed) damage(d,button(*w));
        d->capture=d->pressed=0;
        return;
    }
    if(d->capture==SPACE_HELD) {
        if(event==SPACE_UP) {
            d->capture=IDLE;
            d->pressed=0;
            damage(d,button(*w));
            add(d);
        }
        return;
    }
    if(d->capture) {
        if(event!=MOVE && event!=UP) return;
        if(d->capture==MOVE_TITLE) {
            Box pos=drag_position(d,x,y);
            if(pos.x!=w->x || pos.y!=w->y) {
                damage(d,*w);
                *w=pos;
                damage(d,*w);
            }
        } else {
            int was_pressed=d->pressed;
            d->pressed=inside(button(*w),x,y);
            if(event==UP && d->pressed) {
                d->capture=IDLE;
                d->pressed=0;
                add(d);
            }
            if(d->pressed!=was_pressed) damage(d,button(*w));
        }
        if(event==UP) d->capture=d->pressed=0;
        return;
    }
    if(event==TAB_KEY && d->open) activate(d,1-d->focus);
    if(event==SPACE_DOWN && d->focus==COUNTER) {
        d->capture=SPACE_HELD;
        d->pressed=1;
        damage(d,button(*w));
    }
    if(event==ENTER_KEY) {
        if(d->focus==COUNTER) add(d); else activate(d,COUNTER);
    }
    if(event!=DOWN) return;
    int id=d->focus;
    if(!inside(*w,x,y)) {
        id=1-id;
        if((id==COUNTER && !d->open) || !inside(d->window[id],x,y)) return;
        activate(d,id); w=&d->window[id];
    }
    if(y<w->y+21) {
        if(id==COUNTER && x<w->x+22) {
            d->open=0;
            activate(d,MAIN_GROUP);
        } else {
            d->capture=MOVE_TITLE; d->dx=x-w->x; d->dy=y-w->y;
        }
    } else if(id==MAIN_GROUP && inside(icon(*w),x,y)) activate(d,COUNTER);
    else if(id==COUNTER && inside(button(*w),x,y)) {
        d->capture=PUSH_ADD; d->pressed=1; damage(d,button(*w));
    }
}

static void frame(Surface *s,Box c,Box b,int body) {
    fill(s,c,b,INK);
    fill(s,c,(Box){b.x+1,b.y+1,b.w-2,b.h-2},body);
}
static void draw_number(Surface *s,Box c,Box b,int value) {
    char digits[5];
    int k=4;
    digits[k]=0;
    do { digits[--k]=(char)('0'+value%10); value/=10; } while(value);
    label(s,c,b.x+90-(4-k)*9,b.y+39,digits+k,NAVY,3);
}
static void dot(Surface *s,Box c,int x,int y,int fg) {
    if(!inside(c,x,y)) return;
    uint8_t *row=s->pixels+y*s->stride;
    if(s->depth==8) row[x]=(uint8_t)fg;
    else {
        uint8_t mask=(uint8_t)(128u>>(x&7));
        if(fg==WHITE) row[x>>3]&=(uint8_t)~mask;
        else row[x>>3]|=mask;
    }
}
static void draw_button(Desktop *d,Box c) {
    Surface *s=&d->screen;
    Box a=button(d->window[COUNTER]);
    frame(s,c,a,d->pressed?NAVY:SILVER);
    int fg=d->pressed?WHITE:INK;
    if(d->focus==COUNTER) {
        for(int i=4;i<a.w-4;i+=2) {
            dot(s,c,a.x+i,a.y+3,fg);
            dot(s,c,a.x+i,a.y+a.h-4,fg);
        }
        for(int j=3;j<a.h-3;j+=2) {
            dot(s,c,a.x+4,a.y+j,fg);
            dot(s,c,a.x+a.w-5,a.y+j,fg);
        }
    }
    label(s,c,a.x+30+d->pressed,a.y+8+d->pressed,"ADD",fg,1);
}
static void draw_window(Desktop *d,Box c,int id) {
    Surface *s=&d->screen;
    Box b=d->window[id];
    if(!intersect(c,b).w || !intersect(c,b).h) return;
    int x=b.x,y=b.y,active=d->focus==id;
    frame(s,c,b,SILVER);
    frame(s,c,(Box){x+3,y+3,b.w-6,b.h-6},id==COUNTER?SILVER:PAPER);
    frame(s,c,(Box){x+3,y+3,b.w-6,18},active?NAVY:SILVER);
    label(s,c,x+b.w/2-(id==COUNTER?21:12),y+9,id==COUNTER?"COUNTER":"MAIN",active?WHITE:INK,1);
    if(id==MAIN_GROUP) {
        Box a=icon(b);
        frame(s,c,(Box){a.x+16,a.y+2,30,33},SILVER);
        frame(s,c,(Box){a.x+20,a.y+6,22,10},PAPER);
        label(s,c,a.x+28,a.y+8,"0",INK,1);
        for(int j=0;j<2;j++) for(int i=0;i<3;i++)
            fill(s,c,(Box){a.x+21+7*i,a.y+19+7*j,5,4},NAVY);
        label(s,c,a.x+10,a.y+41,"COUNTER",INK,1);
        fill(s,c,(Box){x+4,y+b.h-24,b.w-8,20},SILVER);
        fill(s,c,(Box){x+4,y+b.h-24,b.w-8,1},INK);
        label(s,c,x+12,y+b.h-17,"1 PROGRAM",INK,1);
        return;
    }
    frame(s,c,(Box){x+3,y+3,19,18},SILVER);
    frame(s,c,(Box){x+7,y+10,11,4},WHITE);
    frame(s,c,(Box){x+17,y+31,144,38},PAPER);
    draw_number(s,c,b,d->count);
    draw_button(d,c);
}
void desktop_paint(Desktop *d,int full) {
    Box c=full?bounds(d):d->dirty;
    if(!c.w || !c.h) return;
    Box w=d->window[COUNTER];
    /* Frontmost controls are opaque. Repaint them without erasing the window. */
    if(d->focus==COUNTER && c.x>=w.x+51 && c.x+c.w<=w.x+127 &&
       c.y>=w.y+39 && c.y+c.h<=w.y+103) {
        if(c.y<w.y+60) {
            fill(&d->screen,c,(Box){w.x+54,w.y+39,72,21},PAPER);
            draw_number(&d->screen,c,w,d->count);
        }
        if(c.y+c.h>w.y+79) draw_button(d,c);
    } else {
        fill(&d->screen,c,c,TEAL);
        if(d->open) draw_window(d,c,1-d->focus);
        draw_window(d,c,d->focus);
    }
    d->dirty=(Box){0,0,0,0};
    d->paints++;
}
