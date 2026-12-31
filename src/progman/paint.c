/* Program Manager display. Rectangles and bitmap glyphs are clipped to each
   group client. Keep the original one-plane bitmaps at their native size. */
#include "pm.h"
#pragma GCC optimize ("Os")
static Surface *screen;
static const Box full={0,0,512,342};
static Box clip;
static const char *const bars[]={"File","Options","Window","Help"};
const int menu_x[4]={2,45,119,452};
const int menu_w[4]={194,191,169,221};
static const char *const file[]={"New...","Open","Move...","Copy...","Delete","Properties...","","Run...","","Exit Windows..."};
static const char *const options[]={"Auto Arrange","Minimize on Use","Save Settings on Exit"};
static const char *const windows[]={"Cascade","Tile","Arrange Icons",""};
static const char *const help[]={"Contents","","About Program Manager..."};
static const char *const controls[]={"Maximize","Minimize","","Close","Next"};
const char *const *const menu_lines[6]={file,options,windows,help,controls,controls};
static const char *const shortcuts[]={"","Enter","F7","F8","Del","Alt+Enter"};
static const char *const captions[]={"","New Program Object","Program Group Properties",
    "Program Item Properties","Run","Confirm Delete","Move Program Item","Copy Program Item",
    "Mouse","About Program Manager","Program Manager Help","Program Manager","Exit Windows"};
int pm_menu_count(void) {
    if(pm.menu>=SHELL_MENU) return pm.menu==GROUP_MENU?5:4;
    if(pm.menu==1) return 10;
    if(pm.menu!=3) return 3;
    int n=4;
    for(int i=0;i<GROUPS;i++) if(pm.g[i].show) n++;
    return n;
}
static void rect(int x,int y,int w,int h,int c) {
    fill(screen,clip,(Box){x,y,w,h},c);
}
static void frame(Box b,int bg) {
    rect(b.x,b.y,b.w,b.h,INK);
    rect(b.x+1,b.y+1,b.w-2,b.h-2,bg);
}
static void pixel(int x,int y,int c) {
    if(x<clip.x||x>=clip.x+clip.w||y<clip.y||y>=clip.y+clip.h) return;
    uint8_t *p=screen->pixels+screen->stride*y;
    if(screen->depth==8) p[x]=c;
    else if(c==INK||c==NAVY) p[x>>3]|=128>>(x&7);
    else p[x>>3]&=~(128>>(x&7));
}
static const uint8_t *glyph(int small,unsigned c) {
    return art+16+small*FONT+33*((c>=32&&c<127?c:63)-32);
}
/* The 68030 accepts unaligned longs. One masked operation per glyph row
   avoids touching every pixel separately. Keep a clipped and indexed path. */
#ifdef __m68k__
typedef uint32_t Bits __attribute__((__aligned__(1),__may_alias__));
static int direct(int x,int y,int w,int h) {
    return screen->depth==1&&x>=clip.x&&y>=clip.y&&x+w<=clip.x+clip.w&&
        y+h<=clip.y+clip.h&&((x+w-1)/8+4)<=screen->stride;
}
static void bitmap(int x,int y,const uint8_t *p,int rows,int step,int w,int inverse,const uint8_t *mask) {
    uint8_t *dst=screen->pixels+y*screen->stride+(x>>3);
    int shift=16-(x&7);
    uint32_t range=(0xffffu<<(16-w)&65535)<<shift;
    for(int j=0;j<rows;j++,dst+=screen->stride,p+=step) {
        uint32_t bits=((uint32_t)p[0]*256+p[1])<<shift;
        uint32_t area=range;
        if(mask) {
            area&=~(((uint32_t)mask[0]*256+mask[1])<<shift);
            mask+=step;
        }
        Bits *row=(Bits *)dst;
        *row=(*row&~area)|((inverse?~bits:bits)&area);
    }
}
#endif
static int width(const char *p,int small) {
    int n=0;
    while(*p) { n+=pm.resources?*glyph(small,*p):6; p++; }
    return n;
}
static void text(int x,int y,const char *p,int c,int small) {
    if(!pm.resources) { label(screen,clip,x,y+3,p,c,1); return; }
    for(;*p;p++) {
        const uint8_t *g=glyph(small,*p);
#ifdef __m68k__
        if(direct(x,y,*g,small?13:16)) {
            uint8_t *dst=screen->pixels+y*screen->stride+(x>>3);
            int shift=16-(x&7);
            const uint8_t *src=g+1;
            for(int j=0;j<(small?13:16);j++,dst+=screen->stride,src+=2) {
                unsigned mask=((uint32_t)src[0]*256+src[1])<<shift;
                if(c==INK) *(Bits *)dst|=mask;
                else *(Bits *)dst&=~mask;
            }
            x+=*g;
            continue;
        }
#endif
        for(int j=0;j<(small?13:16);j++) {
            unsigned bits=g[1+j*2]*256+g[2+j*2];
            for(int i=0;i<g[0]&&bits;i++,bits=(bits<<1)&65535)
                if(bits&32768) pixel(x+i,y+j,c);
        }
        x+=*g;
    }
}
static void center(int x,int y,const char *p,int c,int small) {
    text(x-width(p,small)/2,y,p,c,small);
}
static void icon(int x,int y,int id,int selected) {
    if(!pm.resources) {
        frame((Box){x+2,y+2,28,28},WHITE);
        rect(x+3,y+3,26,5,INK);
        char n[2]={'1'+id,0}; center(x+16,y+11,n,INK,0);
        return;
    }
    const uint8_t *p=art+(id>=SOL_ICON?SOL_ART+(id-SOL_ICON)*256:ICONS+id*256);
#ifdef __m68k__
    if(direct(x,y,32,32)) {
        bitmap(x,y,p+128,32,4,16,!selected,p);
        bitmap(x+16,y,p+130,32,4,16,!selected,p+2);
        return;
    }
#endif
    for(int j=0;j<32;j++) for(int i=0;i<32;i++) {
        int n=j*4+i/8,m=128>>(i%8);
        if(!(p[n]&m)) pixel(x+i,y+j,((p[128+n]&m)!=0)^selected?WHITE:INK);
    }
}
static void button(int x,int y,int id) {
    const uint8_t *p=art+BUTTONS+128*id;
    if(!pm.resources) { rect(x+4,y+7,10,2,INK); return; }
#ifdef __m68k__
    if(direct(x,y,17,16)) {
        bitmap(x,y,p,16,8,16,1,0);
        bitmap(x+16,y,p+2,16,8,1,1,0);
        return;
    }
#endif
    for(int j=0;j<16;j++) for(int i=0;i<17;i++)
        pixel(x+i,y+j,p[j*8+i/8]&(128>>(i%8))?WHITE:INK);
}
static void title(Box b,const char *name,int active,int maximized,int controls) {
    int x=b.x+1,y=b.y+1,w=b.w-2;
    rect(x,y,w,16,active?NAVY:SILVER);
    rect(x,y+16,w,1,INK);
    button(x,y,3); rect(x+17,y,1,16,INK);
    if(controls) { button(x+w-34,y,0); button(x+w-17,y,maximized?2:1); }
    Box old=clip;
    clip=intersect(clip,(Box){x+19,y,w-(controls?55:22),16});
    center(x+w/2,y,name,active?WHITE:INK,0);
    clip=old;
}
/* The foreground applications share Program Manager's clipped glyph and
   caption routines, including the indexed-color fallback. */
/* A single minimize arrow for fixed-size applications. Notepad can
   also restore/maximize, using the same artwork as Program Manager. */
void ui_app_title(Box b,const char *s,int active,int zoom) {
    title(b,s,active,b.w==512,zoom);
    if(!zoom) {
        button(b.x+b.w-18,b.y+1,0);
        rect(b.x+b.w-19,b.y+1,1,16,INK);
    }
}
void ui_bind(Surface *s) { screen=s; clip=full; }
void ui_clip(Box b) { clip=intersect(full,b); }
void ui_text(int x,int y,const char *s,int c,int small) { text(x,y,s,c,small); }
int ui_width(const char *s,int small) { return width(s,small); }
void ui_title(Box b,const char *s,int controls) { title(b,s,1,1,controls); }
void ui_icon(int x,int y,int id) { icon(x,y,id,0); }
void ui_rect(int x,int y,int w,int h,int c) { rect(x,y,w,h,c); }
void ui_frame(Box b,int c) { frame(b,c); }
void ui_dot(int x,int y,int c) { pixel(x,y,c); }

static void caption(int x,int y,const char *name,int selected,int limit) {
    int w=width(name,1);
    char half[25];
    if(w>limit) {
        int split=0;
        for(int i=1;name[i];i++) if(name[i]==' ') split=i;
        if(split) {
            pm_copy(half,name,split);
            caption(x,y,half,selected,limit);
            caption(x,y+13,name+split+1,selected,limit);
            return;
        }
    }
    Box old=clip;
    clip=intersect(clip,(Box){x-limit/2-2,y,limit+4,14});
    rect(x-w/2-2,y,w+4,14,selected?NAVY:WHITE);
    center(x,y,name,selected?WHITE:INK,1);
    clip=old;
}
static void group(int id) {
    Group *g=pm.g+id;
    int active=id==pm.active&&app.mode==PROGMAN;
    Box b=pm_box(id);
    if(g->show==MINIMIZED) {
        icon(b.x+25,b.y,GROUP_ICON,active);
        caption(b.x+41,b.y+35,g->name,active,78);
        return;
    }
    frame(b,SILVER);
    Box inner={b.x+4,b.y+4,b.w-8,b.h-8};
    frame(inner,WHITE);
    title(inner,g->name,active,g->show==MAXIMIZED,1);
    for(int j=0;j<2;j++) {
        int x=j?b.x+b.w-22:b.x+21;
        int y=j?b.y+b.h-22:b.y+21;
        rect(x,b.y,1,4,INK); rect(x,b.y+b.h-4,1,4,INK);
        rect(b.x,y,4,1,INK); rect(b.x+b.w-4,y,4,1,INK);
    }
    clip=(Box){b.x+5,b.y+22,b.w-10,b.h-27};
    for(int i=0;i<g->count;i++) {
        Box p=pm_item(id,i);
        int selected=active&&pm.selected==i;
        icon(p.x,p.y,program_icon(g->item[i].program),selected);
        caption(p.x+16,p.y+35,g->item[i].name,selected,92);
    }
    clip=full;
}
int pm_restorable(void) {
    return pm.menu==GROUP_MENU?pm.g[pm.active].show==MAXIMIZED:!pm.inset;
}
Box pm_menu_box(void) {
    int id=pm.menu-1,h=pm_menu_count()*17+4;
    if(pm.menu==GROUP_MENU) {
        Box g=pm_box(pm.active);
        int x=g.x+5,y=g.y+22;
        if(x>361) x=361;
        if(y+h>339) y=g.y+4-h;
        return (Box){x,y,148,h};
    }
    if(pm.menu==SHELL_MENU) return (Box){1+pm.inset,18+pm.inset,148,h};
    int w=menu_w[id],x=id==3?510-w-pm.inset:menu_x[id]+pm.inset;
    return (Box){x,36+pm.inset,w,h};
}
static void menu(void) {
    Box b=pm_menu_box();
    int id=pm.menu-1,w=b.w,x=b.x,base=b.y;
    int n=pm_menu_count();
    rect(x+3,base+3,w,n*17+4,INK);
    frame((Box){x,base,w,n*17+4},WHITE);
    int k=0;
    for(int i=0;i<n;i++) {
        const char *s,*right="";
        int y=base+2+17*i,checked=0;
        if(id==2&&i>=4) {
            while(k<GROUPS&&!pm.g[k].show) k++;
            checked=k==pm.active;
            s=pm.g[k++].name;
        } else s=menu_lines[id][i];
        if(!*s) { rect(x+3,y+8,w-6,1,INK); continue; }
        if(pm.menu>=SHELL_MENU&&i==0&&pm_restorable()) s="Restore";
        if(id==0&&i<6) right=shortcuts[i];
        if(id==2&&i<2) right=i?"Shift+F4":"Shift+F5";
        if(id==1) checked=i==0?pm.autoarrange:i==1?pm.minuse:pm.save;
        int fg=pm.line==i?WHITE:INK;
        if(pm.line==i) rect(x+1,y,w-2,17,NAVY);
        if(checked) {
            for(int j=0;j<4;j++) rect(x+4+j,y+7+j,2,2,fg);
            for(int j=0;j<7;j++) rect(x+8+j,y+10-j,2,2,fg);
        }
        text(x+19,y,s,fg,0);
        text(x+w-width(right,0)-7,y,right,fg,0);
    }
}
Box pm_dialog(void) { return (Box){79,90,354,159}; }
static void push(int x,int y,const char *s,int def) {
    if(def) frame((Box){x-1,y-1,80,26},WHITE);
    frame((Box){x,y,78,24},SILVER);
    rect(x+1,y+22,76,1,INK);rect(x+76,y+1,1,22,INK);
    center(x+39,y+4,s,INK,0);
}
static void field(int row,const char *labeltext,const char *buf,int edit) {
    int y=122+row*31;
    text(94,y+2,labeltext,INK,1);
    frame((Box){185,y,230,20},WHITE);
    int w=width(buf,1),sel=edit&&pm.replace;
    if(sel) rect(188,y+2,w+2,16,NAVY);
    text(189,y+3,buf,sel?WHITE:INK,1);
    if(edit&&!sel) rect(189+w,y+2,1,16,INK);
}
static void edits(void) {
    if(pm.dialog==RUN) field(0,"Command Line:",pm.cmd,1);
    else if(pm.dialog==GROUP) field(0,"Description:",pm.name,1);
    else {
        field(0,"Description:",pm.name,!pm.field);
        field(1,"Command Line:",pm.cmd,pm.field);
    }
}
static void speed_slider(void) {
    char value[5];
    decimal(value,pm.speed);
    int n=pm_len(value); value[n]='%';value[n+1]=0;
    text(334,125,value,INK,0);
    rect(169,157,217,1,INK);
    int range=SPEED_MAX-SPEED_MIN;
    for(int i=0;i<=range;i+=10) rect(169+i*216/range,154,1,7,INK);
    frame((Box){164+((pm.speed-SPEED_MIN)*216+range/2)/range,150,11,15},WHITE);
}
static void dialog(void) {
    Box b=pm_dialog();
    rect(b.x+4,b.y+4,b.w,b.h,INK); frame(b,WHITE);
    frame((Box){82,93,348,153},WHITE);
    title((Box){82,93,348,153},captions[pm.dialog],1,0,0);
    int cancel=1;
    switch(pm.dialog) {
    case NEW:
        for(int i=0;i<2;i++) {
            int y=134+28*i;
            frame((Box){147,y,12,12},WHITE);
            if(pm.choice==i) rect(150,y+3,6,6,INK);
            text(169,y-2,i?"Program Item":"Program Group",INK,0);
        }
        break;
    case GROUP:
        edits();
        field(1,"Group File:",groupfiles[pm.choice],0);
        break;
    case ITEM:
        edits();
        text(95,181,"CLICK, CALC, NOTEPAD, WINFILE or a Win16 .EXE path",INK,1);
        break;
    case RUN: edits(); break;
    case DELETE_OBJECT:
        center(256,133,"Delete this object?",INK,0); center(256,162,pm.name,INK,0); break;
    case MOVE_ITEM: case COPY:
        text(100,128,"To Group:",INK,0);
        field(1,"",pm.g[pm.choice].name,0);
        text(101,180,"Click the group name or use the arrow keys to change.",INK,1);
        break;
    case MOUSE:
        icon(107,131,MOUSE_ICON,0);
        text(160,125,"Mouse Speed",INK,0);
        text(155,168,"Slow",INK,1); center(265,168,"100%",INK,1); text(374,168,"Fast",INK,1);
        speed_slider();
        break;
    case ABOUT:
        icon(99,131,PM_ICON,0); text(148,125,"Program Manager",INK,0);
        text(148,149,"Win68K   Version 0.5",INK,1);
        text(148,166,"Macintosh SE/30     Motorola 68030",INK,1);
        cancel=0; break;
    case HELP:
        text(99,122,"Double-click an icon to open a program or group.",INK,1);
        text(99,141,"Use File, New to create groups or program items.",INK,1);
        text(99,160,"Drag items between groups. Tab switches groups.",INK,1);
        text(99,179,"Command-period works like Esc. Type EXIT in DOS.",INK,1); cancel=0; break;
    case EXIT_PM: center(256,145,"Exit to DOS/68K?",INK,0); break;
    default: center(256,145,pm.error,INK,1); cancel=0;
    }
    push(cancel?167:217,206,"OK",1);
    if(cancel) push(266,206,"Cancel",0);
}
Box pm_repaint(Surface *s,int oldmenu,int olddialog) {
    screen=s; clip=full;
    if(pm.dialog&&pm.dialog==olddialog) {
        if(pm.dialog==MOUSE) {
            rect(334,125,70,16,WHITE);
            rect(164,150,227,15,WHITE);
            speed_slider();
            return (Box){164,125,240,40};
        }
        if(pm.dialog==GROUP||pm.dialog==ITEM||pm.dialog==RUN) {
            edits();
            return (Box){185,122,230,pm.dialog==ITEM?51:20};
        }
        dialog();
        return pm_dialog();
    }
    if(pm.menu&&oldmenu==pm.menu) {
        menu();
        return pm_menu_box();
    }
    pm_paint(s);
    return full;
}
void pm_base(Surface *s) {
    screen=s; clip=full;
    int d=pm.inset;
    if(pm.minimized||d) rect(0,0,512,342,TEAL);
    if(pm.minimized) {
        icon(38,273,PM_ICON,0);
        caption(54,308,"Program Manager",1,100);
        return;
    }
    Box shell={d,d,512-d*2,342-d*2};
    frame(shell,WHITE);
    title(shell,"Program Manager",app.mode==PROGMAN,!d,1);
    rect(1+d,36+d,510-d*2,1,INK);
    for(int i=0;i<4;i++) {
        int x=menu_x[i]+8+(i==3?-d:d),active=pm.menu==i+1,c=active?WHITE:INK;
        if(active) rect(x-8,18+d,width(bars[i],0)+16,18,NAVY);
        text(x,19+d,bars[i],c,0);
        rect(x,33+d,width((const char *[]){"F","O","W","H"}[i],0),1,c);
    }
    rect(1+d,37+d,510-2*d,304-2*d,TEAL);
    for(int i=0;i<GROUPS;i++) {
        int id=pm.order[i];
        if(pm.g[id].show) group(id);
    }
}
void pm_paint(Surface *s) {
    pm_base(s);
    pm_popups();
}
void pm_popups(void) {
    if(pm.menu) menu();
    if(pm.dialog) dialog();
}
