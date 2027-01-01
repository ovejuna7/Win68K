#ifndef WIN68K_RESERVATIONS_H
#define WIN68K_RESERVATIONS_H
#include "../../core/se30_layout.h"
#include "../../core/ownership.h"
enum { LOADER=1,TRANSLATOR,CANVAS };
extern Lease scratch_lease;
static inline unsigned borrow_scratch(unsigned owner,unsigned bytes) {
    return claim(&scratch_lease,owner,bytes,SE30_STACK-SE30_CACHE);
}
typedef struct { unsigned top,limit,capacity,slots; } Memory;
static inline Memory ram_plan(unsigned top,unsigned limit,unsigned normal,unsigned full) {
    /* Never allocate through high aliases. BufPtr is an independent ROM
       boundary. A larger task does not imply the larger cache is safe. */
    int large=top>=SE30_LARGE_MIN_TOP&&limit>=SE30_LARGE_BUFPTR;
    int cache=top>=SE30_ROM&&limit>=SE30_CACHE_BUFPTR;
    return (Memory){top,limit,large?full:normal,cache?SE30_FLOPPY:SE30_CACHE_SLOTS};
}
#endif
