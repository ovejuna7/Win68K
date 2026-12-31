#ifndef WINFILE_H
#define WINFILE_H
#include "fs.h"
#include "desktop.h"
enum { IDD_NAME, IDD_SIZE, IDD_TYPE, SORT_COUNT };
enum { SPEED_MIN=20, SPEED_NORMAL=100, SPEED_MAX=200 };
enum { DESKTOP, FILES, DOS, VIEW, PROGMAN, SOLITAIRE, CALCULATOR, NOTEPAD, GUEST, WIN16, WIN16_SECOND };
enum { K_UP=1, K_DOWN=2, K_ESC=27, K_BACK=8, K_RETURN=13 };
typedef struct {
    Volume disks[4];
    Entry items[MAX_FILES],*order[MAX_FILES],path[MAX_DEPTH];
    int count,drive,depth,selected,sort,mode,first;
    const char *status;
    unsigned sensitivity,actions;
} Browser;
extern Browser app;
void SortDirList(Entry *items,int count,Entry **order,int sort);
void start_files(void);
void readme(void);
Box files_event(int key,int x,int y);
void paint_files(Surface *s,Box dirty);
void console_paint(Surface *s,Box dirty);
Box console_line(void);
void console_key(int key);
void console_start(void);
void navigate(int drive);
void enter_dir(const Entry *e);
const char *send_file(const Entry *,int drive,const char *name);
void decimal(char *,unsigned);
#endif
