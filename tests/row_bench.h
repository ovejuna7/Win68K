/* Test image only. Borrow an unused task slot before the first launch. */
extern unsigned rom_ticks(void);
void bench_rows(Surface *screen,volatile unsigned *log) {
    PC *p=(PC *)0x180004;
    NE *n=&p->ne;
    memset(p,0,sizeof *p);
    n->pixels=p->raster;n->window=(Box){20,36,328,188};n->visible=1;
    n->dc[0]=n->dc[2]=default_dc();
    WDC *src=n->dc+2;
    src->bitmap=create_object(n,(WObject){.type=BITMAP,.box={0,0,320,160}});
    if(!src->bitmap) return;
    uint8_t *data=n->pixels+CLIENT_BYTES;
    for(unsigned i=0;i<6400;i++) data[i]=(i*37+19)^(i>>3);
    uint8_t guard[72];
    for(unsigned bytes=0;bytes<=64;bytes++) for(unsigned off=0;off<4;off++) {
        memset(guard,0xad,sizeof guard);
        mono_row(guard+1+off,data+3-off,bytes);
        for(unsigned j=0;j<sizeof guard;j++)
            if(guard[j]!=(j>off&&j<=off+bytes?data[3-off+j-1-off]:0xad)) return;
    }
    Box b={8,1,296,156},s={8,2,296,156};
    if(!blit(n,n->dc,b,src,s,0xcc)) return;
    for(unsigned i=0;i<CLIENT_BYTES;i++) {
        unsigned x=i%64,y=i/64;
        unsigned expected=x>=1&&x<38&&y>=1&&y<157?data[(y+1)*40+x]:0;
        if(n->pixels[i]!=expected) return;
    }
    if(!blit(n,n->dc,(Box){0,0,8,1},src,(Box){1,0,8,1},0xcc)) return;
    log[1]=WIN68K_ROW_MODE;log[2]=packed_calls;log[3]=scaled_calls;
    unsigned loops=WIN68K_ROW_MODE?256:4;
    log[4]=loops;
    unsigned start=rom_ticks();
    for(unsigned i=0;i<loops;i++)
        if(!blit(n,n->dc,b,src,s,0xcc)) return;
    log[5]=rom_ticks()-start;
    start=rom_ticks();
    for(unsigned i=0;i<8;i++) {
        if(!blit(n,n->dc,b,src,s,0xcc)) return;
        if(!ne_draw(p,screen).w) return;
    }
    log[6]=rom_ticks()-start;
    unsigned sum=0;
    for(unsigned i=0;i<CLIENT_BYTES;i++) sum=sum*33+screen->pixels[i];
    log[7]=sum;log[8]=packed_calls;log[9]=scaled_calls;
    log[0]=0x524f5753;
}
