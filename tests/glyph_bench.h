/* Compare the public renderer against a pixel oracle before timing it.
   The last column, partial clipping, all bit offsets and both polarities
   must preserve every unrelated bit including the guard bytes. */
extern unsigned rom_ticks(void),glyph_hits,glyph_fallback;
void bench_rows(Surface *screen,volatile unsigned *log) {
    uint8_t tmp[34];
    const uint8_t pattern[7]={14,17,17,31,17,17,17};
    Surface s={tmp+1,32,8,4,1};
    glyph_hits=glyph_fallback=0;
    for(int x=0;x<28;x++) for(int invert=0;invert<2;invert++) {
        memset(tmp,invert?255:0,sizeof tmp);
        label(&s,(Box){1,0,31,8},x,1,"A",invert?WHITE:INK,1);
        if(tmp[0]!=(invert?255:0)||tmp[33]!=tmp[0]) return;
        for(int j=0;j<8;j++) for(int i=0;i<32;i++) {
            int bit=i&&j&&i>=x&&i<x+5&&(pattern[j-1]&(16>>(i-x)));
            if(!!(tmp[1+j*4+i/8]&(128>>(i&7)))!=(bit^invert)) return;
        }
    }
    log[1]=WIN68K_GLYPH_MODE;log[2]=glyph_hits;log[3]=glyph_fallback;
    Box all={0,0,512,342};
    fill(screen,all,all,WHITE);
    const char *line="File Edit Search Help  0123456789  ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    unsigned loops=128;
    log[4]=loops;
    unsigned start=rom_ticks();
    for(unsigned j=0;j<loops;j++) label(screen,all,9+(j&7),20,line,j&1?WHITE:INK,1);
    log[5]=rom_ticks()-start;
    PC *p=(PC *)0x180004;
    memset(p,0,sizeof *p);
    NE *n=&p->ne;
    n->pixels=p->raster;n->window=(Box){20,36,400,200};n->visible=1;
    n->control[0]=(WControl){.box={4,2,380,167},.edit=1,.style=4};
    n->children=1;n->edit.owner=n->focus=2;
    char text[1024];n->edit.text=text;
    for(int j=0;j<16;j++) {
        for(int k=0;line[k];k++) text[n->edit.len++]=line[k];
        text[n->edit.len++]='\r';text[n->edit.len++]='\n';
    }
    text[n->edit.len]=0;
    start=rom_ticks();
    for(unsigned i=0;i<8;i++) {
        n->dirty=1;n->edit.pos=i*48;
        if(!ne_draw(p,screen).w) return;
    }
    log[6]=rom_ticks()-start;
    unsigned sum=0;
    for(unsigned i=0;i<CLIENT_BYTES;i++) sum=sum*33+screen->pixels[i];
    log[7]=sum;log[8]=glyph_hits;log[9]=glyph_fallback;
    log[0]=0x524f5753;
}
