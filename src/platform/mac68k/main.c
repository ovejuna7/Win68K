#include "desktop.h"
#include <stddef.h>
typedef struct { int16_t v,h; } Point;
typedef struct { int16_t top,left,bottom,right; } Rect;
typedef struct { uint8_t *bits; int16_t stride; Rect bounds; } Bitmap;
typedef struct {
    uint16_t what;
    uint32_t message,when;
    Point where;
    uint16_t modifiers;
} Event;
_Static_assert(sizeof(Event)==16 && offsetof(Bitmap,bounds)==6,"Toolbox packing");
extern uint8_t *new_pixels(void);
extern void free_pixels(void *p);
extern void *new_window(const Rect *,const unsigned char *);
extern void *front_window(void);
extern void next_event(Event *,int);
extern void copy_bits(Bitmap *,void *);
extern void set_port(void *),dispose_window(void *),select_window(void *);
extern void begin_update(void *),end_update(void *);
extern void get_mouse(Point *),to_local(Point *);
extern void get_keys(uint8_t *);
extern int where_click(Point *,void **);

void mac_main(void) {
    /* Leave space for the menu bar and border on the built-in display. */
    static const Rect bounds={24,4,338,508};
    static const unsigned char title[]={6,'W','i','n','6','8','K'};
    uint8_t *pixels=new_pixels();
    if(!pixels) return;
    void *w=new_window(&bounds,title);
    if(!w) { free_pixels(pixels); return; }
    Desktop d;
    Bitmap map={pixels,64,{0,0,314,504}};
    desktop_init(&d,(Surface){pixels,504,314,64,1});
    set_port(w);
    desktop_paint(&d,1);
    copy_bits(&map,w);
    for(;;) {
        Event e;
        next_event(&e,d.capture?1:30);
        set_port(w);
        if(e.what==6 && (void *)e.message==w) {
            begin_update(w); copy_bits(&map,w); end_update(w);
        } else if(e.what==3) {
            int key=e.message&255;
            if(key==27 || key=='q' || key=='Q') break;
            if(key==9) desktop_event(&d,TAB_KEY,0,0);
            if(key==13) desktop_event(&d,ENTER_KEY,0,0);
            if(key==32) desktop_event(&d,SPACE_DOWN,0,0);
        } else if(e.what==4 && (e.message&255)==32) {
            desktop_event(&d,SPACE_UP,0,0);
        } else if(e.what==1) {
            void *hit=0;
            if(where_click(&e.where,&hit)==3 && hit==w) {
                if(front_window()!=w) select_window(w);
                else {
                    to_local(&e.where);
                    desktop_event(&d,DOWN,e.where.h,e.where.v);
                }
            }
        } else if(e.what==2) {
            to_local(&e.where);
            desktop_event(&d,UP,e.where.h,e.where.v);
        } else if(e.what==0 && d.capture==SPACE_HELD) {
            /* A classic event mask can suppress key-up events. */
            uint8_t keys[16];
            get_keys(keys);
            if(!(keys[49/8] & (1u<<(49%8)))) desktop_event(&d,SPACE_UP,0,0);
        } else if(e.what==0 && d.capture) {
            Point p;
            get_mouse(&p);
            desktop_event(&d,MOVE,p.h,p.v);
        } else if(e.what==8 || e.what==15) {
            desktop_event(&d,ESC_KEY,0,0);
        }
        if(d.dirty.w) {
            desktop_paint(&d,0);
            copy_bits(&map,w);
        }
    }
    dispose_window(w);
    free_pixels(pixels);
}
