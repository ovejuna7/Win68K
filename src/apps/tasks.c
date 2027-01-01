#include "../core/se30_layout.h"
/* Small desktop window stack. Application state stays with its owner.
   Program Manager is the background and owns its groups and popups. */
#include "ui.h"
#include "guest.h"
#include "pc.h"

static int order[4],count,dragging,dx,dy;
static unsigned minimized;
static NE *wins[2];
static char running_path[2][40];
static int guest_id(int id) {return id==WIN16||id==WIN16_SECOND;}
static NE *window_for(int id) {return wins[id-WIN16];}
static Box restored;

int task_has(int mode) {
    for(int i=0;i<count;i++) if(order[i]==mode) return 1;
    return 0;
}
int task_running(void) {
    return count&&(app.mode==PROGMAN||task_has(app.mode));
}
int task_busy(void) {
    if(!task_running()) return 0;
    unsigned ticks=rom_ticks();
    return guest_ready(0,ticks)||guest_ready(1,ticks);
}
static Box bounds(int id) {
    return guest_id(id)?window_for(id)->window:id==NOTEPAD?note_box:calc_box;
}
static Box icon_box(int id) {
    return BOX(430-82*(id==WIN16?0:id==WIN16_SECOND?3:id==CALCULATOR?1:2),286,82,54);
}
static void focus(int id) {
    ui_reset();
    pm.clickId=-1;
    app.mode=id;
    for(int j=0;j<2;j++) if(wins[j]) ne_activate(wins[j],id==WIN16+j);
    if(id==PROGMAN) return;
    if(guest_id(id)&&window_for(id)&&window_for(id)->mode==2) window_for(id)->mode=1;
    minimized&=~(1u<<id);
    int i=0;
    while(i<count&&order[i]!=id) i++;
    for(;i<count-1;i++) order[i]=order[i+1];
    order[count-1]=id;
}
static void fallback(void) {
    for(int i=count-1;i>=0;i--) if(!(minimized>>order[i]&1)) {
        focus(order[i]);return;
    }
    focus(PROGMAN);
}
void task_close(int id) {
    int i=0;
    while(i<count&&order[i]!=id) i++;
    if(i==count) {pm_return();return;}
    if(guest_id(id)) {wins[id-WIN16]=0;guest_drop(id-WIN16);}
    minimized&=~(1u<<id);
    count--;
    for(;i<count;i++) order[i]=order[i+1];
    if(!count) {
        /* The empty desktop skips task drawing. Publish the final state
           here so a completed launch cannot leave a phantom last task. */
        volatile unsigned *t=(volatile unsigned *)SE30_TRACE;
        t[70]=count;t[71]=minimized;t[72]=t[73]=t[75]=0;
        ui_reset();pm_return();
    }
    else if(app.mode==id) fallback();
}
static int pump(int id,int key,int x,int y,int down) {
    NE *win=window_for(id);
    guest_select(id-WIN16);
    /* The CPU can yield in the middle of a callback. Continue from the
       main loop until GetMessage sleeps, even without a new ADB edge. */
    guest_frame(0,key,x,y,down,0,0);
    int status=guest_status();
    if(status) {
        task_close(id);
        if(status!=DONE&&status!=ABORTED) {
            focus(PROGMAN);
            pm.dialog=ERROR_MSG;
            pm.error="The Windows application stopped with a fault.";
        }
        return 1;
    }
    if(win->mode==2) {
        minimized|=1u<<id;
        if(app.mode==id) fallback();
    } else minimized&=~(1u<<id);
    return win->dirty&&!win->painting;
}
static unsigned task_open(int id,const char *path,PC *parent,unsigned show) {
    if(!parent&&id==WIN16&&path&&(!compare(path,"CLICK")||!compare(path,"CLICK.EXE")))
        path="C:\\WINDOWS\\CLICK.EXE";
    if(id==WIN16) {
        if(wins[0]&&wins[1]) {
            if(!parent) for(int i=0;i<2;i++) if(path&&!compare(path,running_path[i])) {focus(WIN16+i);return 32;}
            return 8;
        }
        if(wins[0]) id=WIN16_SECOND;
    }
    if(task_has(id)) {
        focus(id);
        return 32;
    }
    if(count==4) return 8;
    if(guest_id(id)) {
        unsigned error;
        NE *win=wins[id-WIN16]=guest_window(path,id-WIN16,parent,show,&error);
        if(!win) return error;
        pm_copy(running_path[id-WIN16],path?path:win->path,39);
    } else if(id==CALCULATOR) calc_start();
    else if(id==NOTEPAD) {
        note_start(0);
        restored=BOX(172,168,330,162);
    } else return 0;
    order[count++]=id;
    focus(id);
    /* A child gets its first slice from the scheduler. Never enter its
       interpreter recursively from the caller's service frame. */
    if(parent) return 0xf001+id-WIN16;
    /* Reach the first paint without redrawing the shell between each
       startup slice. Longer startups yield to the normal event loop. */
    if(guest_id(id)) {
        for(int i=0;i<4&&window_for(id)&&guest_ready(id-WIN16,rom_ticks());i++) pump(id,0,-1,-1,0);
        if(id==WIN16_SECOND&&wins[1]&&wins[1]->window.w) {
            Box *b=&wins[1]->window;
            if(b->x+b->w+100<=512) b->x+=100;
            if(b->y+b->h+36<=342) b->y+=36;
        }
    }
    return 32;
}
int task_show(int id,const char *path) {return task_open(id,path,0,1)>=32;}
unsigned task_exec(PC *parent,const char *command,unsigned show) {
    unsigned result=task_open(WIN16,command,parent,show);
    guest_select(parent->ne.task-1);
    return result;
}

static void paint_win16(Surface *s,int id) {
    NE *win=window_for(id);
    Box b=win->window;
    if(!win->visible) return;
    ui_frame(b,SILVER);
    ui_app_title(b,win->title,ne_caption_active(win),0);
    Box client=BOX(b.x+4,b.y+20,b.w-8,b.h-24);
    ui_frame(BOX(client.x-1,client.y-1,client.w+2,client.h+2),WHITE);
    ui_clip(client);
    win->screen=*s;
    if(win->menu) {client.y+=16;client.h-=16;}
    ne_client(win,s,client);
    for(unsigned j=0;j<win->runs;j++)
        ui_text(client.x+win->run[j].x,client.y+win->run[j].y,win->run[j].text,INK,0);
    for(unsigned k=0;k<win->children;k++) {
        if(ne_child_hidden(win,k)) continue;
        if(ne_special(win,k,s,intersect(client,SCREEN))) continue;
        Box a=ne_control(win,k);
        const char *text=k?win->control[k].text:win->button;
        if(win->control[k].edit) {
            ui_frame(a,win->control[k].edit==3?SILVER:WHITE);ui_text(a.x+3,a.y+2,text,INK,0);continue;
        }
        char caption[sizeof win->button];
        int j=0,mark=-1,d=win->capture==(k?4+(int)k:1);
        for(int i=0;text[i];i++) {
            if(text[i]=='&') mark=j;
            else caption[j++]=text[i];
        }
        caption[j]=0;
        ui_frame(BOX(a.x-1,a.y-1,a.w+2,a.h+2),WHITE);
        ui_frame(a,WHITE);
        ui_rect(d?a.x+1:a.x+a.w-2,a.y+1,1,a.h-2,INK);
        ui_rect(a.x+1,d?a.y+1:a.y+a.h-2,a.w-2,1,INK);
        int x=a.x+(a.w-ui_width(caption,0))/2+d,y=a.y+(a.h-16)/2+d;
        ui_text(x,y,caption,INK,0);
        if(mark>=0&&mark<j) {
            char letter[]={caption[mark],0};
            caption[mark]=0;
            ui_rect(x+ui_width(caption,0),y+14,ui_width(letter,0),1,INK);
        }
    }
    ne_menu(win,s,SCREEN);
    ui_clip(SCREEN);
}
Box task_paint(Surface *s,int front) {
    if(!front) pm_base(s);
    volatile unsigned *t=(volatile unsigned *)SE30_TRACE;
    int menu=popup,dialog=modal;
    for(int i=front?count-1:0;i<count;i++) {
        int id=order[i];
        if(minimized>>id&1) continue;
        popup=id==app.mode?menu:0;
        modal=id==app.mode?dialog:0;
        Box b=bounds(id);
        ui_bind(s);
        if(!guest_id(id)||window_for(id)->visible) ui_rect(b.x+3,b.y+3,b.w,b.h,INK);
        if(id==CALCULATOR) calc_paint();
        if(id==NOTEPAD) note_paint();
        if(guest_id(id)) paint_win16(s,id);
    }
    for(int i=0;i<2;i++) if(wins[i]&&!wins[i]->painting) wins[i]->dirty=0;
    NE *win=wins[0];
    popup=menu;modal=dialog;
    ui_bind(s);
    if(!popup&&!modal) for(int i=0;i<count;i++) {
        int id=order[i];
        if(!(minimized>>id&1)) continue;
        Box b=icon_box(id);
        const char *name=guest_id(id)?window_for(id)->title:id==CALCULATOR?"Calculator":"Notepad";
        int icon=guest_id(id)?COUNT_APP:id==CALCULATOR?CALC_ICON:README;
        ui_icon(b.x+25,b.y,icon);
        ui_clip(b);
        int w=ui_width(name,1);
        ui_rect(b.x+39-w/2,b.y+34,w+4,14,WHITE);
        center(b.x+41,b.y+34,name,INK,1);
        ui_clip(SCREEN);
    }
    pm_popups();
    t[60]=popup;t[61]=modal;
    t[70]=count;t[71]=minimized;
    t[72]=win?win->window.x:0;t[73]=win?win->window.y:0;
    t[74]=note_box.w;t[75]=front;
    if(!front) return SCREEN;
    Box b=bounds(app.mode);
    b.w+=3;b.h+=3;
    return b;
}

static int clamp(int n,int max) {return n<0?0:n>max?max:n;}
static int motion(int x,int y,int down,int cancel) {
    Box b=bounds(dragging);
    b.x=clamp(x-dx,512-b.w);
    b.y=clamp(y-dy,342-b.h);
    if(!cancel&&down) {pm.outline=b;return 0;}
    if(!cancel) {
        if(guest_id(dragging)) window_for(dragging)->window=b;
        else if(dragging==NOTEPAD) note_box=b;
        else calc_box=b;
    }
    dragging=0;pm.outline=(Box){0};
    return 1;
}

static int hit(int x,int y) {
    for(int i=count-1;i>=0;i--) {
        int id=order[i];
        if((minimized>>id&1)&&inside(icon_box(id),x,y)) return id;
    }
    for(int i=count-1;i>=0;i--) {
        int id=order[i];
        if(minimized>>id&1) continue;
        if(guest_id(id)&&window_for(id)->menu_open) {
            NE *w=window_for(id);
            for(unsigned j=0;j<w->menu_count;j++)
                if(w->item[j].parent==w->menu_open&&inside(ne_item(w,j),x,y)) return id;
        }
        if(inside(bounds(id),x,y)) return id;
    }
    return PROGMAN;
}
static int dispatch(int k,int x,int y,int pressed,int clicked,unsigned ticks) {
    int down=pressed&&clicked;
    if(guest_id(app.mode)&&window_for(app.mode)->modal) {
        if(k||clicked) app.actions++;
        return pump(app.mode,k,x,y,pressed);
    }
    if(dragging) return motion(x,y,pressed,k==K_ESC||k==-1);
    for(int i=0;i<2;i++) if(wins[i]&&(wins[i]->pressed||wins[i]->captured)) {
        if(k) app.actions++;
        return pump(WIN16+i,k,x,y,pressed);
    }
    if(pm.menu||pm.dialog||pm.drag)
        return pm_event(k,x,y,pressed,clicked,ticks);
    if(!popup&&!modal) {
        if(k==(ALT|9)) {
            app.actions++;
            /* Rotate the backmost visible window to the front. */
            for(int i=0;i<count;i++) if(!(minimized>>order[i]&1)) {
                focus(order[i]==app.mode?PROGMAN:order[i]);return 1;
            }
            focus(order[0]);return 1;
        }
        if(down) {
            int id=hit(x,y);
            int changed=id!=app.mode;
            if(id==PROGMAN) {
                if(changed) focus(id);
                return pm_event(k,x,y,pressed,clicked,ticks)||changed;
            }
            app.actions++;
            int iconic=minimized>>id&1;
            focus(id);
            if(iconic) return 1;
            Box b=bounds(id);
            int u=x-b.x;
            if(y<b.y+18) {
                if(id==NOTEPAD&&u>=b.w-18) {
                    if(b.w==512) note_resize(restored);
                    else {restored=b;note_resize(SCREEN);}
                } else if(u>=b.w-(id==NOTEPAD?35:19)) {
                    if(guest_id(id)) window_for(id)->mode=2;
                    minimized|=1u<<id;fallback();
                } else if(u>=20) {
                    if(b.w<512) {dragging=id;dx=u;dy=y-b.y;}
                } else if(guest_id(id)) {
                    return pump(id,0,b.x+8,b.y+8,1)||changed;
                } else if(id==NOTEPAD) note_event(K_ESC,-1,-1);
                else task_close(id);
                return 1;
            }
            if(guest_id(id)) {pump(id,0,x,y,1);return 1;}
            if(id==NOTEPAD) note_event(0,x,y);
            else calc_event(0,x,y);
            return 1;
        }
    }
    if(app.mode==PROGMAN) return pm_event(k,x,y,pressed,clicked,ticks);
    if(!k&&!down) return 0;
    app.actions++;
    if(guest_id(app.mode)) return pump(app.mode,k,x,y,0);
    if(!down) x=y=-1;
    if(app.mode==NOTEPAD) note_event(k,x,y);
    else calc_event(k,x,y);
    return 1;
}
int task_event(int k,int x,int y,int pressed,int clicked,unsigned ticks) {
    /* An unobscured foreground window can repaint in place when only
       its contents changed. Never leave stale menus, shadows or icons. */
    NE *win=wins[0];
    int old=app.mode,front=!wins[1]&&old!=PROGMAN&&!popup&&!modal&&!minimized&&!dragging&&
        (!win||(win->visible&&!guest_ready(0,ticks)));
    Box before=front?bounds(old):SCREEN;
    int redraw=dispatch(k,x,y,pressed,clicked,ticks);
    for(int i=0;i<2;i++) if(wins[i]&&guest_ready(i,ticks)) {
        NE *w=wins[i];
        redraw|=pump(WIN16+i,0,w->mx,w->my,w->pressed);
        if(WIN16+i!=old) front=0;
    }
    if(redraw&&front&&old==app.mode&&!popup&&!modal&&!minimized&&!dragging&&
       (!wins[0]||wins[0]->visible)) {
        Box after=bounds(old);
        if(before.x==after.x&&before.y==after.y&&before.w==after.w&&before.h==after.h)
            return 2;
    }
    return redraw;
}
