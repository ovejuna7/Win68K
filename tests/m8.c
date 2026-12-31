/* Win16 acceptance and negative cases. Mutations only touch the in-memory
   copy of a fragmented FAT file. The executable on disk is never edited. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc.h"

static uint8_t disk[1474560],memory[FULL_RAM],image[2560],original[2560];
static uint8_t mono[64*342],first[64*342],indexed[648*480];
static PC pc;
static Volume volumes[4];
static unsigned sector_of[5],directory;
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"%d %s at %04x:%04x stop=%u detail=%x %s\n", \
    __LINE__,#x,pc.s[CS],pc.start,pc.stop,pc.detail,pc.output);exit(1);} } while(0)
int ram_mode(void) {return 1;}
int disk_io(int device,uint32_t sector,uint8_t *data,int write) {
    if(device||write||sector>=2880) return 1;
    memcpy(data,disk+sector*512,512);
    return 0;
}
static unsigned le(uint8_t *b) { return b[0]+256u*b[1]; }
static void set(unsigned off,unsigned n) {image[off]=n;image[off+1]=n>>8;}
static int load(unsigned size,unsigned capacity) {
    disk[directory+28]=size;disk[directory+29]=size>>8;
    for(unsigned i=0;i<5;i++) memcpy(disk+512*sector_of[i],image+512*i,512);
    return pc_load(&pc,memory,capacity,volumes,0,0,"OTHER.EXE","",0x1000);
}
static void pump(void) {
    for(unsigned i=1;i<=200&&!pc.waiting&&!pc.stop;i++) pc_run(&pc,1+i%23);
    CHECK(!pc.stop&&pc.waiting&&!pc.ne.depth);
}
static void click(int x,int y) {
    ne_input(&pc,0,x,y,1);ne_input(&pc,0,x,y,0);
}
static void replay(unsigned capacity) {
    CHECK(load(2064,capacity)&&pc.ne.active&&pc.ne.fixups==25);
    CHECK(pc.ip==512);
    for(unsigned i=0;i<NE_LIMIT;i++) CHECK(ne_bound(&pc.ne.imports,i)==(i<21));
    pump();
    NE *n=&pc.ne;
    CHECK(!strcmp(n->title,"Counter")&&!strcmp(n->button,"&Add"));
    CHECK(!strcmp(n->text,"0")&&n->callbacks==2&&n->paints==1);
    Surface s={mono,512,342,64,1},color={indexed,640,480,648,8};
    CHECK(ne_draw(&pc,&s).w==512&&!ne_draw(&pc,&s).w);
    memcpy(first,mono,sizeof first);
    unsigned sp=pc.r[SP],steps=pc.steps;
    ne_input(&pc,0,110,110,1);ne_input(&pc,0,250,200,0);
    pc_run(&pc,200);CHECK(pc.steps==steps&&!n->commands);
    for(unsigned i=1;i<=10;i++) {
        click(110,110);pump();
        CHECK(pc.r[SP]==sp&&n->commands==i&&n->paints==i+1);
        CHECK(word(&pc,ne_address(&pc,n->data,0x140,2,1))==i);
        if(i<10) CHECK(n->text[0]=='0'+i&&!n->text[1]);
    }
    CHECK(!strcmp(n->text,"10")&&ne_draw(&pc,&s).w==512);
    CHECK(memcmp(first,mono,sizeof first));
    memset(indexed,0xdd,sizeof indexed);
    n->dirty=1;
    CHECK(ne_draw(&pc,&color).w==640&&indexed[647]==0xdd);
    /* Force the fixture's wraparound case without 9,989 extra clicks. */
    putw16(&pc,ne_address(&pc,n->data,0x140,2,1),9999);
    ne_input(&pc,13,0,0,0);pump();CHECK(!strcmp(n->text,"0"));
    ne_input(&pc,0,90,52,1);ne_input(&pc,0,130,72,1);ne_input(&pc,0,130,72,0);
    CHECK(n->window.x==80&&n->window.y==60);
    click(150,130);pump();CHECK(!strcmp(n->text,"1"));
    click(91,71);pc_run(&pc,5000);
    CHECK(pc.stop==DONE&&!pc.code&&n->quit&&!n->depth&&n->callbacks==28);
    printf("PASS renamed Windows NE %u KiB, %u imports, %u callbacks, %u steps, clean exit\n",
        capacity/1024,21,n->callbacks,pc.steps);
}
int main(int argc,char **argv) {
    CHECK(argc==2);
    NEImports mask={0};
    unsigned ids[]={31,32,63,64,255,256,NE_LIMIT-1};
    for(unsigned i=0;i<sizeof ids/sizeof *ids;i++) {
        CHECK(!ne_bound(&mask,ids[i])&&ne_bind(&mask,ids[i])&&ne_bound(&mask,ids[i]));
    }
    CHECK(!ne_bind(&mask,NE_LIMIT)&&!ne_bound(&mask,NE_RETURN)&&!ne_bound(&mask,30));
    FILE *f=fopen(argv[1],"rb");CHECK(f&&fread(disk,1,sizeof disk,f)==sizeof disk);
    fclose(f);
    for(directory=19*512;directory<33*512;directory+=32)
        if(!memcmp(disk+directory,"CLICK   EXE",11)) break;
    CHECK(directory<33*512&&le(disk+directory+28)==2064);
    memcpy(disk+directory,"OTHER   EXE",11);
    unsigned cluster=le(disk+directory+26);
    for(unsigned i=0;i<5;i++) {
        CHECK(cluster>=2&&cluster<2849);
        sector_of[i]=31+cluster;
        memcpy(original+512*i,disk+512*sector_of[i],512);
        cluster=(le(disk+512+cluster*3/2)>>((cluster&1)*4))&4095;
    }
    CHECK(cluster>=4088);
    memcpy(image,original,sizeof image);
    CHECK(load(2064,RAM));
    pc.ne.imports=(NEImports){0};pc.s[CS]=NE_GATE;pc.ip=GET_VERSION;
    pc_run(&pc,1);CHECK(pc.stop==BAD_API);
    replay(RAM);replay(FULL_RAM);
    /* Change the title and replace import by ordinal with a name.
       Grow the imported-name table while preserving relative offsets. */
    memcpy(image+0x6d0+42,"Changed",7);
    memmove(image+0x10e,image+0xfe,2064-0xfe);
    memcpy(image+0xfe,"\014CREATEWINDOW",13);
    set(0x84,0x8e);set(0xac,0x115);
    set(0xc0,0x91);set(0xc8,0x370);
    image[0x619]=2;set(0x61e,0x11);
    CHECK(load(2080,RAM));pump();CHECK(!strcmp(pc.ne.title,"Changed"));
    CHECK(!ne_address(&pc,pc.ne.data,pc.ne.top+pc.ne.heap-1,2,1)&&pc.stop==BAD_MEM);
    memcpy(image,original,sizeof image);
    CHECK(load(2064,RAM));pc.r[SP]=pc.ne.stack-2;pc_run(&pc,1);CHECK(pc.stop==BAD_MEM);
    CHECK(load(2064,RAM));pc.s[CS]=pc.ne.data;pc_run(&pc,1);CHECK(pc.stop==BAD_MEM);
    CHECK(load(2064,RAM));pc.s[CS]=NE_GATE;pc.ip=NE_APIS;pc_run(&pc,1);CHECK(pc.stop==BAD_API);
    CHECK(load(2064,RAM));pc.s[DS]=0x2345;CHECK(!ne_address(&pc,pc.s[DS],0,1,0)&&pc.stop==BAD_MEM);
    static const unsigned invalid[][2]={
        {0x8e,9},{0x94,0xffff},{0x96,2},{0x9a,1},{0x9c,30},{0xa4,1},
        {0xa8,0xffff},{0xb2,16},{0xc0,0xffff},{0xc8,0x89},{0x101,0xffff},
        {0x606,0xffff},{0x60a,0x4f3},{0x60c,4},{0x60e,0xffff},
        {0x112+0x60,0x60},{0x112+0x60,0x89},{0x608,0x0503}
    };
    for(unsigned i=0;i<sizeof invalid/sizeof *invalid;i++) {
        memcpy(image,original,sizeof image);set(invalid[i][0],invalid[i][1]);
        CHECK(!load(2064,RAM)&&pc.stop==LOAD_ERROR&&!pc.steps);
    }
    memcpy(image,original,sizeof image);
    CHECK(!load(2000,RAM)&&pc.stop==LOAD_ERROR);
    puts("PASS named import, changed caption, bounds, malformed headers, segments, imports and chains");
    return 0;
}
