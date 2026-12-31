#ifndef UI_H
#define UI_H
#include "pm.h"
#include "sol_image.h"
enum { ALT=256, CTRL=512, SHIFTED=1024, FIXED=26*46, KEYS=FIXED+33*96 };
extern const uint8_t desk_art[];
extern unsigned rom_ticks(void);
extern char clipboard[16385];
extern int popup,modal;
typedef struct { const char *name; int x,w; const char *const *lines; } Menu;
#define SCREEN ((Box){0,0,512,342})
#define BOX(x,y,w,h) ((Box){x,y,w,h})
void ui_reset(void);
void ui_bind(Surface *);
void ui_clip(Box);
void ui_text(int,int,const char *,int,int);
int ui_width(const char *,int);
void ui_app_title(Box,const char *,int,int);
void ui_title(Box,const char *,int);
void ui_icon(int,int,int);
void ui_rect(int,int,int,int,int);
void ui_frame(Box,int);
void ui_dot(int,int,int);
void sprite(int,int,int,int,int,int,int,int);
void center(int,int,const char *,int,int);
void window(Box,const char *,const Menu *,int);
void dropdown(const Menu *,Box,int);
void dialog(Box,const char *);
void button(int,int,int,const char *,int);
int menus(const Menu *,Box,int,int,int);
int ui_key(int,int);
int inside(Box,int,int);
char *append(char *,const char *);
void scratch(char *,int,int);
void field(int,int,int,const char *,int);
void message(const char *,const char *,int);
extern Box calc_box,note_box;
void note_resize(Box b);
int task_has(int mode);
void task_close(int mode);
int task_show(int mode,const char *path);
int task_running(void);
int task_busy(void);
Box task_paint(Surface *s,int front);
int task_event(int key,int x,int y,int pressed,int clicked,unsigned ticks);
void calc_start(void);
void calc_event(int,int,int);
void calc_paint(void);
void note_start(int);
void note_event(int,int,int);
void note_paint(void);
const char *save_text(Volume *,const char *,const uint8_t *,unsigned,int);
#endif
