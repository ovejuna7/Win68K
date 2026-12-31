#include <stddef.h>
void *memcpy(void *to,const void *from,size_t n) {
    unsigned char *p=to;
    const unsigned char *q=from;
    while(n--) *p++=*q++;
    return to;
}
void *memset(void *to,int value,size_t n) {
    unsigned char *p=to;
    /* Large zero fills (including every guest restart) dominate launch
       time on a 68030. Use aligned long writes without violating aliasing. */
    if(n>=32 && !value) {
        typedef unsigned long Long __attribute__((__may_alias__));
        while((size_t)p&3) { *p++=0; n--; }
        Long *q=(Long *)p;
        while(n>=8*sizeof(Long)) {
            q[0]=q[1]=q[2]=q[3]=q[4]=q[5]=q[6]=q[7]=0;
            q+=8;n-=8*sizeof(Long);
        }
        p=(unsigned char *)q;
    }
    while(n--) *p++=(unsigned char)value;
    return to;
}
