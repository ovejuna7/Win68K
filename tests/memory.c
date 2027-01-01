#include <stdio.h>
#include <string.h>
#include "../src/core/guest_space.h"
#include "../src/platform/se30/reservations.h"
#define CHECK(x) do {if(!(x)) {fprintf(stderr,"failed line %d %s\n",__LINE__,#x);return 1;}} while(0)
static int reenter(GuestView view) {
    return guest_protect(view.space,1,G_READ);
}
int main(void) {
    unsigned end=15;
    CHECK(!arena_end(1,UINT32_MAX,4,16,&end)&&end==15);
    CHECK(!arena_end(UINT32_MAX,0,4,UINT32_MAX,&end)&&end==15);
    CHECK(!arena_end(0,1,3,12,&end)&&arena_end(2,4,4,8,&end)&&end==8);
    Lease l={0};
    for(unsigned owner=LOADER;owner<=CANVAS;owner++) {
        unsigned token=claim(&l,owner,4,4);
        CHECK(token&&!claim(&l,owner,1,4)&&!claim(&l,owner+1,1,4));
        CHECK(!surrender(&l,owner+1,token)&&!surrender(&l,owner,token-1));
        CHECK(surrender(&l,owner,token)&&!surrender(&l,owner,token)&&!claim(&l,owner,5,4));
    }
    for(int delta=-1;delta<=1;delta++) {
        CHECK(ram_plan(SE30_LARGE_MIN_TOP+delta,SE30_LARGE_BUFPTR,1,2).capacity==(delta<0?1:2));
        CHECK(ram_plan(SE30_ROM,SE30_LARGE_BUFPTR+delta,1,2).capacity==(delta<0?1:2));
        CHECK(ram_plan(SE30_ROM+delta,SE30_CACHE_BUFPTR,1,2).slots==(delta<0?SE30_CACHE_SLOTS:SE30_FLOPPY));
        CHECK(ram_plan(128<<20,SE30_CACHE_BUFPTR+delta,1,2).slots==(delta<0?SE30_CACHE_SLOTS:SE30_FLOPPY));
    }
    CHECK(ram_plan(128<<20,SE30_RESERVED,1,2).capacity==1);
    GuestRange ranges[3]={0},other[1]={0};
    GuestSpace a={ranges,3},b={other,1};
    uint8_t left[6],right[6],whole[10],last=1,word[4]={1,2,3,4},out[4]={0};
    GuestBacking pieces[]={{left+1,4,3},{right+1,4,3},{&last,1,7}},one={whole+1,8,3};
    uint32_t at=0x10fffc;
    CHECK(guest_reserve(&a,2,UINT32_MAX,2)==G_WRAP);
    CHECK(!guest_reserve(&a,0,at,4)&&guest_reserve(&a,1,at+3,4)==G_BUSY);
    CHECK(!guest_reserve(&a,1,at+4,4)&&!guest_reserve(&a,2,UINT32_MAX,1));
    CHECK(!guest_reserve(&b,0,at,8)&&!guest_commit(&b,0,1,&one));
    memset(left,0xa5,6);memset(right,0xa5,6);
    GuestView stale=guest_view(&a);
    for(unsigned i=0;i<3;i++) {
        uint8_t *save=pieces[i].data;
        pieces[i].data=0;
        CHECK(guest_commit(&a,0,3,pieces)==G_BACKING&&!ranges[0].bytes&&left[1]==0xa5&&right[1]==0xa5&&last==1);
        pieces[i].data=save;
    }
    pieces[1].data=left+2;
    CHECK(guest_commit(&a,0,3,pieces)==G_BACKING&&left[1]==0xa5);
    pieces[1].data=right+1;
    CHECK(!guest_commit(&a,0,3,pieces)&&last==0);
    GuestView v=guest_view(&a);
    CHECK(guest_copy(stale,at,out,1,G_READ)==G_STALE);
    CHECK(!guest_copy(v,at+3,word,4,G_WRITE)&&!guest_copy(v,at+3,out,4,G_READ));
    CHECK((out[0]|out[1]<<8|out[2]<<16|out[3]<<24)==0x04030201);
    CHECK(guest_copy(v,at+3,out,4,G_FETCH)==G_ACCESS);
    CHECK(!guest_copy(guest_view(&b),at+3,out,4,G_READ)&&!out[0]&&!out[3]);
    CHECK(!guest_copy(guest_view(&b),at+3,word,4,G_WRITE));
    CHECK(!memcmp(guest_buffer(whole+1,8,3,4,G_READ),word,4)&&!guest_buffer(whole+1,8,5,4,G_READ));
    CHECK(!guest_copy(v,UINT32_MAX,word,1,G_WRITE)&&!guest_copy(v,UINT32_MAX,out,1,G_FETCH)&&out[0]==1);
    CHECK(guest_copy(v,UINT32_MAX,out,2,G_READ)==G_WRAP);
    GuestPin pin;
    CHECK(guest_pin(v,at+3,2,G_READ,&pin)==G_HOLE);
    CHECK(!guest_pin(v,at+3,1,G_READ,&pin)&&pin.span.data[0]==1);
    CHECK(reenter(v)==G_BUSY&&guest_drop_range(&a,0,1)==G_BUSY);
    GuestPin expired=pin;
    CHECK(!guest_unpin(&pin)&&!guest_pin(v,at+3,1,G_READ,&pin));
    CHECK(guest_unpin(&expired)==G_STALE&&!guest_unpin(&pin));
    CHECK(!reenter(v)&&guest_copy(v,at,out,1,G_READ)==G_STALE);
    word[0]=9;
    CHECK(guest_copy(guest_view(&a),at+3,word,4,G_WRITE)==G_ACCESS&&left[4]==1);
    for(unsigned i=0;i<256;i++) {
        CHECK(!guest_drop_range(&a,1,0)&&guest_drop_range(&a,1,0)==G_HOLE);
        CHECK(guest_copy(guest_view(&a),at+3,word,4,G_WRITE)==G_HOLE&&left[4]==1);
        CHECK(!guest_commit(&a,1,1,pieces+1)&&!right[1]);
        CHECK(!guest_copy(guest_view(&a),at+4,word,4,G_WRITE)&&right[1]==9);
    }
    CHECK(!guest_drop_range(&a,1,1)&&!guest_reserve(&a,1,at+4,4)&&!guest_commit(&a,1,1,pieces+1));
    CHECK(!right[1]&&left[0]==165&&left[5]==165&&right[0]==165&&right[5]==165);
    puts("PASS owners, RAM thresholds, aligned allocation and sparse guest mapping");
    return 0;
}
