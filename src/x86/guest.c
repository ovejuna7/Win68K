#include "ui.h"
#include "guest.h"
#include "../core/se30_layout.h"
#include "../core/command.h"
#include "pc.h"
#include "../platform/se30/reservations.h"

extern int quadra_video;
extern void se30_tone(unsigned);
extern int se30_play(const uint8_t *,unsigned,unsigned);
extern void se30_silence(void);
extern volatile unsigned pcm_refills;
extern unsigned rom_memtop(void),rom_bufptr(void);
extern int load_cache(unsigned);
typedef struct { unsigned guard; PC pc; uint8_t ram[RAM]; unsigned end; } Small;
typedef struct { unsigned guard; PC pc; uint8_t ram[FULL_RAM]; unsigned end; } Large;
_Static_assert(sizeof(Small)<=SE30_GLOBALS-SE30_GUEST,"guest overlaps kernel BSS");
_Static_assert(sizeof(Large)<=SE30_LARGE_END-SE30_EXPANDED,"guest overlaps ROM reserve");
static Small *const small=(Small *)SE30_GUEST;
static Large *const large=(Large *)SE30_EXPANDED;
/* In 4 MiB, a second small image can borrow the unused top half of
   the guarded 512 KiB DOS arena. Expanded machines use both full arenas. */
typedef struct { unsigned guard; PC pc; uint8_t ram[COMPACT_RAM];unsigned end; } Compact;
_Static_assert(sizeof(Compact)<=SE30_PEER-SE30_GUEST && sizeof(Compact)<=SE30_GLOBALS-SE30_PEER,"two small guests overlap");
static Compact *const second=(Compact *)SE30_PEER;
static PC *instances[2],*active;
static unsigned *guards[2],*ends[2];
static unsigned *guard,*end_guard;
static volatile unsigned *const trace=(volatile unsigned *)(SE30_TRACE+4*SE30_TRACE_TASK);
static unsigned hash(const char *s) {
    unsigned h=0;
    while(*s) h=h*33+(uint8_t)*s++;
    return h;
}
static void release(PC *p) {
    pc_close(p);
    se30_tone(0);
    volatile uint8_t *stack=(volatile uint8_t *)SE30_STACK;
    while((uintptr_t)stack<SE30_STACK_GUARD&&*stack==0xa5) stack++;
    trace[23]=SE30_GUEST-(uintptr_t)stack;
    if(*guard!=0x12345678||*end_guard!=0x87654321) p->stop=BAD_MEM;
}
static void finish(PC *p) {
    release(p);
    char *s=p->output;
    trace[6]=hash(s);
    while(*s) {
        char *start=s;
        while(*s&&*s!='\r'&&*s!='\n') s++;
        if(*s) { char c=*s; *s++=0; if(c=='\r'&&*s=='\n') s++; }
        console_emit(start);
    }
    char buf[80]="Exit code ";
    if(p->stop==DONE) { decimal(buf+10,p->code); console_emit(buf); }
    else if(p->stop==ABORTED) console_emit("Guest stopped.");
    else if(p->stop==BAD_API) {
        char *out=append(buf,"Win16 ");
        if(p->ip<NE_APIS) {
            out=append(out,import_dll(ne_imports+p->ip));out=append(out,".");
            out=append(out,import_name(ne_imports+p->ip));
        } else decimal(out,p->ip);
        console_emit(buf);
    }
    else if(p->stop==LOAD_ERROR) console_emit(p->detail==2?"FILE NOT FOUND":"Cannot load DOS program.");
    else {
        static const char *const reason[]={"","","Opcode","Memory","Interrupt","Port","Divide"};
        char *out=append(buf,reason[p->stop]);
        out=append(out," fault ");
        unsigned pc=p->ne.active?ne_map(p,p->s[CS],p->start,2,0):linear(p->s[CS],p->start);
        unsigned fields[]={p->detail,p->s[CS],p->start,pc&&pc+1<p->capacity?word(p,pc):0,p->r[AX],p->r[BX],p->r[CX],p->r[DX]};
        for(int i=0;i<8;i++) {
            if(i==1) out=append(out," at ");
            if(i==4) out=append(out," AX-DX ");
            for(int j=12;j>=0;j-=4) *out++="0123456789ABCDEF"[(fields[i]>>j)&15];
            *out++=i==1?':':' ';
        }
        *out=0; console_emit(buf);
    }
    app.mode=DOS;
}
static Memory memory_plan(void) {
    return ram_plan(rom_memtop(),rom_bufptr(),RAM,FULL_RAM);
}
void guest_memory(void) {
    Memory m=memory_plan();
    char buf[64];
    decimal(append(buf,"Macintosh RAM (MiB)      "),m.top>>20);
    console_emit(buf);
    decimal(append(buf,"DOS conventional (KiB)   "),m.capacity>>10);
    console_emit(buf);
    decimal(append(buf,"Floppy load cache (KiB)  "),m.slots/2);
    console_emit(buf);
}
void guest_select(int slot) {
    active=instances[slot];guard=guards[slot];end_guard=ends[slot];
}
/* SE/30 vertical retrace is about 60.15 Hz. Divide before multiplying
   to avoid a discontinuity after only 19 hours of uptime. */
static unsigned win_ms(unsigned t) {
    return (t/1203)*20000u+(t%1203)*20000u/1203;
}
static unsigned audio_ms(void) {return win_ms(rom_ticks());}
int guest_ready(int slot,unsigned ticks) {
    PC *p=instances[slot];
    if(!p) return 0;
    if(p->ne.interval||p->ne.beep||p->wave.playing||p->ne.journal.message) {
        unsigned beep=p->ne.beep;
        ne_clock(p,win_ms(ticks));
        if(beep&&!p->ne.beep) se30_tone(0);
    }
    return !p->waiting;
}
void guest_drop(int slot) {
    if((unsigned)slot>=2) return;
    if(instances[slot]&&instances[slot]->peer) pc_close(instances[slot]);
    instances[slot]=0;
    if(instances[1-slot]) instances[1-slot]->ne.tasks=1;
    if(slot&&instances[0]&&instances[0]->capacity==COMPACT_RAM) {
        if(*guards[0]!=0x12345678||*ends[0]!=0x87654321||!pc_compact(instances[0],0)) {fault(instances[0],BAD_MEM,COMPACT_RAM);return;}
        ends[0]=&small->end;small->end=0x87654321;
    }
}
static int load_guest(const char *name,const char *args,int slot,PC *parent) {
    Memory m=memory_plan();
    int expanded=m.capacity==FULL_RAM;
    int compact=!expanded&&(slot||instances[1]);
    if((unsigned)slot>=2||instances[slot]||!load_cache(m.slots)) return 0;
    if(slot&&!expanded&&instances[0]) {
        if(*guards[0]!=0x12345678||*ends[0]!=0x87654321||!pc_compact(instances[0],1)) {
            load_cache(0);
            return 0;
        }
        ends[0]=&((Compact *)(uintptr_t)small)->end;*ends[0]=0x87654321;
    }
    Compact *tiny=slot?second:(Compact *)(uintptr_t)small;
    int big=expanded&&!slot;
    PC *p=active=compact?&tiny->pc:big?&large->pc:&small->pc;
    guard=compact?&tiny->guard:big?&large->guard:&small->guard;
    end_guard=compact?&tiny->end:big?&large->end:&small->end;
    guards[slot]=guard;ends[slot]=end_guard;
    m.capacity=compact?COMPACT_RAM:big?FULL_RAM:RAM;
    *guard=0x12345678; *end_guard=0x87654321;
    if(!parent) for(volatile uint32_t *i=(volatile uint32_t *)SE30_STACK;(uintptr_t)i<SE30_STACK_GUARD;i+=4)
        i[0]=i[1]=i[2]=i[3]=0xa5a5a5a5u;
    trace[24]=compact?sizeof *tiny:big?sizeof *large:sizeof *small;
    trace[31]=m.top; trace[32]=m.capacity; trace[33]=m.limit;
    for(int i=1;i<=22;i++) trace[i]=0;
    for(int i=41;i<=85;i++) trace[i]=0;
    trace[0]++;
    if(!parent&&upper(name[0])=='A'&&name[1]==':') mount(app.disks,0);
    pc_load(p,compact&&slot?tiny->ram:big?large->ram:small->ram,m.capacity,app.disks,
            parent?parent->drive:app.drive,parent?parent->folder:app.depth?app.path[app.depth-1].id:0,name,args,0x1000);
    if(p->ne.active) {
        p->ne.edit.clip=clipboard;
        p->wave.play=se30_play;p->wave.stop=se30_silence;p->wave.now=audio_ms;
    }
    load_cache(0);
    if(quadra_video) {p->reference=1;p->color_base=16;}
#ifdef M7_REFERENCE
    p->reference=1;
#endif
    return 1;
}
NE *guest_window(const char *path,int slot,PC *parent,unsigned show,unsigned *error) {
    if(path) {
        char name[128];
        const char *args=parent?launch_path(name,path):command_path(name,path);
        if(!args) {*error=11;return 0;}
        if(!load_guest(name,args,slot,parent)) {*error=8;return 0;}
    }
    if(!active||active->stop||!active->ne.active) {
        *error=active&&active->stop==LOAD_ERROR?active->detail:11;
        if(active) release(active);
        guest_drop(slot);
        return 0;
    }
    instances[slot]=active;
    active->show=show;
    active->launch=task_exec;
    active->ne.task=1+slot;
    pc_pair(active,instances[1-slot]);
    return &active->ne;
}
int guest_waiting(void) {return active->waiting;}
int guest_status(void) {return active->stop;}
void guest_start(const char *name,const char *args) {
    int from_files=app.mode==FILES;
    if(task_has(WIN16)||task_has(WIN16_SECOND)) {
        if(from_files) console_start();
        console_emit("Close the Win16 application first.");
        return;
    }
    if(!load_guest(name,args,0,0)) {
        if(from_files) console_start();
        console_emit("Guest memory busy.");
        return;
    }
    if(from_files&&active->ne.active&&!active->stop&&task_show(WIN16,0)) return;
    if(app.mode!=DOS) console_start();
    app.mode=GUEST;
}
/* The compact keyboard has no dedicated Escape. Command-period is always
   host abort. Grave sends guest Escape on these keyboards. */
static unsigned bios_scan(int c) {
    static const char keys[]="1234567890-=";
    static const char alpha[]="QWERTYUIOPASDFGHJKLZXCVBNM";
    if(c==27) return 1;
    if(c==13) return 28;
    if(c==8) return 14;
    if(c==9) return 15;
    if(c==32) return 57;
    if(c==K_UP) return 72;
    if(c==K_DOWN) return 80;
    if(c==LEFT_KEY) return 75;
    if(c==RIGHT_KEY) return 77;
    for(int i=0;keys[i];i++) if(c==keys[i]) return i+2;
    for(int i=0;alpha[i];i++) if(c==alpha[i]) return i+(i<10?16:i<19?20:25);
    return 0;
}
static unsigned epoch,previous,frames,bytes,draw_ticks;
int guest_cursor(void) {return active&&active->mouse_on;}
Box guest_frame(Surface *s,int key,int x,int y,int pressed,unsigned ticks,volatile const uint8_t *keys) {
    PC *p=active;
    if(!p->steps) {
        epoch=ticks;previous=frames=bytes=draw_ticks=0;
        trace[7]=trace[8]=trace[9]=trace[10]=trace[11]=trace[12]=trace[13]=0;
    }
    if(key==-1) p->stop=ABORTED;
    if(!p->stop&&p->ne.active) {
        if(s) p->ne.screen=*s;
        ne_clock(p,win_ms(ticks?ticks:rom_ticks()));
        /* The DOS console supplies uppercase key codes and a modifier
           bitmap. Desktop callers already supply translated characters. */
        if(keys&&p->ne.edit.owner&&key>='A'&&key<='Z'&&(!(keys[7]&3)||(keys[7]&3)==3)) key+=32;
        p->ne.alternate=keys&&!!(keys[7]&4);
        if(keys) {
            p->ne.keys[16]=keys[7]&1?128:0;
            p->ne.keys[17]=(keys[7]&0x88)||(keys[6]&128)?128:0;
            p->ne.keys[18]=keys[7]&4?128:0;
        }
        ne_input(p,key,x,y,pressed);
        pc_run(p,256);
        se30_tone(p->ne.beep?1356:0);
        trace[13]=p->waiting;
    } else if(!p->stop) {
        unsigned elapsed=ticks-epoch;
        unsigned time=elapsed/6015*1821+elapsed%6015*1821/6015;
        if(time!=p->ticks) pc_time(p,time);
        if(key>0) {
            unsigned scan=bios_scan(key);
            if(key>='A'&&key<='Z'&&(!(keys[7]&3)||(keys[7]&3)==3)) key+=32;
            pc_key(p,key<=4?0:key,scan);
            previous=scan;
            trace[10]=scan;trace[11]=elapsed;
        } else if(previous) {
            unsigned down=0;
            for(int i=0;i<16;i++) down|=keys[i];
            if(!down) {pc_key(p,0,previous|128);previous=0;}
        }
        p->modifiers=(keys[7]&1?2:0)|(keys[7]&2?64:0)|(keys[7]&4?8:0);
        wr(p,0x417,p->modifiers);
        pc_mouse(p,x,y,pressed);
        /* Amortize event polling during native loops and RAM transfers.
           Return to short slices as soon as a block stops dominating. */
        unsigned before=p->native_steps;
        unsigned quantum=p->burst && !(p->steps&1023)?1024:256;
        p->long_rep=0;
        pc_run(p,quantum);
        p->burst=p->long_rep||p->native_steps-before>=quantum/2;
        trace[7]=p->mode;trace[8]=time;trace[9]=elapsed;
        trace[12]=p->head;trace[13]=p->waiting;
        trace[14]=p->pit;trace[15]=p->speaker;
        trace[16]=p->mx;trace[17]=p->my;trace[18]=p->buttons;
        trace[19]=p->hpage;
    }
    Box dirty={0};
    if(!s) { if(p->stop) release(p); }
    else if(p->stop) { finish(p);dirty=SCREEN; }
    else if(p->ne.active) {
        /* Batch repaints across CPU slices until idle or the next
           presentation deadline. A modal wait must always be visible. */
        if(p->waiting||!frames||ticks-draw_ticks>=(p->wave.playing?24u:8u)) {
            dirty=ne_draw(p,s);
            if(dirty.w) {frames++;draw_ticks=ticks;}
        }
    }
    else {
        se30_tone((p->speaker&3)==3?p->pit:0);
        if(p->pending||p->dirty_all) {
            unsigned before=rom_ticks();
            dirty=pc_draw(p,s);
            if(dirty.w) {
                frames++;bytes+=dirty.w*dirty.h/8;
                draw_ticks+=rom_ticks()-before;
            }
        }
    }
    if(p->ne.active) {
        trace[41]=p->ne.calls;trace[42]=p->ne.callbacks;trace[43]=p->ne.paints;
        trace[44]=p->ne.commands;trace[45]=hash(p->ne.text);trace[46]=p->ne.depth;
        trace[47]=p->ne.fixups;
        trace[48]=p->ne.modal;trace[49]=p->ne.children;
        trace[50]=p->ne.arena;trace[51]=p->ne.last_api;
        trace[52]=p->ne.captured;trace[53]=hash(p->ne.title);
        trace[54]=(uintptr_t)&p->ne.seen;trace[55]=NE_APIS;
        trace[56]=p->ne.time_reads;trace[57]=p->ne.last_time;
        trace[58]=p->ne.interval;trace[59]=p->ne.time;
        trace[60]=p->ne.edit.len;trace[61]=p->ne.edit.mark;trace[62]=p->ne.edit.pos;
        trace[63]=p->ne.edit.modified;trace[64]=(uintptr_t)p->ne.edit.text;trace[65]=p->ne.edit.first;
        trace[74]=p->wave.playing;trace[75]=p->wave.pos;trace[76]=p->wave.opened;
        trace[77]=pcm_refills;trace[78]=p->wave.length;trace[79]=!!p->media.vol;
        trace[80]=p->mci.open;trace[81]=p->mci.bytes;trace[82]=p->mci.pos;
        trace[83]=p->ne.disabled;trace[84]=p->ne.focus;trace[85]=p->ne.used;
        trace[70]=p->ne.format;trace[71]=p->ne.clip_handle;
        trace[72]=p->ne.scroll[0][2];trace[73]=p->ne.scroll[1][2];
        trace[66]=(uintptr_t)p->ne.control;
        trace[67]=sizeof(WControl);
        trace[68]=(uintptr_t)p->ne.control[0].text-(uintptr_t)p->ne.control;
        trace[69]=(uintptr_t)&p->ne.control[0].id-(uintptr_t)p->ne.control;
    }
    trace[37]=p->accelerated;
    trace[38]=p->native_steps;trace[39]=p->compiled;trace[40]=p->bails;
    trace[30]=p->reference;
    trace[25]=p->scan;
    trace[26]=p->palette;
    trace[27]=p->flags;
    trace[28]=(uintptr_t)p->cga;
    trace[29]=(uintptr_t)p->herc;
    trace[20]=frames;trace[21]=bytes;trace[22]=draw_ticks;
    trace[2]=p->steps; trace[3]=p->code; trace[4]=p->detail;
    trace[5]=((unsigned)p->s[CS]<<16)|p->start;
    trace[1]=p->stop;
    return dirty;
}
