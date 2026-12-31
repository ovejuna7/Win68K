#ifndef WIN68K_DISPLAY_H
#define WIN68K_DISPLAY_H
#include "desktop.h"

/* The adapter supplies video memory with the same format as the desktop.
   Both row strides may include independent padding. */
typedef struct {
    Surface video;
    Box cursor, outline;
    unsigned written;
    const uint8_t *pointer; /* optional 32x32 Windows monochrome AND/XOR planes */
} Display;

int display_init(Display *v, Surface video, Surface scene);
void present(Display *v, Surface scene, Box dirty, int x, int y, int visible, Box outline);
#endif
