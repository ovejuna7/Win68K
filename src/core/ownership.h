#ifndef WIN68K_OWNERSHIP_H
#define WIN68K_OWNERSHIP_H
#include <stdint.h>

/* Cooperative callers only. Interrupt code never takes a lease. A token
   belongs to a single acquisition, even for two uses by the same owner. */
typedef struct { unsigned owner,serial; } Lease;
static inline unsigned claim(Lease *slot,unsigned owner,unsigned bytes,unsigned limit) {
    if(slot->owner||!owner||!bytes||bytes>limit||slot->serial==UINT32_MAX) return 0;
    slot->owner=owner;
    return ++slot->serial;
}
static inline int surrender(Lease *slot,unsigned owner,unsigned token) {
    if(!owner||slot->owner!=owner||slot->serial!=token) return 0;
    slot->owner=0;
    return 1;
}
/* A bounded upward allocation. Return the aligned end separately so a
   caller can check all other reservations before committing the cursor. */
static inline int arena_end(unsigned at,unsigned bytes,unsigned align,unsigned limit,unsigned *end) {
    if(!align||(align&(align-1))||at>limit||bytes>limit-at) return 0;
    unsigned after=at+bytes,padding=(-after)&(align-1);
    if(padding>limit-after) return 0;
    *end=after+padding;
    return 1;
}
#endif
