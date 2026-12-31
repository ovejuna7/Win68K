#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "pc.h"
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"%d: %s\n",__LINE__,#x); exit(1);} } while(0)
static PC pc;
static Volume volumes[4];
static FILE *disk;
int ram_mode(void) {return 1;}
int disk_io(int device,uint32_t sector,uint8_t *p,int write) {
    return device || write || sector>=2880 || fseek(disk,sector*512,SEEK_SET) || fread(p,1,512,disk)!=512;
}
static PC ref;
static uint8_t memory[FULL_RAM],shadow[FULL_RAM];
static void reference_copy(void) {
    ref=pc;ref.reference=1;ref.ram=shadow;
    memcpy(shadow,pc.ram,pc.capacity);
}
static uint8_t mono[64*342],other[64*342],indexed[648*480];
static Surface mac={mono,512,342,64,1},color={indexed,640,480,648,8};
static unsigned hash(const uint8_t *b,unsigned n) {
    unsigned h=2166136261u;
    while(n--) h=(h^*b++)*16777619;
    return h;
}
static void load(const char *name) {
    CHECK(pc_load(&pc,memory,RAM,volumes,0,0,name,"",0x1000));
}
static void cpu_tests(void) {
    load("VECTOR.COM");
    pc_run(&pc,200);
    CHECK(pc.stop==DONE&&pc.code==99);
    CHECK(linear(0xffff,0x10)==0);
    load("CHECK.COM");
    putw16(&pc,0x10100,0xa4f3);
    pc.r[CX]=3;pc.r[SI]=0x100;pc.r[DI]=0x301;
    pc_run(&pc,1);
    CHECK(pc.ip==256&&pc.r[CX]==2&&pc.r[DI]==0x302);
    pc_run(&pc,2);
    CHECK(pc.ip==258&&!pc.r[CX]&&word(&pc,0x10301)==0xa4f3);
    putw16(&pc,0x10102,0xf3f6);
    pc_run(&pc,1);
    CHECK(pc.stop==DIVIDE);
    load("LOOP.COM");pc_run(&pc,1024);
    CHECK(pc.steps==1024&&!pc.stop);
    putw16(&pc,0x10100,0x87e4);pc_run(&pc,1);
    CHECK(pc.stop==BAD_PORT&&pc.detail==0x87);
    load("CHECK.COM");pc.r[BP]=0x211;pc.s[SS]=0x2000;
    putw16(&pc,0x20210,0xabcd);
    memcpy(pc.ram+0x10100,"\x8b\x46\xff\x9a\x01\x00\x00\x30",8);
    pc.ram[0x30001]=0xcb;
    pc_run(&pc,2);
    CHECK(pc.s[CS]==0x3000&&pc.r[AX]==0xabcd&&pc.ip==1);
    pc_run(&pc,1);
    CHECK(pc.s[CS]==0x1000&&pc.ip==0x108);
    puts("PASS vector flags, stack, INT/IRET, segment wrap, split REP, divide, bad port, far call");
}
static void compare_run(unsigned n) {
    pc_run(&pc,n);pc_run(&ref,n);
    CHECK(!memcmp(&pc,&ref,offsetof(PC,reference)));
    CHECK(!memcmp(pc.ram,ref.ram,pc.capacity));
    CHECK(!memcmp(pc.cga,ref.cga,sizeof pc.cga));
    CHECK(!memcmp(pc.dirty,ref.dirty,sizeof pc.dirty));
}
static void fast_tests(void) {
    for(unsigned size=RAM;size<=FULL_RAM;size+=FULL_RAM-RAM) {
        CHECK(pc_load(&pc,memory,size,volumes,0,0,"MEMORY.COM","",0x1000));
        pc_run(&pc,200);
        CHECK(pc.stop==DONE&&pc.code==(size==RAM?38:64)&&memory[size-1]==0xa5);
        CHECK(pc_load(&pc,memory,size,volumes,0,0,"LARGE.EXE","",0x1000)==(size==FULL_RAM));
        CHECK(!memory[size-1]);
        if(size==RAM) CHECK(pc.stop==LOAD_ERROR&&pc.detail==8);
        else {pc_run(&pc,1000);CHECK(pc.stop==DONE&&pc.code==7);}
        CHECK(pc_load(&pc,memory,size,volumes,0,0,"CHECK.COM","",0x1000));
        wr(&pc,size,0x88);CHECK(pc.stop==BAD_MEM&&pc.detail==size);
    }
    load("NATIVE.COM");reference_copy();
    compare_run(4096);compare_run(155552);compare_run(5000);
    CHECK(pc.stop==DONE&&pc.code==25);
    load("STRING.COM");reference_copy();
    compare_run(255);compare_run(8191);compare_run(66000);
    CHECK(pc.stop==DONE&&pc.code==9);
    load("CHECK.COM");
    /* Forward overlapping MOVSW at an odd displacement. */
    putw16(&pc,0x10100,0xa5f3);
    pc.r[SI]=0x300;pc.r[DI]=0x301;pc.r[CX]=9;
    for(int i=0;i<20;i++) memory[0x10300+i]=i+1;
    reference_copy();compare_run(9);
    /* A repeated store changes its own opcode to NOP after one write. */
    pc.ip=256;pc.r[DI]=256;pc.r[CX]=3;pc.r[AX]=0x90;
    putw16(&pc,0x10100,0xaaf3);reference_copy();compare_run(2);
    CHECK(pc.r[CX]==2&&pc.ip==257);

    /* DS:[SI] -> DX -> ES:[DI], two advances, DEC CX/JNZ. Split at
       every internal boundary and replace an ADD argument in live code. */
    static const uint8_t stream[]={0x8b,0x14,0x26,0x89,0x15,0x83,0xc6,2,
                                   0x83,0xc7,6,0x49,0x75,0xf2};
    load("CHECK.COM");pc_mode(&pc,4);
    memcpy(memory+0x10100,stream,sizeof stream);
    for(int i=0;i<128;i++) memory[0x10300+i]=i*7;
    pc.s[ES]=CGA>>4;
    for(unsigned n=1;n<=24;n++) {
        pc.ip=256;pc.r[SI]=0x301;pc.r[DI]=1;pc.r[CX]=4;
        reference_copy();compare_run(n);compare_run(24-n);
        CHECK(!pc.stop&&pc.ip==270&&!pc.r[CX]);
    }
    CHECK(pc.accelerated);
    pc.ip=256;pc.r[CX]=3;pc.r[DI]=100;
    memory[0x1010a]=10;
    reference_copy();compare_run(18);CHECK(pc.r[DI]==130);
    /* Invalid second destination must fault on the reference step. */
    pc.ip=256;pc.r[CX]=2;pc.r[DI]=16380;
    reference_copy();compare_run(12);CHECK(pc.stop==BAD_MEM);

    load("CHECK.COM");
    memcpy(memory+0x10100,"\xd3\xe0\x01\xc3\x83\xc3\xff\xfe\xc9\x75\x03",11);
    for(int i=0;i<256;i++) {
        pc.ip=256;pc.flags=0xad7;pc.r[CX]=i;pc.r[AX]=0x9357;pc.r[BX]=0x8731;
        reference_copy();compare_run(i%6);compare_run(5-i%6);
    }
    puts("PASS memory tiers, MZ minimum, loop invalidation, bounds, REP overlap and flags");
}
static void dos_tests(void) {
    load("CHECK.COM");
    pc.r[BX]=0x1000;pc.r[AX]=0x4a00;pc_int(&pc,33);
    pc.r[BX]=64;pc.r[AX]=0x4800;pc_int(&pc,33);
    CHECK(!(pc.flags&CF)&&pc.r[AX]==0x2000);
    pc.s[ES]=pc.r[AX];pc.r[AX]=0x4900;pc_int(&pc,33);
    CHECK(!(pc.flags&CF));
    pc.r[DX]=0x200;
    strcpy((char *)pc.ram+0x10200,"A:\\SPLIT.TXT");
    pc.r[AX]=0x4e00;pc_int(&pc,33);
    CHECK(!(pc.flags&CF)&&!strcmp((char *)pc.ram+pc.dta+30,"SPLIT.TXT"));
    pc.r[AX]=0x4f00;pc_int(&pc,33);CHECK(pc.r[AX]==18&&(pc.flags&CF));
    pc.r[AX]=0x3d02;pc_int(&pc,33);
    CHECK((pc.flags&CF)&&pc.r[AX]==5);
    pc.r[AX]=0x3d00;pc_int(&pc,33);CHECK(pc.r[AX]==5&&!(pc.flags&CF));
    pc.r[BX]=5;pc.r[CX]=600;pc.r[DX]=0xffff;pc.r[AX]=0x3f00;pc_int(&pc,33);
    CHECK(pc.flags&CF);
    pc.r[DX]=500;pc.r[AX]=0x3f00;pc_int(&pc,33);
    CHECK(pc.r[AX]==519&&!memcmp(pc.ram+65536+1007,"MZ READ PASS",12));
    pc.r[AX]=0x3f00;pc_int(&pc,33);CHECK(!pc.r[AX]);
    pc_run(&pc,20);CHECK(!pc.files[0].vol);
    load("LOOP.COM");
    pc.r[AX]=0x600;pc.r[DX]=255;pc_int(&pc,33);CHECK(pc.flags&ZF);
    pc_key(&pc,'X',45);pc.r[AX]=0x600;pc_int(&pc,33);
    CHECK(!(pc.flags&ZF)&&lo(pc.r[AX])=='X');
    puts("PASS allocation, readonly, range, fragmented read, EOF, exit cleanup");
}
static void devices(void) {
    load("DEVICE.COM");
    pc_run(&pc,500);CHECK(!pc.stop&&!pc.waiting&&pc.cga[326]=='P');
    pc_time(&pc,20);pc_run(&pc,200);
    CHECK(pc.waiting&&pc.cga[0]=='T');
    unsigned n=pc.steps;
    pc_run(&pc,5000);CHECK(pc.steps==n);
    pc_key(&pc,' ',57);pc_run(&pc,10000);
    CHECK(pc.mode==4&&pc.pit==2712&&pc.speaker==3&&pc.mouse_on);
    pc_key(&pc,0,185);CHECK(pc.head==pc.tail&&pc_in(&pc,0x60)==185);
    memset(indexed,0xaa,sizeof indexed);
    reference_copy();
    uint32_t table[16]={42,12,89};
    pc_palette(&ref,table,1);CHECK(table[15]==0xffffff&&table[0]==0);
    pc_draw(&pc,&mac);pc_draw(&ref,&color);
    CHECK(pc.view.x==96&&pc.view.y==71&&ref.view.y==40&&ref.view.h==400);
    CHECK(!memcmp(pc.cga,ref.cga,16384)&&!memcmp(pc.r,ref.r,sizeof pc.r));
    unsigned m=hash(mono,sizeof mono),c=hash(indexed,sizeof indexed);
    printf("mono=%08x indexed=%08x\n",m,c);
    CHECK(m==0x76d60e05&&c==0x45405bc5);
    uint8_t *row=indexed+40*648;
    CHECK(!row[0]&&!row[1]&&row[2]==11&&row[4]==13&&row[6]==15&&row[639]==15);
    CHECK(!memcmp(row,row+648,640)&&row[399*648]==0&&row[399*648+639]==15);
    for(int i=0;i<480;i++) CHECK(indexed[i*648+640]==0xaa);
    CHECK(!indexed[39*648+500]&&!indexed[440*648+500]);
    ref.aspect=1;ref.dirty_all=1;pc_draw(&ref,&color);
    CHECK(ref.view.h==480&&ref.view.y==0&&indexed[479*648+639]==15);
    ref.aspect=0;
    pc_palette(&ref,table,0);CHECK(table[0]==42&&table[2]==89);
    Surface alt=mac;alt.pixels=other;ref.dirty_all=1;pc_draw(&ref,&alt);
    CHECK(!memcmp(mono,other,sizeof mono));
    CHECK(!pc_draw(&pc,&mac).w);
    for(int i=0;i<2;i++) {
        unsigned a=CGA+8192*i+240;
        wr(&pc,a,0xff);
        Box d=pc_draw(&pc,&mac);
        CHECK(d.x==96&&d.w==8&&d.y==77+i&&d.h==1&&rd(&pc,a)==255);
        wr(&pc,a,0x1b);pc_draw(&pc,&mac);
    }
    /* An odd word store changes both ends of two even scanlines. */
    unsigned old=word(&pc,CGA+79);
    putw16(&pc,CGA+79,old^65535);
    Box span=pc_draw(&pc,&mac);
    CHECK(span.x==96&&span.w==320&&span.y==71&&span.h==3);
    reference_copy();ref.dirty_all=1;pc_draw(&ref,&alt);
    CHECK(!memcmp(mono,other,sizeof mono));
    putw16(&pc,CGA+79,old);pc_draw(&pc,&mac);
    reference_copy();
    pc_mouse(&pc,-1,-1,0);CHECK(!pc.mx&&!pc.my);
    pc_mouse(&pc,415,270,0);CHECK(pc.mx==639&&pc.my==199);
    pc_mouse(&pc,192,140,1);pc_mouse(&ref,192,140,1);
    pc_run(&pc,100);pc_run(&ref,100);
    CHECK(pc.waiting&&!pc.speaker&&pc.palette==16&&!memcmp(pc.r,ref.r,sizeof pc.r));
    CHECK(pc_draw(&pc,&mac).w&&hash(mono,sizeof mono)!=m&&pc.cga[0]==0x1b);
    pc.r[AX]=7;pc.r[CX]=10;pc.r[DX]=20;pc_int(&pc,0x33);
    pc_mouse(&pc,512,342,0);CHECK(pc.mx==20);
    pc_key(&pc,' ',57);pc_run(&pc,100);pc_draw(&pc,&mac);
    CHECK(pc.mode==6&&!(mono[71*64]&128)&&!(mono[270*64+63]&1));
    pc_key(&pc,' ',57);pc_run(&pc,5000);pc_draw(&pc,&mac);
    CHECK(pc.mode==7&&pc.waiting&&!pc.hpage);
    unsigned page=hash(pc.herc,65536),frame=hash(mono,sizeof mono);
    for(int i=0;i<4;i++) CHECK(rd(&pc,HGC+8192*i)==255);
    pc_key(&pc,13,28);pc_run(&pc,50);pc_draw(&pc,&mac);
    CHECK(pc.hpage&&page==hash(pc.herc,65536)&&frame!=hash(mono,sizeof mono));
    pc_key(&pc,13,28);pc_run(&pc,50);CHECK(pc.stop==DONE&&pc.code==51);
    pc_mode(&pc,5);pc_draw(&pc,&mac);
    pc_out(&pc,0x3d8,10);CHECK(pc.mode==4);
    pc_out(&pc,0x3d8,14);CHECK(pc.mode==5);
    unsigned v=pc_in(&pc,0x3da);
    for(int i=0;i<15;i++) pc_in(&pc,0x3da);
    CHECK((v^pc_in(&pc,0x3da))&8);
    pc_mode(&pc,3);
    pc.r[AX]=0x0200;pc.r[DX]=0x184f;pc_int(&pc,16);
    pc.r[AX]=0xe41;pc_int(&pc,16);
    CHECK(pc.cursor==1920&&pc.cga[3838]=='A');
    puts("PASS text, clock, keyboard, CGA, indexed, palette, surface edges, speaker, mouse and Hercules");
}

int main(int argc,char **argv) {
    CHECK(argc==2 && (disk=fopen(argv[1],"rb")));
    CHECK(pc_load(&pc,memory,RAM,volumes,0,0,"A:\\CHECK.COM","",0x1000));
    pc_run(&pc,100);
    CHECK(pc.stop==DONE && pc.code==42 && !strcmp(pc.output,"BRANCH OK") && pc.steps==8);
    puts("PASS FAT12 COM");
    for(unsigned seg=0x800;seg<=0x1800;seg+=0x1000) {
        CHECK(pc_load(&pc,memory,RAM,volumes,0,0,"READ.EXE","",seg));
        CHECK(word(&pc,seg*16+257)==seg+20);
        pc_run(&pc,1000);
        printf("MZ stop=%u pc=%04x:%04x detail=%x result=%s\n",pc.stop,pc.s[CS],pc.start,pc.detail,pc.output);
        CHECK(pc.stop==DONE&&pc.code==7&&!strcmp(pc.output,"MZ READ PASS"));
        for(int i=0;i<8;i++) CHECK(!pc.files[i].vol);
    }
    const char *bad[]={"SHORT.EXE","RELOC.EXE","SPACE.EXE","BADIP.EXE","BADSP.EXE","PAGE.EXE",
                       "NE.EXE","LE.EXE","LX.EXE","PE.EXE","BIG.COM","ABSENT.COM"};
    for(unsigned i=0;i<sizeof bad/sizeof *bad;i++) {
        CHECK(!pc_load(&pc,memory,RAM,volumes,0,0,bad[i],"",0x1000));
        CHECK(pc.stop==LOAD_ERROR&&pc.steps==0);
    }
    cpu_tests();fast_tests();dos_tests();devices();
    Entry root[MAX_FILES];
    int count=list(volumes,0,root),hello=0,game=0;
    CHECK(count>0);
    for(int i=0;i<count;i++) {
        hello|=!compare(root[i].name,"HELLO.COM");
        game|=!compare(root[i].name,"CGTRIS.EXE");
    }
    if(hello) {
        load("HELLO.COM");
        pc_run(&pc,30);CHECK(pc.stop==DONE&&!strcmp(pc.output,"hello, world\r\n"));
    }
    if(game) {
        load("CGTRIS.EXE");
        reference_copy();
        for(int i=0;i<30&&!pc.stop;i++) {
            pc.ticks=i;
            putw16(&pc,0x46c,i);
            ref.ticks=i;putw16(&ref,0x46c,i);
            if(i==6) { pc_key(&pc,0,75);pc_key(&ref,0,75); }
            for(int j=0;j<100;j++) {
                pc_run(&pc,250);pc_run(&ref,250);
                CHECK(!memcmp(&pc,&ref,offsetof(PC,reference)));
                CHECK(pc.ip==ref.ip);
            }
            CHECK(!memcmp(pc.ram,ref.ram,RAM)&&!memcmp(pc.cga,ref.cga,16384));
            unsigned hash=0;
            for(int j=0;j<16384;j++) hash=33*hash+pc.cga[j];
            printf("game steps=%u stop=%u %04x:%04x detail=%x ax=%04x bx=%04x ds=%04x mode=%u hash=%x\n",
                pc.steps,pc.stop,pc.s[CS],pc.start,pc.detail,pc.r[AX],pc.r[BX],pc.s[DS],pc.mode,hash);
        }
        CHECK(!pc.stop&&pc.mode==4&&pc.head==1&&pc.accelerated>0);
        pc_key(&pc,27,1);pc_run(&pc,300000);CHECK(pc.waiting);
        pc_key(&pc,32,57);pc_run(&pc,10000);CHECK(pc.stop==DONE&&pc.code==0);
        puts("PASS dual interpreter replay, arrow, Escape, Space and exit");
    }
    return 0;
}
