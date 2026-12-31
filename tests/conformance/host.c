/* Reuse the trial runner verbatim. Persist its in-memory exchange after exit. */
#include <stdlib.h>
#define main original_trials
#include "../trials.c"
#undef main

/* Two independent CPU contexts, deterministic barriers, no desktop scheduler. */
static PC peer;
static unsigned char mem2[FULL_RAM];
static void settle(PC *p,const char *label) {
    unsigned budget=500000;
    while(!p->stop&&!p->waiting&&budget--) pc_run(p,1);
    printf("%s cap=%u stop=%u code=%u wait=%u steps=%u calls=%u cb=%u paint=%u depth=%u timer=%u ds=%04x sp=%04x arena=%u\n",
        label,p->capacity,p->stop,p->code,p->waiting,p->steps,p->ne.calls,p->ne.callbacks,
        p->ne.paints,p->ne.depth,p->ne.interval,p->s[DS],p->r[SP],p->ne.arena);
}
static int duo(int large,const char *name) {
    FILE *f=fopen("input.img","rb");
    unsigned cb;
    int timer=!strcmp(name,"Q005.EXE");
    if(!f||fread(disk,1,sizeof disk,f)!=sizeof disk||fclose(f))return 90;
    memcpy(exchange,disk,sizeof disk);
    memcpy(exchange+3,"WIN68K  ",8);
    exchange[39]=64;exchange[40]=11;exchange[41]=0x4b;exchange[42]=0x57;
    pc_load(&pc,memory,large?FULL_RAM:RAM,vol,0,0,name,timer?"A":"W",0x1000);
    settle(&pc,"first");
    if(pc.stop||!pc.waiting)return 93;
    pc_load(&peer,mem2,large?FULL_RAM:COMPACT_RAM,vol,0,0,name,"B",0x1000);
    peer.ne.task=2;pc_pair(&peer,&pc);
    settle(&peer,"second");
    if(timer) {
        if(peer.stop||!peer.waiting)return 94;
        ne_clock(&pc,500);settle(&pc,"tick-A");
        ne_clock(&peer,500);settle(&peer,"tick-B");
        ne_input(&pc,32,0,0,0);settle(&pc,"close-A");
        if(pc.stop!=DONE||pc.code)return 95;
        cb=pc.ne.callbacks;
        pc_close(&pc);
        if(peer.previous||peer.peer||peer.ne.tasks!=1||pc.ne.interval)return 98;
        ne_input(&peer,32,0,0,0);settle(&peer,"key-B");
        ne_clock(&peer,1000);settle(&peer,"paint-B");
        if(cb!=pc.ne.callbacks)return 96;
    } else {
        pc_close(&peer);
        if(pc.peer||pc.ne.tasks!=1)return 99;
        ne_input(&pc,27,0,0,0);settle(&pc,"close-A");
    }
    return (pc.stop==DONE&&!pc.code&&peer.stop==DONE&&!peer.code)?0:97;
}
int main(int argc,char **argv) {
    int dual=argc==4&&!strcmp(argv[1],"duo");
    int rc=dual?duo(atoi(argv[2])==640,argv[3]):original_trials(argc,argv);
    FILE *out;
    if(rc) return rc;
    if(argc>2&&strstr(argv[argc-1],"Q007")&&pc.ne.pixels==pc.raster) {
        out=fopen("client.msb","wb");
        if(!out||fwrite(pc.raster,1,64*342,out)!=64*342||fclose(out))return 92;
    }
    out=fopen("exchange.img","wb");
    if(!out || fwrite(exchange,1,sizeof exchange,out)!=sizeof exchange || fclose(out)) return 91;
    return rc;
}
