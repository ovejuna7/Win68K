/* A fixed-address image for this build, loaded through DOS/68K file I/O. */
#include "winfile.h"
#include "module.h"
#include "modules.h"
#include "sol_image.h"
#include "../../core/se30_layout.h"
#include "reservations.h"
static ModuleRef session;
#if SOL_BYTES > 0
static const ModuleSpec solitaire={
    MODULE_ABI,2,30,MODULE_DESKTOP,SE30_NATIVE,
    SOL_BYTES,SOL_IMMUTABLE,SOL_RESIDENT,0,SOL_SUM
};
static int read_native(void *source,uint8_t *dest,unsigned count) {
    return read_file((File *)source,dest,count);
}
_Static_assert(SOL_BYTES<=SE30_NATIVE_FILE && SOL_BYTES<=SOL_RESIDENT &&
               SOL_RESIDENT<=SE30_DESKTOP-SE30_NATIVE,"invalid native module extent");
#endif
int sol_load(void) {
#if SOL_BYTES > 0
    static Entry entries[MAX_FILES];
    ModuleSlot *slot=platform_module_slot();
    if(slot->image==&solitaire&&slot->state==MOD_READY) {
        if(module_live(slot,session)) return 1;
        return module_hold(slot,slot->generation,MOD_HANDLE,&session);
    }
    Volume *v=app.disks+SYSTEM;
    int n=list(v,0,entries),folder=0;
    for(int i=0;i<n;i++) if(entries[i].folder&&!compare(entries[i].name,"WINDOWS")) folder=entries[i].id;
    if(!folder) return 0;
    n=list(v,folder,entries);
    for(int i=0;i<n;i++) if(!compare(entries[i].name,"SOL.68K")&&entries[i].size==SOL_BYTES) {
        File file;
        if(!open_file(&file,v,entries+i,0)) return 0;
        unsigned generation=module_load(slot,&solitaire,read_native,&file,0,0);
        close_file(&file);
        return generation&&module_hold(slot,generation,MOD_HANDLE,&session);
    }
#endif
    return 0;
}
void sol_frame(SolFrame *frame) {
    ModuleSlot *slot=platform_module_slot();
    ModuleRef call;
    if(!module_live(slot,session)) {frame->exit=1;return;}
    if(scratch_lease.owner||!module_hold(slot,session.generation,MOD_CALL,&call)) return;
    unsigned ticket=0;
    Surface *dest=frame->screen;
    /* The native module owns a packed 512 x 342 ABI. Its private
       canvas can borrow the floppy cache outside executable loading. */
    Surface mono={(uint8_t *)SE30_CACHE,512,342,64,1};
    if(dest->depth==8) {
        extern void pc_discard_native(void);
        ticket=borrow_scratch(CANVAS,64*342);
        if(!ticket) {module_release(slot,call);return;}
        pc_discard_native();
        frame->screen=&mono;
    }
    SolEntry entry=(SolEntry)module_entry(slot,call);
    if(entry) entry(frame);
    else frame->exit=1;
    frame->screen=dest;
    if(dest->depth==8) {
        Box b=intersect(frame->dirty,(Box){0,0,512,342});
        for(int y=b.y;y<b.y+b.h;y++) for(int x=b.x;x<b.x+b.w;x++)
            dest->pixels[y*dest->stride+x]=mono.pixels[y*64+x/8]&(128>>(x&7))?INK:WHITE;
        surrender(&scratch_lease,CANVAS,ticket);
    }
    module_release(slot,call);
    /* Minimize preserves a live, dirty game. Only a true close releases
       the handle. Clean idle code remains available for a warm launch. */
    if(frame->exit&&!frame->resume) module_release(slot,session);
}
