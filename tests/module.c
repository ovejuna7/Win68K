#include <stdio.h>
#include <string.h>
#include "../src/core/native_module.h"

#define CHECK(x) do {if(!(x)) {fprintf(stderr,"failed line %d %s\n",__LINE__,#x);return 1;}} while(0)
static ModuleSlot slot;
static ModuleSpec image;
static unsigned syncs,reads,reentered,prepared,cleaned,failure;
static void sync_code(void) {syncs++;}
static int read_image(void *context,uint8_t *out,unsigned length) {
    (void)context;
    reads++;
    if(failure==1) length--;
    if(failure==2) module_cancel(&slot);
    for(unsigned i=0;i<length;i++) out[i]=i+1;
    return (int)length;
}
static int blocked(void) {
    ModuleRef ref;
    return !module_evict(&slot)&&!module_load(&slot,&image,read_image,0,0,0)&&
           !module_hold(&slot,slot.generation,MOD_CALL,&ref);
}
static int prepare(uint8_t *data,unsigned size) {
    prepared++;
    if(!blocked()) reentered++;
    if(size!=8||data[0]!=5||data[4]!=0) return 0;
    data[7]=99;
    if(failure==3) module_cancel(&slot);
    return failure!=4;
}
static void cleanup(uint8_t *data,unsigned size) {
    if(!blocked()||size!=8||data[7]!=99) reentered++;
    cleaned++;
}
static unsigned load(const ModuleSpec *spec) {
    return module_load(&slot,spec,read_image,0,prepare,cleanup);
}
int main(void) {
    uint32_t words[6];
    memset(words,0xa5,sizeof words);
    uint8_t *base=(uint8_t *)(words+1);
    slot.host=(ModuleHost){base,16,8,30,sync_code};
    image=(ModuleSpec){MODULE_ABI,2,30,MODULE_DESKTOP,(uintptr_t)base,8,4,12,2,0};
    for(unsigned j=1;j<=8;j++) image.checksum=image.checksum*33+j;
    ModuleSpec bad;
    #define REJECT(field,x) do {bad=image;bad.field=(x);CHECK(!load(&bad)&&!reads&&slot.state==MOD_EMPTY);} while(0)
    REJECT(abi,2);REJECT(id,1);REJECT(address,image.address+4);REJECT(cpu,40);REJECT(cpu,20);
    REJECT(immutable,9);REJECT(immutable,0);REJECT(entry,1);REJECT(entry,4);
    REJECT(bytes,9);REJECT(resident,20);REJECT(resident,11);REJECT(bytes,0);
    REJECT(requires,2);REJECT(requires,4);
    CHECK(!module_load(&slot,&image,read_image,0,prepare,0));
    CHECK(!module_cancel(&slot)&&words[1]==0xa5a5a5a5u);
    for(failure=1;failure<=4;failure++) {
        CHECK(!load(&image)&&slot.state==MOD_EMPTY&&prepared==cleaned&&!reentered);
        CHECK(words[0]==0xa5a5a5a5u&&words[4]==0xa5a5a5a5u);
        for(unsigned i=0;i<12;i++) CHECK(!base[i]);
    }
    failure=0;
    ModuleRef stale={0};
    for(unsigned cycle=0;cycle<64;cycle++) {
        unsigned gen=load(&image),prev=reads;
        CHECK(gen&&load(&image)==gen&&reads==prev);
        ModuleRef refs[MODULE_REFS],extra;
        for(unsigned i=0;i<MODULE_REFS;i++)
            CHECK(module_hold(&slot,gen,i%MOD_DEPENDENT+1,&refs[i]));
        CHECK(!module_hold(&slot,gen,MOD_CALL,&extra)&&!module_evict(&slot));
        CHECK(module_entry(&slot,refs[0])==base+2&&!module_entry(&slot,refs[1]));
        CHECK(!module_live(&slot,stale)&&!module_release(&slot,stale));
        CHECK(!load(&bad)&&module_current(&slot,gen));
        for(unsigned i=0;i<MODULE_REFS;i++) {
            stale=refs[cycle&1?i:MODULE_REFS-1-i];
            CHECK(!module_evict(&slot)&&module_release(&slot,stale)&&!module_release(&slot,stale));
        }
        CHECK(module_hold(&slot,gen,MOD_CALL,&extra)&&!module_entry(&slot,stale));
        CHECK(module_release(&slot,extra));
        bad=image;bad.checksum++;
        CHECK(!load(&bad)&&!module_entry(&slot,extra)&&!module_hold(&slot,gen,MOD_CALL,&extra));
        CHECK(!reentered&&cleaned==prepared&&slot.state==MOD_EMPTY&&words[4]==0xa5a5a5a5u);
    }
    CHECK(syncs>=reads&&words[0]==0xa5a5a5a5u&&words[5]==0xa5a5a5a5u);
    printf("PASS 64 native replacement cycles, %u reads, %u init and rollback, %u syncs\n",reads,cleaned,syncs);
    return 0;
}
