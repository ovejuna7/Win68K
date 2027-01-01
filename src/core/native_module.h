#ifndef WIN68K_NATIVE_MODULE_H
#define WIN68K_NATIVE_MODULE_H
#include "native_image.h"

/* Trusted resident catalog. The disk supplies bytes only. ABI 1 supports
   a fixed link address, one even entry, a read-only prefix and private
   writable tail. The only allowed dependency is the resident desktop.
   Optional-to-optional edges (including self edges) are rejected. */
enum { MODULE_ABI=1, MODULE_DESKTOP=1, MODULE_REFS=12 };
enum { MOD_EMPTY,MOD_LOADING,MOD_READY,MOD_DRAINING };
enum { MOD_CALL=1,MOD_HANDLE,MOD_PIN,MOD_CALLBACK,MOD_TIMER,MOD_WORK,MOD_DEPENDENT };
typedef struct {
    unsigned abi,id,cpu,requires;
    uintptr_t address;
    unsigned bytes,immutable,resident,entry;
    uint32_t checksum;
} ModuleSpec;
typedef struct {
    unsigned generation,serial,index,kind;
} ModuleRef;
typedef struct {
    uint8_t *base;
    unsigned capacity,file_limit,cpu;
    void (*sync)(void);
} ModuleHost;
typedef struct {
    ModuleHost host;
    const ModuleSpec *image;
    unsigned state,generation,serial,cancelled;
    struct { unsigned token,kind; } refs[MODULE_REFS];
    void (*cleanup)(uint8_t *,unsigned);
} ModuleSlot;
static inline int module_current(const ModuleSlot *slot,unsigned generation) {
    return slot->state==MOD_READY&&generation==slot->generation;
}
static inline int module_hold(ModuleSlot *slot,unsigned generation,unsigned kind,ModuleRef *out) {
    if(!module_current(slot,generation)||!out||!kind||kind>MOD_DEPENDENT||
       slot->serial==UINT32_MAX) return 0;
    for(unsigned i=0;i<MODULE_REFS;i++) if(!slot->refs[i].token) {
        slot->refs[i].token=++slot->serial;
        slot->refs[i].kind=kind;
        *out=(ModuleRef){generation,slot->serial,i,kind};
        return 1;
    }
    return 0;
}
static inline int module_live(const ModuleSlot *slot,ModuleRef ref) {
    return module_current(slot,ref.generation)&&ref.index<MODULE_REFS&&ref.serial&&
           slot->refs[ref.index].token==ref.serial&&slot->refs[ref.index].kind==ref.kind;
}
static inline int module_release(ModuleSlot *slot,ModuleRef ref) {
    if(!module_live(slot,ref)) return 0;
    slot->refs[ref.index].token=0;
    return 1;
}
static inline uint8_t *module_entry(ModuleSlot *slot,ModuleRef ref) {
    if(ref.kind!=MOD_CALL||!module_live(slot,ref)) return 0;
    return slot->host.base+slot->image->entry;
}
static inline void module_clear(ModuleSlot *slot) {
    const ModuleSpec *spec=slot->image;
    slot->state=MOD_DRAINING;
    if(slot->cleanup) slot->cleanup(slot->host.base+spec->immutable,spec->resident-spec->immutable);
    for(unsigned i=0;i<spec->resident;i++) slot->host.base[i]=0;
    slot->host.sync();
    slot->cleanup=0;
    slot->image=0;
    slot->state=MOD_EMPTY;
}
static inline int module_evict(ModuleSlot *slot) {
    if(slot->state==MOD_EMPTY) return 1;
    if(slot->state!=MOD_READY) return 0;
    for(unsigned i=0;i<MODULE_REFS;i++) if(slot->refs[i].token) return 0;
    module_clear(slot);
    return 1;
}
static inline int module_cancel(ModuleSlot *slot) {
    if(slot->state!=MOD_LOADING) return 0;
    slot->cancelled=1;
    return 1;
}
/* The caller owns the file and closes it after this returns. A failed
   replacement leaves an empty slot. A busy slot is never displaced.
   Catalog descriptors and lifecycle hooks must remain resident. */
static inline unsigned module_load(ModuleSlot *slot,const ModuleSpec *spec,ImageRead read,
        void *source,int (*prepare)(uint8_t *,unsigned),void (*cleanup)(uint8_t *,unsigned)) {
    if(slot->state==MOD_READY&&slot->image==spec) return slot->generation;
    if(!module_evict(slot)) return 0;
    const ModuleHost *h=&slot->host;
    if(!spec||spec->abi!=MODULE_ABI||spec->id<=MODULE_DESKTOP||
       (spec->cpu!=30&&spec->cpu!=40)||spec->cpu>h->cpu||
       (spec->requires&~MODULE_DESKTOP)||spec->address!=(uintptr_t)h->base||
       !h->sync||spec->bytes>h->file_limit||spec->immutable>spec->bytes||
       spec->immutable<2||spec->entry>spec->immutable-2||(spec->entry&1)||
       slot->generation==UINT32_MAX||(prepare&&!cleanup)) return 0;
    slot->state=MOD_LOADING;
    slot->cancelled=0;
    if(!native_install(h->base,h->capacity,spec->bytes,spec->resident,spec->checksum,read,source)) {
        h->sync();
        slot->state=MOD_EMPTY;
        return 0;
    }
    slot->image=spec;
    h->sync();
    if(!slot->cancelled&&prepare) {
        slot->cleanup=cleanup;
        if(!prepare(h->base+spec->immutable,spec->resident-spec->immutable)) slot->cancelled=1;
    }
    if(slot->cancelled) {
        module_clear(slot);
        return 0;
    }
    slot->generation++;
    slot->serial=0;
    slot->state=MOD_READY;
    return slot->generation;
}
#endif
