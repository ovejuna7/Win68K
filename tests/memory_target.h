/* Isolated images only. No tasks have started. Exercise the production
   allocator in the same RAM used by the first guest on this profile. */
#include "pc.h"
#include "../src/platform/se30/reservations.h"
#include <stddef.h>
extern unsigned rom_memtop(void),rom_bufptr(void),rom_ticks(void);
extern void *memset(void *,int,size_t);
extern int load_cache(unsigned);
#define VERIFY(x) do { if(!(x)) return __LINE__; } while(0)
__attribute__((section(".deskart"),noinline))
unsigned memory_test(volatile unsigned *out) {
    Memory m=ram_plan(rom_memtop(),rom_bufptr(),RAM,FULL_RAM);
    PC *p=(PC *)(uintptr_t)(m.capacity==FULL_RAM?SE30_EXPANDED:SE30_GUEST);
    memset(p,0,sizeof *p);
    p->capacity=p->ne.workspace_size=m.capacity;
    p->ram=p->ne.workspace=(uint8_t *)(p+1);
    p->ne.active=1;
    p->ram[m.capacity]=0x65;
    out[0]=m.top;out[1]=m.limit;out[2]=m.capacity;out[3]=m.slots;
    VERIFY(load_cache(m.slots)&&!load_cache(m.slots));
    VERIFY(!borrow_scratch(CANVAS,21888)&&load_cache(0)&&!load_cache(0));
    unsigned token=borrow_scratch(CANVAS,21888);
    VERIFY(token&&!load_cache(m.slots)&&surrender(&scratch_lease,CANVAS,token));
    unsigned start=rom_ticks(),max=0;
    for(unsigned cycle=0;cycle<4096;cycle++) {
        unsigned before=rom_ticks();
        p->ne.arena=85488;
        VERIFY(pc_reserve_stage(p,m.capacity-85488)==85488&&p->ne.arena==m.capacity);
        VERIFY(!pc_reserve_stage(p,1)&&!pc_reserve_stage(p,~0u)&&p->ne.arena==m.capacity);
        unsigned elapsed=rom_ticks()-before;
        if(elapsed>max) max=elapsed;
    }
    out[4]=rom_ticks()-start;out[5]=max;
    start=rom_ticks();
    unsigned sum=0;
    volatile unsigned offset=85488;
    p->ram[offset]=3;
    for(unsigned i=0;i<131072;i++) {
        uint8_t *b=guest_buffer(p->ram,p->capacity,offset,4,G_READ);
        VERIFY(b);
        sum+=*b;
    }
    out[6]=rom_ticks()-start;out[7]=sum;
    VERIFY(sum==393216&&!guest_buffer(p->ram,p->capacity,m.capacity-1,2,G_WRITE));
    p->ne.arena=85488;
    if(m.capacity==RAM) {
        for(int i=0;i<8;i++) {
            VERIFY(pc_compact(p,1));
            p->ram[COMPACT_RAM]=0x5a;
            VERIFY(!pc_reserve_stage(p,COMPACT_RAM-85487)&&p->ram[COMPACT_RAM]==0x5a);
            VERIFY(pc_compact(p,0)&&!p->ram[COMPACT_RAM]&&p->ne.workspace_size==RAM);
        }
    }
    VERIFY(p->ram[m.capacity]==0x65&&!scratch_lease.owner);
    return 0;
}
