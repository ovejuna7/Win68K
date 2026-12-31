#include "desktop.h"
int smoke(void) {
    Desktop d;
    if(!desktop_init(&d,(Surface){(uint8_t *)0x100000,512,342,64,1})) return -1;
    desktop_paint(&d,1);
    for(int i=0;i<2;i++) {
        desktop_event(&d,DOWN,300,233);
        desktop_paint(&d,0);
        desktop_event(&d,UP,300,233);
        desktop_paint(&d,0);
    }
    desktop_event(&d,SPACE_DOWN,0,0);
    desktop_paint(&d,0);
    desktop_event(&d,SPACE_UP,0,0);
    desktop_paint(&d,0);
    return d.count;
}
