#include "display.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"FAILED line %d: %s\n",__LINE__,#x); exit(1);} } while(0)

static Desktop ui;
static uint8_t mem[648*480+32], reference[sizeof mem];
static uint8_t video[660*480+32];
static Display output;
static int frames;

static void step(int event,int x,int y) {
    desktop_event(&ui,event,x,y);
    Box dirty=ui.dirty;
    desktop_paint(&ui,0);
    present(&output,ui.screen,dirty,0,0,0,(Box){0,0,0,0});
    Desktop ref=ui;
    ref.screen.pixels=reference+16;
    memset(reference,0xb5,sizeof reference);
    desktop_paint(&ref,1);
    CHECK(memcmp(mem,reference,sizeof mem)==0);
    int bytes=(ui.screen.width*ui.screen.depth+7)/8;
    for(int j=0;j<ui.screen.height;j++) {
        uint8_t *row=output.video.pixels+j*output.video.stride;
        CHECK(!memcmp(row,ref.screen.pixels+j*ref.screen.stride,bytes));
        for(int k=bytes;k<output.video.stride;k++) CHECK(row[k]==0xb5);
    }
    frames++;
}
static void overlays(void) {
    Surface s=ui.screen;
    Box empty={0,0,0,0}, r=ui.window[1];
    int bytes=(s.width*s.depth+7)/8;
    for(int i=0;i<20;i++) {
        int x=i<10?r.x+i:s.width-(i-9),y=i<10?r.y:s.height-1;
        present(&output,s,empty,x,y,1,r);
        CHECK(output.written>0);
        CHECK(!memcmp(mem,reference,sizeof mem));
        present(&output,s,empty,x,y,1,r);
        CHECK(!output.written);
        r.x+=2;
    }
    present(&output,s,empty,0,0,0,empty);
    for(int y=0;y<s.height;y++) {
        uint8_t *row=output.video.pixels+y*output.video.stride;
        CHECK(!memcmp(row,s.pixels+y*s.stride,bytes));
        for(int i=bytes;i<output.video.stride;i++) CHECK(row[i]==0xb5);
    }
    CHECK(!memcmp(mem,reference,sizeof mem));
}
static void drag(int x,int y) {
    Box w=ui.window[ui.focus];
    step(DOWN,w.x+30,w.y+10);
    CHECK(ui.capture==MOVE_TITLE);
    step(MOVE,x+30,y+10);
    step(UP,x+30,y+10);
    CHECK(ui.capture==IDLE);
}
static void replay(int width,int height,int stride,int depth) {
    memset(mem,0xb5,sizeof mem);
    Surface s={mem+16,width,height,stride,depth};
    CHECK(desktop_init(&ui,s));
    memset(video,0xb5,sizeof video);
    CHECK(display_init(&output,(Surface){video+16,width,height,stride+4,depth},s));
    frames=0;
    step(MOVE,0,0);
    CHECK(ui.count==0);
    overlays();
    Box w=ui.window[COUNTER];
    for(int i=0;i<2;i++) {
        step(DOWN,w.x+66,w.y+90);
        step(UP,w.x+66,w.y+90);
    }
    step(SPACE_DOWN,0,0);
    step(SPACE_DOWN,0,0);
    CHECK(ui.pressed && ui.count==2);
    step(SPACE_UP,0,0);
    CHECK(ui.count==3 && !ui.pressed && !ui.capture);
    step(SPACE_DOWN,0,0);
    step(ESC_KEY,0,0);
    step(SPACE_UP,0,0);
    CHECK(ui.count==3);
    if(stride==64) {
        FILE *f=fopen(height==342?"counter.raw":"window.raw","wb");
        size_t bytes=(size_t)stride*height;
        CHECK(f && fwrite(s.pixels,1,bytes,f)==bytes && fclose(f)==0);
    }
    for(int i=0;i<10000;i++) {
        desktop_event(&ui,ENTER_KEY,0,0);
        CHECK(ui.dirty.w<=72 && ui.dirty.h==21);
        if(ui.count==0 || ui.count==10 || ui.count==100 || ui.count==1000) {
            step(MOVE,0,0);
        }
    }
    step(MOVE,0,0);
    CHECK(ui.count==3);
    step(DOWN,w.x+66,w.y+90);
    step(MOVE,-200,-200);
    step(UP,-200,-200);
    CHECK(ui.count==3 && !ui.capture);
    step(DOWN,w.x+66,w.y+90);
    step(ESC_KEY,0,0);
    step(UP,w.x+66,w.y+90);
    CHECK(ui.count==3);
    drag(120,100); drag(w.x,w.y);
    step(TAB_KEY,0,0); CHECK(ui.focus==MAIN_GROUP);
    step(TAB_KEY,0,0); CHECK(ui.focus==COUNTER);
    drag(-400,-400); CHECK(!ui.window[1].x && !ui.window[1].y);
    drag(1200,900); CHECK(ui.window[1].x==width-w.w && ui.window[1].y==height-w.h);
    for(int i=0;i<100;i++) drag((i*71)%(width+100)-50,(i*43)%(height+100)-50);
    for(int i=0;i<100;i++) {
        w=ui.window[1];
        step(DOWN,w.x+8,w.y+10); step(UP,w.x+8,w.y+10);
        CHECK(!ui.open && ui.focus==MAIN_GROUP);
        step(ENTER_KEY,0,0);
        CHECK(ui.open && ui.focus==COUNTER);
    }
    printf("%dx%d depth %d stride %d: %d full-redraw comparisons passed, state %zu bytes\n",
           width,height,depth,stride,frames,sizeof ui);
}
int main(void) {
    CHECK(!desktop_init(&ui,(Surface){mem,512,342,63,1}));
    CHECK(!desktop_init(&ui,(Surface){mem,512,342,512,4}));
    uint8_t bits[2]={0,0};
    fill(&(Surface){bits,16,1,2,1},(Box){0,0,16,1},(Box){2,0,9,1},INK);
    CHECK(bits[0]==0x3f && bits[1]==0xe0);
    replay(512,342,64,1);
    replay(504,314,64,1);
    replay(511,342,68,1);
    replay(640,480,648,8);
    return 0;
}
