#include "display.h"
#include "../../core/se30_layout.h"
#include "pm.h"
#include "ui.h"
#include "module.h"
#include "guest.h"
#ifdef WIN68K_MEMORY_TEST
#include "../../../tests/memory_target.h"
#endif
extern unsigned rom_ticks(void);
extern void wait_input(void);
extern void anchor_mouse(unsigned);

/* MAME often delivers a stream of single counts. Scale every ROM delta,
   retaining subpixel travel separately on each axis between interrupts. */
static int axis(int from,int to,int limit,int *carry) {
    int scaled=(to-from)*(int)app.sensitivity+*carry;
    int step=scaled/100,x=from+step;
    *carry=scaled-step*100;
    if((x<=0&&*carry<0)||(x>=limit-1&&*carry>0)) *carry=0;
    return x<0?0:x>=limit?limit-1:x;
}
static int keypress(volatile const uint8_t *keys) {
    static uint8_t last[16];
    static const char map[128]={
        'A','S','D','F','H','G','Z','X','C','V',0,'B','Q','W','E','R',
        'Y','T','1','2','3','4','6','5','=','9','7','-','8','0',']','O',
        'U','[','I','P',13,'L','J',39,'K',':','\\',',','/','N','M','.',
        9,' ',0,8,0,27,[59]=LEFT_KEY,[60]=RIGHT_KEY,[61]=K_DOWN,[62]=K_UP,
        [65]='.',[67]='*',[69]='+',[75]='/',[76]=13,[78]='-',
        [82]='0',[83]='1',[84]='2',[85]='3',[86]='4',[87]='5',[88]='6',[89]='7',[91]='8',[92]='9',
        [99]=19,[118]=TILE_KEY,[96]=CASCADE_KEY,[98]=F7_KEY,[100]=F8_KEY,[117]=DELETE_KEY,[120]=18,
        [123]=LEFT_KEY,[124]=RIGHT_KEY,[125]=K_DOWN,[126]=K_UP
    };
    for(int i=0;i<16;i++) {
        uint8_t b=keys[i],down=b&~last[i];
        if(app.mode==GUEST&&i==6&&((down&4)||((down&8)&&(b&128)))) { last[i]=b;return K_ESC; }
        if(b==last[i]) continue;
        last[i]=b;
        for(int j=0;down && j<8;j++,down>>=1)
            if((down&1)&&map[i*8+j]) {
                int c=map[i*8+j];
                /* Command-period substitutes for Escape on compact keyboards. */
                if(c=='.'&&(keys[6]&128)) return app.mode==GUEST||app.mode==WIN16||app.mode==WIN16_SECOND?-1:K_ESC;
                if(c==9&&(keys[7]&4)&&app.mode!=DESKTOP&&task_running()) return ALT|9;
                if(app.mode==NOTEPAD||app.mode==CALCULATOR||app.mode==FILES)
                    return ui_key(c,keys[7]);
                if(app.mode==PROGMAN) {
                    if(keys[7]&4) {
                        if(c==13) return PROPERTIES;
                        if(c=='F') return ALT_FILE;
                        if(c=='O') return ALT_OPTIONS;
                        if(c=='W') return ALT_WINDOW;
                        if(c=='H') return ALT_HELP;
                    }
                    if(c>='A'&&c<='Z'&&!(keys[7]&3)) c+=32;
                }
                return c;
            }
    }
    return 0;
}

/* Low memory KeyMap is maintained by the ROM's ADB interrupt handler. */
static unsigned read_keys(volatile const uint8_t *keys) {
    return ((keys[6] & 2) ? 1u : 0u)       /* Space  0x31 */
         | ((keys[4] & 16) ? 2u : 0u)      /* Return 0x24 */
         | ((keys[6] & 1) ? 4u : 0u)       /* Tab    0x30 */
         | ((keys[6] & 32) ? 8u : 0u);     /* Escape 0x35 */
}

void se30_main(uint8_t *screen, volatile const uint8_t *keys,
               volatile const uint32_t *mouse, volatile const uint8_t *button,unsigned boot) {
    int hd=boot==0x57363844,rx=0,ry=0;
    if(boot==0x57363846||boot==0x57363847) {
        extern int ram_boot(int);
        if(!ram_boot(boot==0x57363847)) { *(volatile unsigned *)SE30_TRACE=0x57363845; return; }
        hd=1;
    }
    app.sensitivity=SPEED_NORMAL;
    Desktop d;
    Display display;
    Surface video={screen,512,342,64,1};
    Surface scene=video;
    scene.pixels=(uint8_t *)SE30_SCENE; /* Private RAM between kernel and stack. */
    extern int quadra_init(Surface *,Surface *);
    if(!quadra_init(&video,&scene)) { *(volatile unsigned *)SE30_TRACE=0x57363851;return; }
    if(!desktop_init(&d,scene) || !display_init(&display,video,scene)) return;
    Box dirty=d.dirty;
    if(hd) {
        extern uint8_t __desk[],__desk_end[];
        uint32_t header[128],sum=0,len=(uintptr_t)__desk_end-(uintptr_t)__desk;
        if((uintptr_t)__desk!=SE30_DESKTOP||!len||len%SE30_SECTOR||
           len>SE30_RESERVED-SE30_DESKTOP||len/SE30_SECTOR>SE30_SYSTEM-SE30_HEADER-1) return;
        if(disk_io(1,SE30_HEADER,(uint8_t *)header,0)||header[0]!=0x44534b31||header[1]!=len) return;
        for(unsigned i=0;i<len;i+=SE30_SECTOR) if(disk_io(1,SE30_HEADER+1+i/SE30_SECTOR,__desk+i,0)) return;
        for(unsigned i=0;i<len;i++) sum=sum*33+__desk[i];
        if(sum!=header[2]) return;
        pm_init(&display,&scene);
    }
    volatile unsigned *state=(volatile unsigned *)SE30_TRACE;
    if(app.mode==SOLITAIRE) {
        SolFrame first={.screen=&scene,.resources=art,.ticks=rom_ticks(),.enter=1,.trace=state+30};
        sol_frame(&first);
    } else if(hd&&task_running()) task_paint(&scene,0);
    else if(app.mode==PROGMAN) pm_paint(&scene);
    else if(app.mode==DESKTOP) desktop_paint(&d,1);
    else paint_files(&scene,dirty);
    present(&display,scene,dirty,0,0,0,(Box){0,0,0,0});
    unsigned prev=read_keys(keys),position=*mouse,speed=app.sensitivity;
    int held=(*button&128)==0,visible=0,typing=0;
    state[2]=state[4]=0;
    state[3]=(uintptr_t)video.pixels;
    /* MAME observation only. Preserve native addresses without encoding
       these reservations as guest selectors or handles. */
    state[SE30_TRACE_SCENE]=(uintptr_t)scene.pixels;
    state[SE30_TRACE_DESKTOP]=SE30_DESKTOP;state[SE30_TRACE_RESERVED]=SE30_RESERVED;
    state[SE30_TRACE_GUEST]=SE30_GUEST;state[SE30_TRACE_FULL_CACHE]=SE30_FULL_CACHE;
    state[5]=3; /* bit 0 focus, bit 1 open, bits 2-3 capture, bit 5 pressed */
    state[6]=position;
    state[7]=(unsigned)((d.window[COUNTER].y<<16)|d.window[COUNTER].x);
    state[8]=d.paints;
    state[9]=app.mode; state[10]=app.drive; state[11]=app.count;
    state[12]=app.sensitivity; state[13]=state[14]=state[15]=state[16]=0;
    state[67]=0;
    if(hd) pm_trace(state);
#ifdef WIN68K_ROW_BENCH
    extern void bench_rows(Surface *,volatile unsigned *);
    bench_rows(&video,state+160);
#endif
#ifdef WIN68K_MEMORY_TEST
    extern unsigned memory_test(volatile unsigned *);
    extern unsigned module_test(Surface *,const uint8_t *,volatile unsigned *);
    state[176]=memory_test(state+177);
    if(!state[176]) state[176]=module_test(&scene,art,state+185);
#endif
    state[0]=0x57363843; /* W68C: first frame complete */
    for(;;) {
        int pending=hd&&task_busy();
        if(app.mode!=GUEST&&!pending) wait_input();
        unsigned now=read_keys(keys);
        unsigned pos=*mouse;
        if(speed!=app.sensitivity) { rx=ry=0; speed=app.sensitivity; }
        if(pos!=position) {
            int h=axis((int16_t)position,(int16_t)pos,512,&rx);
            int v=axis((int16_t)(position>>16),(int16_t)(pos>>16),342,&ry);
            unsigned adjusted=(unsigned)((v<<16)|h);
            if(adjusted!=pos) anchor_mouse(adjusted);
            pos=adjusted;
        }
        int pressed=(*button&128)==0;
        int moved=pos!=position,clicked=pressed!=held;
        int key=keypress(keys);
        if(!pending && now==prev && !key && !moved && !clicked && app.mode!=SOLITAIRE && app.mode!=GUEST) continue;
        int x=(int16_t)pos,y=(int16_t)(pos>>16);
        if(moved || clicked) visible=1;
        int back=hd&&app.mode==VIEW&&pm.return_to_pm==2&&(key||(clicked&&pressed));
        int resume=hd && app.mode==DESKTOP && d.capture==IDLE && key=='F';
        if(hd && (app.mode!=DESKTOP || resume)) {
            int front=0;
            int oldmenu=pm.menu,olddialog=pm.dialog,playing=app.mode==SOLITAIRE;
            dirty=(Box){0,0,0,0};
            if(app.mode==GUEST) {
                if(key||clicked) app.actions++;
                dirty=guest_frame(&scene,key,x,y,pressed,rom_ticks(),keys);
                if(!dirty.w&&!key&&!clicked&&!moved) continue;
            } else if(task_running()) {
                state[67]=1;
                int redraw=task_event(key,x,y,pressed,clicked,rom_ticks());
                front=redraw==2;
                if(redraw) dirty=SCREEN;
            } else if(playing) {
                if(key||clicked) app.actions++;
            } else if(back) {
                pm_return(); app.actions++; dirty=(Box){0,0,512,342};
            } else if(app.mode==PROGMAN) {
                if(pm_event(key,x,y,pressed,clicked,rom_ticks())) dirty=(Box){0,0,512,342};
            } else if(resume) {
                app.mode=FILES; app.actions++;
                dirty=(Box){0,0,512,342};
            } else if(clicked&&pressed) dirty=files_event(0,x,y);
            else if(key) dirty=files_event(key,-1,-1);
            if(app.mode==SOLITAIRE) {
                SolFrame game={.screen=&scene,.resources=art,.ticks=rom_ticks(),.trace=state+30,
                    .key=playing?key:0,.x=x,.y=y,.pressed=pressed,.clicked=playing&&clicked,
                    .moved=moved,.enter=!playing};
                state[67]=1;
                sol_frame(&game);
                dirty=game.dirty;
                pm.outline=game.outline;
                if(game.exit) { pm_return(); dirty=(Box){0,0,512,342}; }
                else if(!dirty.w&&!clicked&&!moved&&!key&&!game.enter) {state[67]=0;continue;}
            }
            if(app.mode==DESKTOP) desktop_paint(&d,1);
            else if(dirty.w&&app.mode!=SOLITAIRE&&app.mode!=GUEST) {
                if(task_running()) dirty=task_paint(&scene,front);
                else if(app.mode==PROGMAN) dirty=pm_repaint(&scene,oldmenu,olddialog);
                else paint_files(&scene,dirty);
            }
            if(state[9]==GUEST&&app.mode==DOS) typing=1;
            else if(app.mode!=DOS||moved||clicked) typing=0;
            else if(key) typing=1;
            present(&display,scene,dirty,x,y,app.mode==GUEST?guest_cursor():visible&&!typing,pm.outline);
            position=pos; held=pressed; prev=now;
            state[4]=display.written; state[6]=pos;
            state[9]=app.mode; state[10]=app.drive; state[11]=app.count;
            state[12]=app.sensitivity; state[13]=app.depth; state[14]=app.selected;
            state[15]=app.sort; state[17]=(uintptr_t)app.status;
            pm_trace(state); state[16]=app.actions; state[67]=0;
            continue;
        }
        if(hd&&(key=='-'||key=='=')) {
            files_event(key,-1,-1);
            state[12]=app.sensitivity;
        }
        if(clicked) desktop_event(&d,pressed?DOWN:UP,x,y);
        else if(moved && d.capture==PUSH_ADD) desktop_event(&d,MOVE,x,y);
        position=pos;
        held=pressed;
        unsigned down=now & ~prev;
        if(down&8) desktop_event(&d,ESC_KEY,0,0);
        if((now^prev)&1) desktop_event(&d,(now&1)?SPACE_DOWN:SPACE_UP,0,0);
        if(down&4) desktop_event(&d,TAB_KEY,0,0);
        if(down&2) desktop_event(&d,ENTER_KEY,0,0);
        prev=now;
        if(!d.dirty.w && !clicked && !moved && !display.outline.w) continue;
        /* Move only the outline during capture. UP commits the new position. */
        Box outline=d.capture==MOVE_TITLE?drag_position(&d,x,y):(Box){0,0,0,0};
        dirty=d.dirty;
        desktop_paint(&d,0);
        present(&display,scene,dirty,x,y,visible,outline);
        state[4]=display.written;
        state[5]=(unsigned)(d.focus | (d.open<<1) | (d.capture<<2) | (d.pressed<<5));
        state[6]=position;
        state[7]=(unsigned)((d.window[COUNTER].y<<16)|d.window[COUNTER].x);
        state[2]=(unsigned)d.count;
        state[8]=d.paints;
    }
}
