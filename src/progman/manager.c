/* Native Program Manager command routing, group windows and program items.
   Events are ADB edges. No DOS command or file is ever executed on the host. */
#include "pm.h"
#include "../core/se30_layout.h"
#include "ui.h"
#include "module.h"
#pragma GCC optimize ("Os")
static int clamp(int x,int lo,int hi) { return x<lo?lo:x>hi?hi:x; }

static Group *active(void) { return &pm.g[pm.active]; }
static int has_item(void) {
    return active()->show!=MINIMIZED&&pm.selected>=0&&pm.selected<active()->count;
}
static void error(const char *msg) { pm.dialog=ERROR_MSG; pm.error=msg; }
static void store(void) {
    pm_save();
    if(pm.ioerror) error("Could not save the group files. Check drive C.");
}
Box pm_box(int id) {
    Group *g=pm.g+id;
    if(g->show==MINIMIZED) {
        int pos=0;
        for(int i=0;i<id;i++) if(pm.g[i].show==MINIMIZED) pos++;
        return (Box){8+82*pos,276,82,61};
    }
    int d=pm.inset;
    if(g->show==MAXIMIZED) return (Box){1+d,38+d,510-2*d,303-2*d};
    Box b=g->box;
    if(d) {
        b.w=clamp(b.w,130,510-2*d); b.h=clamp(b.h,80,302-2*d);
        b.x=clamp(b.x,1+d,511-d-b.w);
        b.y=clamp(b.y,39+d,341-d-b.h);
    }
    return b;
}
Box pm_item(int id,int i) {
    Box b=pm_box(id);
    Item *it=pm.g[id].item+i;
    int dx=0,dy=0;
    if(id==pm.active&&has_item()) {
        Item *a=active()->item+pm.selected;
        dx=clamp(a->x+70-(b.w-10),0,a->x);
        dy=clamp(a->y+51-(b.h-27),0,a->y);
    }
    return (Box){b.x+5+it->x-dx,b.y+22+it->y-dy,32,32};
}
static int target(int x,int y) {
    for(int j=GROUPS-1;j>=0;j--) {
        int id=pm.order[j];
        if(pm.g[id].show&&inside(pm_box(id),x,y)) return id;
    }
    return -1;
}
static void focus(int id) {
    int i=0;
    while(i<GROUPS-1&&pm.order[i]!=id) i++;
    for(;i<GROUPS-1;i++) pm.order[i]=pm.order[i+1];
    pm.order[GROUPS-1]=id;
    if(pm.active!=id) pm.selected=pm.g[id].count?0:-1;
    pm.active=id;
}
static void arrange(Group *g) {
    int w=g->show==MAXIMIZED?500:g->box.w-10;
    int cols=clamp(w/96,1,ITEMS);
    for(int j=0;j<g->count;j++) {
        g->item[j].x=(j%cols)*w/cols+w/(2*cols)-16;
        g->item[j].y=10+62*(j/cols);
    }
}
static void show(int how) {
    Group *g=active();
    g->show=how;
    if(how!=MINIMIZED&&g->count&&pm.selected<0) pm.selected=0;
    if(pm.autoarrange) arrange(g);
    if(pm.save) store();
}
static int next_group(int id,int dir) {
    for(int j=0;j<GROUPS;j++) {
        id=(id+dir+GROUPS)%GROUPS;
        if(pm.g[id].show) return id;
    }
    return pm.active;
}
static void layout(int tile) {
    int n=0,j=0;
    for(int i=0;i<GROUPS;i++) n+=pm.g[i].show>=1&&pm.g[i].show!=MINIMIZED;
    for(int i=0;i<GROUPS;i++) {
        Group *g=pm.g+pm.order[i];
        if(!g->show||g->show==MINIMIZED) continue;
        g->show=NORMAL;
        int cols=n>=3?2:1,rows=(n+cols-1)/cols,w=506/cols,h=298/rows;
        g->box=tile?(Box){3+w*(j%cols),40+h*(j/cols),w,h}:
                    (Box){8+20*j,43+20*j,386,180};
        if(pm.autoarrange) arrange(g);
        j++;
    }
    if(pm.save) store();
}
static void remove_item(Group *g,int n) {
    g->count--;
    for(int j=n;j<g->count;j++) g->item[j]=g->item[j+1];
    pm.selected=g->count?0:-1;
}
static void transfer(int id,int copy,int x,int y) {
    if(id<0||!has_item()) return;
    Group *src=active(),*dst=pm.g+id;
    if((src!=dst||copy)&&dst->count>=ITEMS) { error("That group is full."); return; }
    Item it=src->item[pm.selected];
    if(!copy) remove_item(src,pm.selected);
    int i=dst->count++;
    dst->item[i]=it;
    if(pm.autoarrange||dst->show==MINIMIZED||x<0) arrange(dst);
    else {
        Box b=pm_box(id);
        dst->item[i].x=clamp(x-b.x-21,0,b.w-42);
        dst->item[i].y=clamp(y-b.y-38,0,b.h-64);
    }
    if(src!=dst&&pm.autoarrange) arrange(src);
    if(dst->show!=MINIMIZED) { focus(id); pm.selected=i; }
    store();
}
static void launch(int program,const char *path) {
    if(program<0) { error("Cannot find this program."); return; }
    if(program==CONTROL) {
        pm.dialog=MOUSE; pm.originalSpeed=app.sensitivity; pm.speed=app.sensitivity;
        return;
    }
    pm.return_to_pm=1;
    pm.minimized=pm.minuse;
    if(program==WIN16_APP||program==CALC_APP||program==NOTE_APP) {
        int mode=program==WIN16_APP?WIN16:program==CALC_APP?CALCULATOR:NOTEPAD;
        if(!task_show(mode,path)) {
            pm.minimized=0;
            error("Cannot load the Windows executable.");
        }
    } else if(program==SOL_APP) {
        if(!sol_load()) { pm.minimized=0; error("Cannot load SOL.68K from C:\\WINDOWS"); return; }
        app.mode=SOLITAIRE;
    } else if(program==WINFILE) { navigate(SYSTEM); app.mode=FILES; ui_reset(); }
    else if(program==COMMAND) console_start();
    else if(program==README) { pm.return_to_pm=2; readme(); }
    else app.mode=DESKTOP;
}
static void open(void) {
    if(active()->show==MINIMIZED) show(NORMAL);
    else if(has_item()) {
        Item *it=active()->item+pm.selected;
        launch(it->program,pm_command(it));
    }
}
/* Snapshot StartUp, including executable paths, before the first launch. */
static Item startup[ITEMS];
static int pending,total;
static void next_startup(void) {
    if(pending<total) {
        pm.minimized=0;
        Item *it=startup+pending++;
        launch(it->program,pm_command(it));
    }
}
void pm_return(void) {
    pm.menu=pm.dialog=pm.drag=pm.return_to_pm=0;
    pm.outline=(Box){0}; pm.clickId=-1;
    app.mode=PROGMAN;
    next_startup();
}
static void new_object(int item,int editing) {
    Group *g=active();
    pm.editing=editing; pm.replace=editing; pm.field=0;
    pm.name[0]=pm.cmd[0]=0;
    if(item) {
        if(g->show==MINIMIZED) { error("Open a program group first."); return; }
        if(!editing&&g->count==ITEMS) { error("This group is full."); return; }
        if(editing&&has_item()) {
            Item *it=g->item+pm.selected;
            pm_copy(pm.name,it->name,24); pm_copy(pm.cmd,pm_command(it),31);
        }
        pm.dialog=ITEM;
    } else {
        int id=pm.active;
        if(!editing) {
            for(id=0;id<GROUPS&&pm.g[id].show;id++) {}
            if(id==GROUPS) { error("All six group slots are in use."); return; }
        } else pm_copy(pm.name,g->name,24);
        pm.choice=id; pm.dialog=GROUP;
    }
}
static void commit(void) {
    Group *g=active();
    int dialog=pm.dialog;
    pm.dialog=0;
    switch(dialog) {
    case NEW: new_object(pm.choice,0); return;
    case GROUP: {
        if(!*pm.name) { error("Enter a group description."); return; }
        for(int i=0;i<GROUPS;i++) if(pm.g[i].show&&i!=pm.choice&&!compare(pm.name,pm.g[i].name)) {
            error("That group already exists."); return;
        }
        Group *dst=pm.g+pm.choice;
        if(!pm.editing) *dst=(Group){.box={59,115,385,153},.show=NORMAL};
        pm_copy(dst->name,pm.name,24);
        focus(pm.choice); pm.selected=-1;
        break;
    }
    case ITEM: {
        int program=pm_program(pm.cmd);
        if(program<0) { error("Unknown command. Try WINFILE or COMMAND."); return; }
        if(!pm.editing) pm.selected=g->count++;
        Item *it=g->item+pm.selected;
        it->program=program; pm_copy(it->path,pm.cmd,31);
        pm_copy(it->name,*pm.name?pm.name:pm_command(it),24);
        if(!pm.editing) arrange(g);
        break;
    }
    case RUN: launch(pm_program(pm.cmd),pm.cmd); return;
    case MOVE_ITEM: case COPY: transfer(pm.choice,dialog==COPY,-1,0); return;
    case MOUSE: app.sensitivity=pm.speed; break;
    case DELETE_OBJECT:
        if(has_item()) { remove_item(g,pm.selected); if(pm.autoarrange) arrange(g); }
        else {
            int id=next_group(pm.active,1);
            if(id==pm.active) { error("Keep at least one group."); return; }
            *g=(Group){0}; focus(id);
        }
        break;
    case EXIT_PM: launch(COMMAND,0); return;
    default: return;
    }
    store();
}
static void command(int menu,int n) {
    pm.menu=0; pm.clickId=-1;
    if(n<0) return;
    if(menu>=SHELL_MENU) {
        if(menu==GROUP_MENU) {
            if(n==0) show(pm_restorable()?NORMAL:MAXIMIZED);
            else if(n==1||n==3) show(MINIMIZED);
            else if(n==4) {
                focus(next_group(pm.active,1));
                if(active()->show==MINIMIZED) show(NORMAL);
            }
        } else if(n==0) pm.inset=8-pm.inset;
        else if(n==1) pm.minimized=1;
        else if(n==3) pm.dialog=EXIT_PM;
        return;
    }
    if(menu==1) switch(n) {
    case 0: pm.dialog=NEW; pm.choice=active()->show!=MINIMIZED; break;
    case 1: open(); break;
    case 2: case 3:
        if(!has_item()) { error("Select a program item."); break; }
        pm.dialog=n==2?MOVE_ITEM:COPY; pm.choice=next_group(pm.active,1); break;
    case 4:
        pm.dialog=DELETE_OBJECT;
        pm_copy(pm.name,has_item()?active()->item[pm.selected].name:active()->name,24);
        break;
    case 5: new_object(has_item(),1); break;
    case 7: pm.dialog=RUN; pm.cmd[0]=0; pm.replace=0; break;
    case 9: pm.dialog=EXIT_PM; break;
    } else if(menu==2) {
        if(!n) { pm.autoarrange^=1; if(pm.autoarrange) arrange(active()); }
        if(n==1) pm.minuse^=1;
        if(n==2) pm.save^=1;
        store();
    } else if(menu==3) {
        if(n<2) layout(n);
        else if(n==2) { arrange(active()); store(); }
        else for(int i=0;i<GROUPS;i++) if(pm.g[i].show&&--n==3) {
            focus(i);
            if(active()->show==MINIMIZED) show(NORMAL);
            break;
        }
    } else pm.dialog=n==0?HELP:ABOUT;
}
static int istext(void) { return pm.dialog==GROUP||pm.dialog==ITEM||pm.dialog==RUN; }
static int slider_value(int x) {
    return SPEED_MIN+(clamp(x-169,0,216)*(SPEED_MAX-SPEED_MIN)+108)/216;
}
static void pm_modal(int key,int x,int y,int down) {
    int single=pm.dialog==ABOUT||pm.dialog==HELP||pm.dialog==ERROR_MSG;
    if(key==K_ESC||(down&&((!single&&x>=266&&x<345&&y>=206&&y<230)||(x<103&&x>82&&y>=93&&y<111)))) {
        if(pm.dialog==MOUSE) {app.sensitivity=pm.originalSpeed;pm.drag=0;}
        pm.dialog=0; return;
    }
    if(key==K_RETURN||(down&&y>=206&&y<230&&x>=(single?217:167)&&x<(single?295:245))) { commit(); return; }
    int prev=key==LEFT_KEY||key==K_UP,next=key==RIGHT_KEY||key==K_DOWN||key==9;
    if(pm.dialog==NEW) {
        if(key=='g'||key=='G'||(down&&y>=125&&y<154)) pm.choice=0;
        if(key=='p'||key=='P'||(down&&y>=154&&y<188)) pm.choice=1;
        if(prev||next||key==' ') pm.choice^=1;
    } else if(pm.dialog==MOUSE) {
        if(down&&inside((Box){154,144,248,40},x,y)) {
            pm.drag=DRAG_SPEED;
            pm.speed=slider_value(x);
        }
        if(prev||next) {
            pm.speed=clamp(pm.speed+(prev?-10:10),SPEED_MIN,SPEED_MAX);
            app.sensitivity=pm.speed;
        }
    } else if(pm.dialog==MOVE_ITEM||pm.dialog==COPY) {
        if(down||prev||next) pm.choice=next_group(pm.choice,prev?-1:1);
    } else if(istext()) {
        if(pm.dialog==ITEM && (key==9||down)) {
            pm.field=down?y>=150:!pm.field; pm.replace=1; return;
        }
        int cmd=pm.dialog==RUN||(pm.dialog==ITEM&&pm.field);
        char *s=cmd?pm.cmd:pm.name;
        if(key==K_BACK||(key>=32&&key<127)) {
            if(pm.replace) { s[0]=0; pm.replace=0; }
            int n=pm_len(s);
            if(key==K_BACK) { if(n) s[n-1]=0; }
            else if(n<(cmd?31:24)) { s[n]=key; s[n+1]=0; }
        }
    }
}
static void select_menu(int m) { pm.menu=m; pm.line=0; pm.clickId=-1; }
static int keyboard(int k) {
    if(k>=ALT_FILE&&k<=ALT_HELP) { select_menu(k-ALT_FILE+1); return 1; }
    if(pm.menu) {
        int n=pm_menu_count();
        if(k==K_ESC) pm.menu=0;
        else if(k==K_RETURN) command(pm.menu,pm.line);
        else if(k==LEFT_KEY||k==RIGHT_KEY) select_menu(1+(pm.menu+(k==LEFT_KEY?2:0))%4);
        else if(k==K_UP||k==K_DOWN) {
            do { pm.line=(pm.line+(k==K_UP?n-1:1))%n; }
            while((pm.menu!=3||pm.line<4)&&!menu_lines[pm.menu-1][pm.line][0]);
        } else {
            const char *accel=((const char *[]){"NOMCDP R X","AMS","CTA","C A",
                pm_restorable()?"RN C":"XN C",pm_restorable()?"RN CT":"XN CT"})[pm.menu-1];
            for(int i=0;accel[i];i++) if(k!=' '&&upper(k)==accel[i]) { command(pm.menu,i); break; }
        }
        return 1;
    }
    int c=upper(k);
    if(k==K_RETURN) open();
    else if(k==9) focus(next_group(pm.active,1));
    else if(c=='F') select_menu(1);
    else if(c=='W') select_menu(3);
    else if(c=='O') select_menu(2);
    else if(c=='H') select_menu(4);
    else if(c=='N') command(1,0);
    else if(k==F7_KEY||k==F8_KEY) command(1,k==F7_KEY?2:3);
    else if(k==PROPERTIES) command(1,5);
    else if(k==TILE_KEY||k==CASCADE_KEY) layout(k==TILE_KEY);
    else if(k==DELETE_KEY||k==K_BACK) command(1,4);
    else if(k==K_ESC) pm.selected=-1;
    else if(k==LEFT_KEY||k==RIGHT_KEY||k==K_UP||k==K_DOWN) {
        if(active()->show==MINIMIZED) focus(next_group(pm.active,k==LEFT_KEY?-1:1));
        else if(active()->count) {
            int n=active()->count;
            pm.selected=(pm.selected+n+((k==LEFT_KEY||k==K_UP)?-1:1))%n;
        }
    } else return 0;
    return 1;
}
static int menu_at(int x) { return x>=452-pm.inset?4:x<45+pm.inset?1:x<119+pm.inset?2:x<192+pm.inset?3:0; }
static int line_at(int x,int y) {
    Box b=pm_menu_box();
    if(!inside(b,x,y)||y<b.y+2) return -1;
    int n=(y-b.y-2)/17;
    if(n>=pm_menu_count() || ((pm.menu!=3||n<4)&&!menu_lines[pm.menu-1][n][0])) return -1;
    return n;
}
static void press(int x,int y,unsigned ticks) {
    int d=pm.inset;
    if(x<d||y<d||x>=512-d||y>=342-d) return;
    if(y<18+d) {
        if(x<20+d) { select_menu(SHELL_MENU); pm.clickTime=ticks; }
        else if(x>=494-d) pm.inset=8-d;
        else if(x>=477-d) { pm.minimized=1; pm.clickId=-1; }
        return;
    }
    if(y<37+d) { select_menu(menu_at(x)); return; }
    int id=target(x,y);
    if(id<0) { pm.selected=-1; pm.clickId=-1; return; }
    focus(id);
    Group *g=active();
    Box b=pm_box(id);
    int u=x-b.x,v=y-b.y,kind=id*16;
    pm.mouseX=x; pm.mouseY=y; pm.dragged=0;
    if(g->show!=MINIMIZED) {
        if(u<4||v<4||u>=b.w-4||v>=b.h-4) {
            if(g->show==NORMAL) pm.drag=SIZE_WINDOW;
            pm.clickId=-1; return;
        }
        if(v<22) {
            if(u<23) { select_menu(GROUP_MENU); pm.clickTime=ticks; return; }
            if(u>=b.w-22) { show(g->show==MAXIMIZED?NORMAL:MAXIMIZED); return; }
            if(u>=b.w-39) { show(MINIMIZED); return; }
            if(g->show==NORMAL) pm.drag=DRAG_WINDOW;
        } else {
            pm.selected=-1;
            for(int i=g->count-1;i>=0;i--) {
                Box a=pm_item(id,i);
                if(inside((Box){a.x-30,a.y,92,52},x,y)) {
                    pm.selected=i; kind+=i+1; pm.drag=DRAG_ITEM; break;
                }
            }
            if(pm.selected<0) { pm.clickId=-1; return; }
        }
    }
    if(kind==pm.clickId&&ticks-pm.clickTime<36) {
        pm.clickId=-1; pm.drag=0;
        if(g->show==MINIMIZED||kind%16) open();
        else show(g->show==MAXIMIZED?NORMAL:MAXIMIZED);
    } else { pm.clickTime=ticks; pm.clickId=kind; }
}
static void motion(int x,int y) {
    int dx=x-pm.mouseX,dy=y-pm.mouseY;
    if(!pm.dragged&&dx<3&&dx>-3&&dy<3&&dy>-3) return;
    pm.dragged=1; pm.clickId=-1;
    Box a=pm_box(pm.active);
    if(pm.drag==DRAG_ITEM) a=(Box){x-16,y-16,32,32};
    else if(pm.drag==DRAG_WINDOW) {
        a.x=clamp(a.x+dx,1,511-a.w); a.y=clamp(a.y+dy,39,341-a.h);
    } else {
        int left=pm.mouseX<a.x+5,top=pm.mouseY<a.y+5;
        if(left) { int nx=clamp(a.x+dx,1,a.x+a.w-130); a.w+=a.x-nx; a.x=nx; }
        else if(pm.mouseX>=a.x+a.w-5) a.w=clamp(a.w+dx,130,511-a.x);
        if(top) { int ny=clamp(a.y+dy,39,a.y+a.h-80); a.h+=a.y-ny; a.y=ny; }
        else if(pm.mouseY>=a.y+a.h-5) a.h=clamp(a.h+dy,80,341-a.y);
    }
    pm.outline=a;
}
int pm_event(int key,int x,int y,int pressed,int clicked,unsigned ticks) {
    int down=pressed&&clicked;
    if(key||down) app.actions++;
    if(pm.minimized) {
        if(key==K_RETURN||key==K_ESC) pm.minimized=0;
        if(down&&x<107&&y>269) {
            if(pm.clickId==100&&ticks-pm.clickTime<36) pm.minimized=0;
            pm.clickTime=ticks; pm.clickId=100;
        }
        return key||down;
    }
    if(pm.dialog) {
        if(pm.drag==DRAG_SPEED&&key!=K_ESC) {
            int old=pm.speed;
            pm.speed=slider_value(x);
            /* Change the gain on release so the thumb follows the hand
               at the original speed throughout a drag. */
            if(!pressed) {pm.drag=0;app.sensitivity=pm.speed;}
            return pm.speed!=old;
        }
        if(!key&&!down) return 0;
        pm_modal(key,x,y,down);
        if(!pm.dialog&&app.mode==PROGMAN) next_startup();
        return 1;
    }
    if(pm.drag) {
        if(key!=K_ESC&&pressed) { motion(x,y); return 0; }
        if(pm.dragged&&key!=K_ESC) {
            if(pm.drag==DRAG_ITEM) transfer(target(x,y),0,x,y);
            else {
                active()->box=pm.outline;
                if(pm.drag==SIZE_WINDOW&&pm.autoarrange) arrange(active());
                if(pm.save) store();
            }
        }
        pm.drag=0; pm.outline=(Box){0};
        return pm.dragged;
    }
    if(key) return keyboard(key);
    if(pm.menu) {
        if(pm.menu>=SHELL_MENU) {
            Box b=pm_box(pm.active);
            Box control=pm.menu==GROUP_MENU?(Box){b.x+4,b.y+4,19,18}:
                (Box){pm.inset,pm.inset,20,18};
            if(down&&inside(control,x,y)) {
                command(pm.menu,ticks-pm.clickTime<36?3:-1);
                return 1;
            }
        } else if(y>=18+pm.inset&&y<37+pm.inset&&menu_at(x)) {
            int m=menu_at(x);
            if(m!=pm.menu||down) { select_menu(m==pm.menu?0:m); return 1; }
            return 0;
        }
        int line=line_at(x,y);
        if(down||(clicked&&line>=0)) { command(pm.menu,line); return 1; }
        if(line>=0&&line!=pm.line) { pm.line=line; return 1; }
        return 0;
    }
    if(down) {
        int old=pm.active,selection=pm.selected;
        press(x,y,ticks);
        if(pm.drag&&old==pm.active&&selection==pm.selected) return 0;
        return 1;
    }
    return 0;
}
void pm_trace(volatile unsigned *s) {
    s[18]=pm.active; s[19]=active()->show; s[20]=active()->count;
    s[21]=pm.menu; s[22]=pm.dialog; s[23]=pm.selected;
    s[24]=pm.ioerror; s[25]=pm.resources&&art[4];
    s[26]=pm.drag; s[27]=pm.choice;
    s[28]=pm.minimized; s[29]=pm.inset;
}
extern unsigned rom_ticks(void);
extern void wait_input(void);
void pm_init(Display *d,Surface *scene) {
    unsigned until=0;
    int ok=1;
    for(int i=0;i<20;i++) if(disk_io(1,SE30_ART+i,art+512*i,0)) ok=0;
    pm.resources=ok&&art[0]=='P'&&art[1]=='M'&&art[2]=='3'&&art[3]=='1';
    if(pm.resources) {
        /* The scene stays off screen until all 43 reads succeed. */
        uint8_t sector[512];
        for(int i=0;i<43;i++) {
            if(disk_io(1,SE30_ART+20+i,sector,0)) {ok=0;break;}
            for(int j=0;j<(i==42?384:512);j++) {
                int off=512*i+j;
                if(scene->depth==1) scene->pixels[off]=sector[j];
                else for(int b=0;b<8;b++) scene->pixels[8*off+b]=(sector[j]&(128>>b))?INK:WHITE;
            }
        }
        if(ok) {
            present(d,*scene,(Box){0,0,512,342},0,0,0,(Box){0});
            until=rom_ticks()+92;
            *(volatile unsigned *)SE30_TRACE=0x5736384c;
        }
        d->pointer=art[4]?art+BUTTONS+512:0;
    }
    start_files();
    pm_load();
    if(!pm.ioerror) for(int i=0;i<GROUPS;i++) {
        Group *g=pm.g+i;
        if(!g->show||compare(g->name,"StartUp")) continue;
        for(int j=0;j<g->count;j++) startup[total++]=g->item[j];
        break;
    }
    pm_return();
    if(pm.ioerror) error("Cannot load group files. Settings are read only.");
    if(until) while((int)(rom_ticks()-until)<0) wait_input();
}
