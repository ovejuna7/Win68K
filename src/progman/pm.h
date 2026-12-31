#ifndef PROGMAN_H
#define PROGMAN_H
#include "winfile.h"
#include "display.h"
enum { GROUPS=6, ITEMS=8, FONT=33*96, ICONS=16+2*FONT, BUTTONS=ICONS+8*256 };
enum { WINFILE, CONTROL, COMMAND, README, COUNT_APP, GROUP_ICON, PM_ICON, MOUSE_ICON };
enum { SOL_APP=5, CALC_APP, NOTE_APP, WIN16_APP, SOL_ICON=8, CALC_ICON=9, SOL_ART=BUTTONS+768 };
static inline int program_icon(int id) { return id==WIN16_APP?COUNT_APP:id==SOL_APP?SOL_ICON:id==CALC_APP?CALC_ICON:id==NOTE_APP?README:id; }
enum { UNUSED, NORMAL, MINIMIZED, MAXIMIZED };
enum { NONE, NEW, GROUP, ITEM, RUN, DELETE_OBJECT, MOVE_ITEM, COPY, MOUSE, ABOUT, HELP, ERROR_MSG, EXIT_PM };
enum { DRAG_WINDOW=1, SIZE_WINDOW, DRAG_ITEM, DRAG_SPEED };
enum { SHELL_MENU=5, GROUP_MENU=6 };
enum { LEFT_KEY=3,RIGHT_KEY=4,DELETE_KEY=5,F7_KEY=6,F8_KEY=7,PROPERTIES=10,
       TILE_KEY=11,CASCADE_KEY=12,ALT_FILE=14,ALT_OPTIONS,ALT_WINDOW,ALT_HELP };
typedef struct { int x,y,program; char name[25],path[32]; } Item;
typedef struct { Box box; int show,count; char name[25]; Item item[ITEMS]; } Group;
typedef struct {
    Group g[GROUPS];
    int active,selected,order[GROUPS],autoarrange,save,speed,minuse;
    unsigned originalSpeed;
    int menu,line,dialog,field,editing,choice,replace;
    char name[25],cmd[32];
    const char *error;
    int mouseX,mouseY,drag,dragged,clickId,minimized,inset;
    unsigned clickTime;
    Box outline;
    int resources,ioerror,return_to_pm;
} Manager;
extern Manager pm;
extern uint8_t art[20*512];
extern const char *const commands[];
extern const char *const groupfiles[];
void pm_load(void);
void pm_save(void);
int pm_program(const char *s);
const char *pm_command(const Item *it);
void pm_copy(char *to,const char *from,int n);
int pm_len(const char *s);
void pm_init(Display *display,Surface *scene);
void pm_paint(Surface *s);
void pm_base(Surface *s);
void pm_popups(void);
Box pm_repaint(Surface *s,int oldmenu,int olddialog);
int pm_event(int key,int x,int y,int pressed,int clicked,unsigned ticks);
void pm_trace(volatile unsigned *state);
void pm_return(void);
Box pm_box(int id);
Box pm_item(int id,int n);
Box pm_dialog(void);
int pm_menu_count(void);
extern const int menu_x[4];
extern const int menu_w[4];
extern const char *const *const menu_lines[6];
Box pm_menu_box(void);
int pm_restorable(void);
#endif
