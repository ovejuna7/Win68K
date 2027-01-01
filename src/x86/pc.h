#ifndef WIN68K_PC_H
#define WIN68K_PC_H
#include "fs.h"
#include "desktop.h"
#include "ne.h"
#include "../core/ownership.h"
#include "../core/guest_span.h"

enum { AX,CX,DX,BX,SP,BP,SI,DI };
enum { ES,CS,SS,DS };
enum { CF=1,PF=4,AF=16,ZF=64,SF=128,TF=256,IFL=512,DF=1024,OF=2048 };
enum { RUNNING,DONE,BAD_OP,BAD_MEM,BAD_INT,BAD_PORT,DIVIDE,ABORTED,LOAD_ERROR,BAD_API };
enum { COMPACT_RAM=136*1024, RAM=384*1024, FULL_RAM=640*1024, CGA=0xb8000, HGC=0xb0000 };
typedef struct {
    double st[8];
    uint16_t control,status,depth,installed,interrupt;
    uint32_t handler;
} Numeric;
typedef struct {
    uint32_t header,callback,rate,pos,length,epoch,source;
    uint16_t opened,playing;
    int (*play)(const uint8_t *,unsigned,unsigned);
    void (*stop)(void);
    unsigned (*now)(void);
} WaveOutput;
typedef struct {
    unsigned open,start,rate,bytes,pos,units,notify;
    char path[128],alias[64];
} MCIAudio;
typedef struct {uint16_t tag[128],key[128],capacity,used;} WPQ;
/* A decoded stream of word transfers, with constant index increments. */
typedef struct {
    uint8_t bytes[64];
    unsigned length,cost,pairs,src,dst,from,to,data,counter,wide;
    unsigned advance[2],carry_reg,carry_add;
    uint16_t read[4],write[4];
} CopyLoop;
typedef struct PC {
    uint16_t r[8],s[4],ip,flags,start,psp;
    unsigned steps,stop,code,detail;
    Volume *vol;
    File files[8],media;
    WaveOutput wave;MCIAudio mci;
    uint16_t high[8];
    int drive;
    unsigned folder,end,dta,find_index,find_dir,find_drive;
    char pattern[14],out_name[13];
    unsigned out_drive,out_size,out_bitmap,out_pos,bitmap_stage;
    union {
        uint8_t out_buf[16384];
        struct { WModal dialogs[3];WPQ queue[4];uint8_t attributes[32][50],output_file[4096];
                 Numeric numeric;uint16_t entries[3];uint8_t palette_data[3][1024]; WMenu menu[NE_MENU]; };
    };
    uint16_t block[16],length[16];
    unsigned ticks,waiting,mode,cols,cursor,key[16],head,tail;
    unsigned control,palette,hmode,hconfig,pit,speaker,phase,low,dirty_all;
    unsigned hpage,shape,blink,modifiers,scan,io_count;
    unsigned mx,my,buttons,mouse_on,xmin,xmax,ymin,ymax;
    int dx,dy,last_x,last_y,tracked;
    uint8_t packed[4][256];
    uint16_t mapping[720];
    unsigned pending,reference;
    unsigned x0,x1,y0,y1;
    uint32_t saved[16];
    unsigned aspect;
    Box view;
    uint8_t crtc[32],index,color_base;
    uint8_t dirty[348];
    char output[512];
    unsigned used;
    CopyLoop loops[16];
    unsigned accelerated,capacity;
    unsigned native_steps,compiled,bails,burst,long_rep;
    NE ne;
    uint8_t *ram;
    union {
        struct {uint8_t cga[16384],herc[65536];};
        uint8_t raster[81920];
    };
    struct PC *peer;
    Volume *image_volume;
    unsigned image_id,image_size;
    uint16_t previous,show;
    unsigned (*launch)(struct PC *,const char *,unsigned);
} PC;
static inline unsigned linear(unsigned seg,unsigned off) {
    return ((seg<<4)+(uint16_t)off)&0xfffff;
}
static inline unsigned lo(unsigned x) { return x&255; }
static inline unsigned hi(unsigned x) { return (x>>8)&255; }
static inline void setlo(uint16_t *p,unsigned x) { *p=(*p&0xff00)|lo(x); }
static inline void fault(PC *p,unsigned why,unsigned detail) {
    if(!p->stop) { p->stop=why; p->detail=detail; }
}
void video_write(PC *,unsigned,unsigned);
static inline unsigned rd(PC *p,unsigned a) {
    a&=0xfffff;
    if(a<p->capacity) return p->ram[a];
    if(a-HGC<65536&&p->hconfig) return p->herc[a-HGC];
    if(a-CGA<16384) return p->cga[a-CGA];
    fault(p,BAD_MEM,a);
    return 0;
}
static inline unsigned word(PC *p,unsigned a) { unsigned l=rd(p,a); return l+256*rd(p,a+1); }
static inline void wr(PC *p,unsigned a,unsigned x) {
    a&=0xfffff;
    if(a<p->capacity) p->ram[a]=x;
    else if(a-HGC<65536) video_write(p,a,lo(x));
    else fault(p,BAD_MEM,a);
}
static inline void putw16(PC *p,unsigned a,unsigned x) { wr(p,a,x); wr(p,a+1,x>>8); }
unsigned ne_leaf(PC *,const char *,int);
unsigned ne_materialize(PC *,unsigned);
void pc_win_dos(PC *);
int ne_load(PC *,File *,unsigned);
unsigned ne_map(PC *,unsigned,unsigned,unsigned,int);
int ne_writable(PC *,unsigned,unsigned);
unsigned ne_address(PC *,unsigned,unsigned,unsigned,int);
int ne_step(PC *);
void ne_clock(PC *,unsigned);
void ne_input(PC *,int,int,int,int);
Box ne_button(NE *);
Box ne_control(NE *,unsigned);
Box ne_item(NE *,unsigned);
void ne_client(NE *,Surface *,Box);
int ne_special(NE *,unsigned,Surface *,Box);
void ne_menu(NE *,Surface *,Box);
Box ne_draw(PC *,Surface *);
void pc_key(PC *,unsigned,unsigned);
void pc_time(PC *,unsigned);
void pc_mode(PC *,unsigned);
void pc_palette(PC *,uint32_t *,int);
Box pc_draw(PC *,Surface *);
void pc_mouse(PC *,int,int,int);
void pc_out(PC *,unsigned,unsigned);
unsigned pc_in(PC *,unsigned);
int bios(PC *,unsigned);
void pc_run(PC *,unsigned);
unsigned pc_reserve_stage(PC *,unsigned);
int pc_check_output(PC *,const char *,unsigned,int);
int pc_create_output(PC *,const char *);
int pc_open(PC *,File *,const char *);
int pc_load(PC *,uint8_t *,unsigned,Volume *,int,unsigned,const char *,const char *,unsigned);
int pc_compact(PC *,int);
void pc_discard_native(void);
void pc_pair(PC *,PC *);
void pc_close(PC *);
void pc_int(PC *,unsigned);
int executable(const char *);
#endif
