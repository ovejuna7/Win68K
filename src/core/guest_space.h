/* Sparse views for callers that need multiple backings. No global array,
   page-size dependency or per-PC charge. Single cooperative writer. */
#ifndef WIN68K_GUEST_SPACE_H
#define WIN68K_GUEST_SPACE_H
#include "guest_span.h"
#include "ownership.h"
typedef struct { GuestRange *ranges; unsigned count,generation; Lease pin; } GuestSpace;
typedef struct { GuestSpace *space; unsigned generation; } GuestView;
static inline GuestView guest_view(GuestSpace *s) {
    return (GuestView){s,s->generation};
}
static inline int guest_change(GuestSpace *s,unsigned i) {
    if(i>=s->count||s->generation==UINT32_MAX) return G_BACKING;
    return s->pin.owner?G_BUSY:G_OK;
}
static inline int guest_reserve(GuestSpace *s,unsigned i,uint32_t at,uint32_t size) {
    int err=guest_change(s,i);
    if(err) return err;
    if(!size||size-1>UINT32_MAX-at) return G_WRAP;
    if(s->ranges[i].size) return G_BUSY;
    for(unsigned j=0;j<s->count;j++) {
        GuestRange r=s->ranges[j];
        if(r.size&&r.base<=at+(size-1)&&at<=r.base+(r.size-1)) return G_BUSY;
    }
    s->ranges[i]=(GuestRange){at,size,0,0};
    s->generation++;
    return G_OK;
}
/* The allocator lends a distinct stable allocation until decommit. Never
   install the first piece of a split commitment until all pieces fit. */
typedef struct { uint8_t *data; uint32_t capacity; unsigned access; } GuestBacking;
static inline int guest_commit(GuestSpace *s,unsigned first,unsigned count,const GuestBacking *b) {
    int err=guest_change(s,first);
    if(err) return err;
    if(!count||count>s->count-first||!b) return G_BACKING;
    for(unsigned j=0;j<count;j++) {
        GuestRange *r=s->ranges+first+j;
        if(!r->size||r->bytes||!b[j].data||r->size>b[j].capacity||
           r->size-1>UINTPTR_MAX-(uintptr_t)b[j].data) return G_BACKING;
        if(b[j].access&~7u) return G_ACCESS;
        uintptr_t from=(uintptr_t)b[j].data;
        for(unsigned k=0;k<s->count;k++) {
            GuestRange *other=s->ranges+k;
            uint8_t *data=k>=first&&k<first+j?b[k-first].data:other->bytes;
            if(data&&from<=(uintptr_t)data+(other->size-1)&&
               (uintptr_t)data<=from+(r->size-1)) return G_BACKING;
        }
    }
    for(unsigned j=0;j<count;j++) {
        GuestRange *r=s->ranges+first+j;
        for(uint32_t k=0;k<r->size;k++) b[j].data[k]=0;
        r->bytes=b[j].data;
        r->access=b[j].access;
    }
    s->generation++;
    return G_OK;
}
static inline int guest_protect(GuestSpace *s,unsigned i,unsigned access) {
    int err=guest_change(s,i);
    if(err) return err;
    if(!s->ranges[i].bytes) return G_HOLE;
    if(access&~7u) return G_ACCESS;
    s->ranges[i].access=access;
    s->generation++;
    return G_OK;
}
static inline int guest_drop_range(GuestSpace *s,unsigned i,int release) {
    int err=guest_change(s,i);
    if(err) return err;
    GuestRange *r=s->ranges+i;
    if(!r->size||(!release&&!r->bytes)) return G_HOLE;
    r->bytes=0;r->access=0;
    if(release) r->size=0;
    s->generation++;
    return G_OK;
}
static inline int guest_probe(GuestView v,uint32_t at,uint32_t bytes,unsigned access,GuestSpan *span) {
    GuestSpace *s=v.space;
    if(!s||v.generation!=s->generation) return G_STALE;
    for(unsigned i=0;i<s->count;i++) {
        int err=guest_span(s->ranges+i,at,bytes,access,span);
        if(err!=G_HOLE) return err;
    }
    return G_HOLE;
}
/* Pin a short contiguous operation across synchronous reentry. Tokens
   are per-space, callers release them on every path. */
typedef struct { GuestView view; GuestSpan span; unsigned token; } GuestPin;
static inline int guest_pin(GuestView v,uint32_t at,uint32_t size,unsigned access,GuestPin *pin) {
    GuestSpan span;
    int err=guest_probe(v,at,size,access,&span);
    if(err) return err;
    if(!size||span.count!=size) return G_HOLE;
    unsigned token=claim(&v.space->pin,1,size,size);
    if(!token) return G_BUSY;
    *pin=(GuestPin){v,span,token};
    return G_OK;
}
static inline int guest_unpin(GuestPin *pin) {
    GuestSpace *s=pin->view.space;
    if(!s||!surrender(&s->pin,1,pin->token)) return G_STALE;
    *pin=(GuestPin){0};
    return G_OK;
}
/* Buffers are disjoint from guest memory. Validate before touching any
   destination. No allocator or callback between passes. */
static inline int guest_copy(GuestView v,uint32_t at,uint8_t *buffer,uint32_t bytes,unsigned access) {
    if(!buffer||(access!=G_READ&&access!=G_FETCH&&access!=G_WRITE)) return G_ACCESS;
    if(!v.space||v.generation!=v.space->generation) return G_STALE;
    for(unsigned pass=0;pass<2;pass++) {
        uint32_t done=0;
        while(done<bytes) {
            GuestSpan span;
            int err=guest_probe(v,at+done,bytes-done,access,&span);
            if(err) return err;
            if(pass) for(uint32_t i=0;i<span.count;i++) {
                if(access==G_WRITE) span.data[i]=buffer[done+i];
                else buffer[done+i]=span.data[i];
            }
            done+=span.count;
        }
    }
    return G_OK;
}
#endif
