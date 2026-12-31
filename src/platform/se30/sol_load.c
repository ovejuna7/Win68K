/* A fixed-address image for this build, loaded through DOS/68K file I/O. */
#include "winfile.h"
#include "module.h"
#include "sol_image.h"
#define LOAD_ADDRESS 0x300000u
int sol_load(void) {
#if SOL_BYTES > 0
    static int loaded;
    static Entry entries[MAX_FILES];
    if(loaded) return 1;
    Volume *v=app.disks+SYSTEM;
    int n=list(v,0,entries),folder=0;
    for(int i=0;i<n;i++) if(entries[i].folder&&!compare(entries[i].name,"WINDOWS")) folder=entries[i].id;
    if(!folder) return 0;
    n=list(v,folder,entries);
    for(int i=0;i<n;i++) if(!compare(entries[i].name,"SOL.68K")&&entries[i].size==SOL_BYTES) {
        File file;
        if(!open_file(&file,v,entries+i,0)) return 0;
        uint8_t *mem=(uint8_t *)LOAD_ADDRESS;
        int got=read_file(&file,mem,SOL_BYTES);
        close_file(&file);
        if(got!=(int)SOL_BYTES) return 0;
        unsigned sum=0;
        for(int j=0;j<got;j++) sum=sum*33+mem[j];
        if(sum!=SOL_SUM) return 0;
        for(unsigned j=SOL_BYTES;j<0x40000;j++) mem[j]=0;
        loaded=1; return 1;
    }
#endif
    return 0;
}
void sol_frame(SolFrame *frame) {
    Surface *dest=frame->screen;
    /* The native module owns a packed 512 x 342 ABI. Its private
       canvas can borrow the floppy cache outside executable loading. */
    Surface mono={(uint8_t *)0x140000,512,342,64,1};
    if(dest->depth==8) frame->screen=&mono;
    ((SolEntry)LOAD_ADDRESS)(frame);
    frame->screen=dest;
    if(dest->depth==8) {
        Box b=intersect(frame->dirty,(Box){0,0,512,342});
        for(int y=b.y;y<b.y+b.h;y++) for(int x=b.x;x<b.x+b.w;x++)
            dest->pixels[y*dest->stride+x]=mono.pixels[y*64+x/8]&(128>>(x&7))?INK:WHITE;
    }
}
