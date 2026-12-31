extern unsigned rom_ticks(void);
void bench_rows(Surface *screen,volatile unsigned *log) {
    PC *p=(PC *)0x180004;
    memset(p,0,sizeof *p);
    NE *n=&p->ne;
    n->pixels=p->raster;n->window=(Box){20,36,328,188};n->visible=1;
    n->dc[0]=n->dc[2]=default_dc();
    WDC *src=n->dc+2;
    src->bitmap=create_object(n,(WObject){.type=BITMAP,.box={0,0,80,96}});
    if(!src->bitmap) return;
    uint8_t *data=n->pixels+object(n,src->bitmap)->base;
    for(unsigned i=0;i<960;i++) data[i]=(i*37+19)^(i>>3);
    for(int dx=0;dx<8;dx++) for(int sx=0;sx<8;sx++) {
        for(int width=1;width<=71;width+=7) {
            uint8_t test[12];
            memset(test,0xad,sizeof test);
            mono_bits(test+1,dx,data,sx,width);
            if(test[0]!=0xad||test[11]!=0xad) return;
            for(int j=0;j<80;j++) {
                int bit=j+sx-dx;
                unsigned expected=j<dx||j>=dx+width?(0xad>>(7-(j&7)))&1:(data[bit/8]>>(7-(bit&7)))&1;
                if(((test[1+j/8]>>(7-(j&7)))&1)!=expected) return;
            }
        }
    }
    Box b={11,5,71,96},s={3,0,71,96};
    n->dc->clip=(Box){15,8,62,90};
    if(!blit(n,n->dc,b,src,s,0xcc)) return;
    for(int y=0;y<105;y++) for(int x=0;x<96;x++) {
        int bit=x-8;
        int expected=x>=15&&x<77&&y>=8&&y<98&&(data[(y-5)*10+bit/8]&(128>>(bit&7)));
        if(!!(n->pixels[y*64+x/8]&(128>>(x&7)))!=expected) return;
    }
    n->dc->clip=(Box){0,0,512,342};
    log[1]=WIN68K_BITS_MODE;log[2]=bits_calls;log[3]=generic_calls;
    unsigned loops=WIN68K_BITS_MODE?128:2;
    log[4]=loops;
    unsigned start=rom_ticks();
    for(unsigned i=0;i<loops;i++)
        if(!blit(n,n->dc,b,src,s,0xcc)) return;
    log[5]=rom_ticks()-start;
    start=rom_ticks();
    for(unsigned i=0;i<8;i++) {
        b.x+=5;
        if(!blit(n,n->dc,b,src,s,0xcc)||!ne_draw(p,screen).w) return;
    }
    log[6]=rom_ticks()-start;
    unsigned sum=0;
    for(unsigned i=0;i<CLIENT_BYTES;i++) sum=sum*33+screen->pixels[i];
    log[7]=sum;log[8]=bits_calls;log[9]=generic_calls;
    log[0]=0x524f5753;
}
