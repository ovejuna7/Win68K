#ifndef WIN68K_GUEST_SPAN_H
#define WIN68K_GUEST_SPAN_H
#include <stdint.h>

enum { G_READ=1,G_WRITE=2,G_FETCH=4 };
enum { G_OK,G_WRAP,G_HOLE,G_ACCESS,G_STALE,G_BUSY,G_BACKING };
typedef struct {
    uint32_t base,size;
    uint8_t *bytes;
    unsigned access;
} GuestRange;
typedef struct { uint8_t *data; uint32_t count; } GuestSpan;

/* The caller selects the owner's range. No native pointer may outlive
   the immediate operation. No 20-bit mask or segment limit here. */
static inline int guest_span(const GuestRange *r,uint32_t address,uint32_t length,
                             unsigned access,GuestSpan *out) {
    if(length&&length-1>UINT32_MAX-address) return G_WRAP;
    if(!r->bytes||address<r->base||address-r->base>=r->size) return G_HOLE;
    if(!access||(access&~r->access)) return G_ACCESS;
    uint32_t offset=address-r->base,left=r->size-offset;
    out->count=left<length?left:length;
    out->data=r->bytes+offset;
    return G_OK;
}
static inline uint8_t *guest_buffer(uint8_t *bytes,unsigned capacity,unsigned at,
                                    unsigned size,unsigned access) {
    if(!size&&bytes&&at==capacity) return bytes+capacity;
    GuestRange ram={0,capacity,bytes,G_READ|G_WRITE|G_FETCH};
    GuestSpan s;
    return guest_span(&ram,at,size,access,&s)==G_OK&&s.count==size?s.data:0;
}
#endif
