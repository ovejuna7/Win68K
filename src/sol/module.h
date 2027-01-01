#ifndef SOL_MODULE_H
#define SOL_MODULE_H
#include "desktop.h"
typedef struct {
    Surface *screen;
    const uint8_t *resources;
    unsigned ticks;
    int key,x,y,pressed,clicked,moved,enter,exit;
    Box dirty,outline;
    volatile unsigned *trace;
    int resume;
} SolFrame;
typedef void (*SolEntry)(SolFrame *);
int sol_load(void);
void sol_frame(SolFrame *);
#endif
