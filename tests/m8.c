/* Win16 acceptance and negative cases. Mutations only touch the in-memory
   copy of a fragmented FAT file. The executable on disk is never edited. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc.h"
#include "numeric.h"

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
    CHECK(integer_round(2.5,0)==2&&integer_round(-3.5,0)==-4);
    CHECK(integer_round(-3.1,1)==-4&&integer_round(2.1,2)==3&&integer_round(-1.9,3)==-1);
    CHECK(magnitude(square_root(2)-1.4142135623730951)<1e-14);
    CHECK(magnitude(circular(0.5235987755982988,0)-0.5)<1e-14);
    CHECK(magnitude(circular(-3.141592653589793,1)+1)<1e-14);
    CHECK(magnitude(angle(1,-1)-2.356194490192345)<1e-14);
    CHECK(magnitude(log_two(10)-3.3219280948873623)<1e-14);
    CHECK(magnitude(exp_two_minus_one(0.5)-0.4142135623730951)<1e-14);
    CHECK(load(2064,RAM));
    const uint8_t wide[]={
        0xb8,0xfe,0xff,0x66,0x0f,0xbf,0xc0, /* sign extend -2 */
        0x66,0xb9,3,0,0,0,0x66,0xf7,0xe1, /* unsigned product 2:fffffffa */
        0x66,0xf7,0xf1,0x66,0xc1,0xe8,16,
        0x66,0x50,0x66,0x5b,0x66,0x89,0x1e,0x80,0
    };
    memcpy(memory+pc.ne.seg->base,wide,sizeof wide);
    pc.ip=0;pc_run(&pc,4);
    CHECK(!pc.stop&&pc.high[AX]==65535&&pc.r[AX]==65530&&pc.r[DX]==2&&!pc.high[DX]&&(pc.flags&CF));
    pc_run(&pc,1);
    CHECK(!pc.stop&&pc.r[AX]==65534&&pc.high[AX]==65535&&!pc.r[DX]&&!pc.high[DX]);
    pc_run(&pc,4);
    unsigned dest=ne_map(&pc,pc.s[DS],0x80,4,1);
    CHECK(!pc.stop&&dest&&word(&pc,dest)==65535&&!word(&pc,dest+2)&&!pc.high[BX]);
    pc.ip=16;pc.r[DX]=3;pc_run(&pc,1);
    CHECK(pc.stop==DIVIDE&&pc.r[DX]==3);
    CHECK(load(2064,RAM));
    const uint8_t wide_store[]={0x66,0xa3,0,0};
    memcpy(memory+pc.ne.seg->base,wide_store,sizeof wide_store);
    unsigned wide_end=pc.ne.top+pc.ne.heap-2;
    putw16(&pc,pc.ne.seg->base+2,wide_end);
    unsigned last=ne_map(&pc,pc.s[DS],wide_end,2,1);
    CHECK(last);putw16(&pc,last,0xbeef);pc.ip=0;pc_run(&pc,1);
    CHECK(pc.stop==BAD_MEM&&word(&pc,last)==0xbeef);
    puts("PASS protected operand-size arithmetic, stack, division overflow and store bounds");
    CHECK(load(2064,RAM));
    const uint8_t fp[]={0xd9,0xe8,0xd9,0xe8,0xde,0xc1,0xd9,0xfa,
                        0xdb,0x3e,0x80,0,0xdb,0x2e,0x80,0,0xdd,0x1e,0x90,0};
    memcpy(memory+pc.ne.seg->base,fp,sizeof fp);
    pc.ip=0;pc_run(&pc,7);
    unsigned store=ne_map(&pc,pc.s[DS],0x90,8,1);
    CHECK(!pc.stop&&store&&!pc.numeric.depth&&word(&pc,store+6)==0x3ff6&&word(&pc,store+4)==0xa09e);
    CHECK(load(2064,RAM));
    const uint8_t denied[]={0xd9,0xe8,0x2e,0xdb,0x3e,0,0};
    memcpy(memory+pc.ne.seg->base,denied,sizeof denied);
    pc.ip=0;pc_run(&pc,2);
    CHECK(pc.stop==BAD_MEM&&pc.numeric.depth==1&&!memcmp(memory+pc.ne.seg->base,denied,sizeof denied));
    CHECK(load(2064,RAM));
    pc.ip=0;
    for(unsigned i=0;i<9;i++) putw16(&pc,pc.ne.seg->base+2*i,0xe8d9);
    pc_run(&pc,9);CHECK(pc.stop==BAD_OP&&pc.numeric.depth==8);
    memcpy(image,original,sizeof image);
    puts("PASS finite math, x87 register stack, extended operands and protected stores");
    CHECK(load(2064,RAM));
    NESegment *tail=pc.ne.seg;
    tail->file=2;tail->size=3;
    memory[tail->base]=0xb8;memory[tail->base+1]=42;
    pc.s[CS]=tail->sel;pc.ip=0;pc_run(&pc,1);
    CHECK(!pc.stop&&pc.ip==3&&pc.r[AX]==42&&!ne_map(&pc,tail->sel,2,1,0));
    pc.ip=2;pc_run(&pc,1);CHECK(pc.stop==BAD_MEM);
    CHECK(load(2064,RAM));
    tail=pc.ne.seg;tail->file=tail->size=2;
    memory[tail->base]=0xb8;pc.s[CS]=tail->sel;pc.ip=0;pc_run(&pc,1);
    CHECK(pc.stop==BAD_MEM);
    /* Replace a single internal reference with an OS WAIT fixup.
       The unmodified stream must survive, including the ModR/M byte. */
    set(0x650,0x705);set(0x652,0x120);set(0x654,5);set(0x656,0);
    unsigned stream=(le(image+0xc0)<<le(image+0xb2))+0x120;
    set(stream,0xd99b);image[stream+2]=0xe8;
    CHECK(load(2064,RAM)&&word(&pc,pc.ne.seg[0].base+0x120)==0xd99b);
    image[stream]=0;CHECK(!load(2064,RAM));
    image[stream]=0x9b;set(0x654,7);CHECK(!load(2064,RAM));
    set(0x654,5);set(0x652,0xffff);CHECK(!load(2064,RAM));
    memcpy(image,original,sizeof image);
    /* Make room for an ordinal hole, a movable entry and a fixed one.
       Redirect an internal offset fixup via ordinal 2, then via 3. */
    memmove(image+0x115,image+0x105,2064-0x105);
    set(0x86,16);set(0xac,0x115);set(0xc0,0x91);set(0xc8,0x370);
    const uint8_t entries[]={1,0,1,255,1,0xcd,0x3f,1,7,0,1,1,1,9,0,0};
    memcpy(image+0xfe,entries,sizeof entries);
    set(0x664,255);set(0x666,2);
    CHECK(load(2080,RAM)&&word(&pc,pc.ne.seg[0].base+0x120)==7);
    set(0x666,3);
    CHECK(load(2080,RAM)&&word(&pc,pc.ne.seg[0].base+0x120)==9);
    set(0x666,2);image[0x105]=2;
    CHECK(load(2080,RAM)&&!ne_map(&pc,pc.ne.seg[0].sel,7,1,1));
    image[0x105]=1;
    const unsigned bad_entries[][2]={{0x666,0},{0x666,1},{0x666,4},{0x103,0},
        {0x105,0},{0x105,3},{0x106,0x4f4},{0x86,15},{0x86,9},{0x10b,0xffff}};
    for(unsigned i=0;i<sizeof bad_entries/sizeof *bad_entries;i++) {
        unsigned at=bad_entries[i][0],save=le(image+at);
        set(at,bad_entries[i][1]);
        CHECK(!load(2080,RAM)&&!pc.ne.active&&!pc.ne.nseg&&!pc.ne.arena);
        set(at,save);
    }
    memcpy(image,original,sizeof image);
    puts("PASS movable, fixed and data exports, ordinal holes, bounds and rollback");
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
