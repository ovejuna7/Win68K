/* Same task and framebuffer boundary as row_bench. This deliberately
   times only import, then import and repaint, on disjoint checked spans. */
extern unsigned rom_ticks(void);
void bench_rows(Surface *screen,volatile unsigned *log) {
    PC *p=(PC *)0x180004;
    NE *n=&p->ne;
    memset(p,0,sizeof *p);
    n->pixels=p->raster;n->window=(Box){20,36,328,188};n->visible=n->has_pixels=1;
    unsigned bytes=64*160,checks=0;
    uint8_t *src=n->pixels+CLIENT_BYTES+1;
    for(unsigned i=0;i<bytes+4;i++) src[i]=(i*37+19)^(i>>3);
    uint8_t guard[72];
    for(unsigned len=0;len<=64;len++) for(unsigned off=0;off<4;off++) {
        memset(guard,0xad,sizeof guard);
        ddb_copy(guard+1+off,src+3-off,len);
        for(unsigned j=0;j<sizeof guard;j++) {
            unsigned expected=j>off&&j<=off+len?255u-src[3-off+j-1-off]:0xad;
            if(guard[j]!=expected) return;
        }
        checks++;
    }
    unsigned loops=128,start=rom_ticks();
    for(unsigned i=0;i<loops;i++) {
        ddb_copy(n->pixels,src,bytes);
        __asm__ volatile("" ::: "memory");
    }
    log[5]=rom_ticks()-start;
    for(unsigned i=0;i<bytes;i++) if(n->pixels[i]+src[i]!=255) return;
    start=rom_ticks();
    for(unsigned i=0;i<8;i++) {
        ddb_copy(n->pixels,src,bytes);
        n->dirty=1;
        if(!ne_draw(p,screen).w) return;
    }
    log[6]=rom_ticks()-start;
    unsigned sum=0;
    for(unsigned i=0;i<CLIENT_BYTES;i++) sum=sum*33+screen->pixels[i];
    log[1]=WIN68K_DDB_MODE;log[2]=checks;log[3]=bytes;log[4]=loops;
    log[7]=sum;log[8]=n->pixels[0];log[9]=n->pixels[bytes-1];
    log[0]=0x524f5753;
}
