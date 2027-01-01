#ifndef GUEST_H
#define GUEST_H
#include "desktop.h"
#include "ne.h"
struct PC;
NE *guest_window(const char *path,int slot,struct PC *parent,unsigned show,unsigned *error);
unsigned task_exec(struct PC *parent,const char *command,unsigned show);
void guest_select(int slot);
void guest_drop(int slot);
int guest_ready(int slot,unsigned ticks);
int guest_waiting(void);
int guest_status(void);
int executable(const char *);
void guest_memory(void);
void guest_start(const char *,const char *);
Box guest_frame(Surface *,int,int,int,int,unsigned,volatile const uint8_t *);
int guest_cursor(void);
void console_emit(const char *);
#endif
