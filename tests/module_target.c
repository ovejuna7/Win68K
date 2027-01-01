/* A second original native application for isolated image tests. The
   complete 68030 function is moveq #42,d0 / rts. Replace the same bytes
   with moveq #7,d0 to make stale instruction fetches observable. */
#include "module.h"
#include "se30_layout.h"
#include "../src/platform/se30/modules.h"
extern unsigned rom_ticks(void);
#define CHECK(x) do {if(!(x)) return __LINE__+1000;}while(0)
static int fixture_read(void *context,uint8_t *dest,unsigned size) {
    uint8_t *data=context;
    if(size!=4) return -1;
    for(unsigned i=0;i<size;i++) dest[i]=data[i];
    return 4;
}
static unsigned checksum(const uint8_t *data,unsigned size) {
    unsigned h=0;
    for(unsigned i=0;i<size;i++) h=h*33+data[i];
    return h;
}
static int invoke(ModuleSlot *slot,unsigned generation,int expected) {
    ModuleRef call;
    if(!module_hold(slot,generation,MOD_CALL,&call)) return 0;
    int (*fn)(void)=(int (*)(void))module_entry(slot,call);
    int ok=fn&&fn()==expected;
    return module_release(slot,call)&&ok;
}
static int play(Surface *scene,const uint8_t *art,ModuleSlot *slot) {
    volatile unsigned trace[28]={0};
    SolFrame frame={.screen=scene,.resources=art,.ticks=rom_ticks(),.enter=1,.trace=trace};
    if(!sol_load()||module_evict(slot)) return 0;
    sol_frame(&frame);
    if(!frame.dirty.w||trace[0]!=24||trace[7]!=3||frame.exit) return 0;
    frame.enter=0;frame.x=480;frame.y=7;frame.pressed=frame.clicked=1;
    sol_frame(&frame);
    if(!frame.exit||!frame.resume||module_evict(slot)||!sol_load()) return 0;
    frame=(SolFrame){.screen=scene,.resources=art,.ticks=rom_ticks(),.enter=1,.trace=trace};
    sol_frame(&frame);
    frame.enter=0;frame.key=27;
    sol_frame(&frame);
    return frame.exit&&!frame.resume;
}
unsigned module_test(Surface *scene,const uint8_t *art,volatile unsigned *out) {
    ModuleSlot *slot=platform_module_slot();
    unsigned original=checksum((const uint8_t *)SE30_DESKTOP,SE30_RESERVED-SE30_DESKTOP);
    uint8_t code[]={0x70,42,0x4e,0x75};
    ModuleSpec test={MODULE_ABI,3,30,MODULE_DESKTOP,SE30_NATIVE,4,4,8,0,checksum(code,4)};
    unsigned start=rom_ticks();
    CHECK(play(scene,art,slot));
    out[0]=rom_ticks()-start;
    unsigned first=slot->generation;
    ModuleRef stale;
    CHECK(module_hold(slot,first,MOD_CALLBACK,&stale)&&!module_evict(slot));
    CHECK(module_release(slot,stale));
    start=rom_ticks();
    CHECK(play(scene,art,slot)&&slot->generation==first);
    out[1]=rom_ticks()-start;
    unsigned gen=module_load(slot,&test,fixture_read,code,0,0);
    CHECK(gen>first&&!module_live(slot,stale)&&invoke(slot,gen,42));
    CHECK(!module_hold(slot,first,MOD_CALL,&stale)&&module_evict(slot));
    code[1]=7;
    CHECK(!module_load(slot,&test,fixture_read,code,0,0)&&slot->state==MOD_EMPTY);
    CHECK(!invoke(slot,gen,42));
    test.checksum=checksum(code,4);
    gen=module_load(slot,&test,fixture_read,code,0,0);
    CHECK(gen&&invoke(slot,gen,7));
    CHECK(module_hold(slot,gen,MOD_CALLBACK,&stale)&&module_release(slot,stale));
    CHECK(play(scene,art,slot)&&!module_live(slot,stale)&&slot->generation>gen);
    CHECK(module_evict(slot)&&!invoke(slot,gen,7));
    CHECK(original==checksum((const uint8_t *)SE30_DESKTOP,SE30_RESERVED-SE30_DESKTOP));
    out[2]=slot->generation;out[3]=slot->host.cpu;out[4]=sizeof *slot;
    return 0;
}
