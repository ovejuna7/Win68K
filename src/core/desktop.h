#ifndef WIN68K_DESKTOP_H
#define WIN68K_DESKTOP_H
#include <stdint.h>

typedef struct { int x,y,w,h; } Box;
typedef struct {
    uint8_t *pixels;
    int width, height, stride, depth;
} Surface;
enum { PAPER, INK, NAVY, SILVER, TEAL, WHITE, SHADOW };
typedef struct {
    Surface screen;
    Box window[2], dirty;
    int focus, open, count, capture, dx, dy, pressed;
    unsigned paints;
} Desktop;
enum { MAIN_GROUP, COUNTER };
enum { IDLE, MOVE_TITLE, PUSH_ADD, SPACE_HELD };
enum { DOWN, MOVE, UP, ENTER_KEY, TAB_KEY, ESC_KEY, SPACE_DOWN, SPACE_UP };

int desktop_init(Desktop *, Surface);
void desktop_event(Desktop *, int event, int x, int y);
Box drag_position(const Desktop *,int x,int y);
void desktop_paint(Desktop *, int full);
Box intersect(Box a, Box b);
void fill(Surface *s, Box clip, Box r, int color);
void label(Surface *s, Box clip, int x, int y, const char *text, int color, int scale);
#endif
