/* No retail import list. Check every known ordinal, then time a complete
   sweep and a mix of unresolved ordinal and name lookups. */
extern unsigned rom_ticks(void);
static void lookup_text(uint8_t *out,const char *s) {
    unsigned i=0;while(s[i]&&i<63) {out[i+1]=s[i];i++;}
    out[0]=i;
}
void bench_rows(Surface *screen,volatile unsigned *log) {
    (void)screen;
    uint8_t module[64],name[64];
    unsigned sum=0,loops=4;
    unsigned start=rom_ticks();
    for(unsigned j=0;j<loops;j++) for(unsigned i=0;i<NE_APIS;i++) {
        const NEImport *a=ne_imports+i;
        lookup_text(module,import_dll(a));
        unsigned hit=import_index(module,0,a->ordinal);
        if(hit!=i) return;
        sum=sum*33+hit;
    }
    log[5]=rom_ticks()-start;
    start=rom_ticks();
    lookup_text(module,"kernel.exe");
    for(unsigned i=0;i<256;i++) {
        const NEImport *a=ne_imports+i;
        if(import_index(module,0,65535)!=NE_APIS) return;
        lookup_text(name,import_name(a));
        lookup_text(module,import_dll(a));
        unsigned hit=import_index(module,name,0);
        if(hit==NE_APIS||!name_is(name,import_name(ne_imports+hit))) return;
        sum=sum*33+hit;
    }
    log[6]=rom_ticks()-start;
    log[1]=WIN68K_LOOKUP_MODE;log[2]=NE_APIS;log[3]=256;log[4]=loops;
    log[7]=sum;log[8]=NE_APIS*loops;log[9]=0;
    log[0]=0x524f5753;
}
