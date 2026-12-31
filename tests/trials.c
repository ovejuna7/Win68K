#include <stdio.h>
#include <string.h>
#include "pc.h"
static PC pc;
static Volume vol[4];
static uint8_t memory[FULL_RAM],disk[1474560];
static uint8_t exchange[1474560];
int ram_mode(void) {return 1;}
int disk_io(int device,uint32_t s,uint8_t *d,int write) {
    if(device==1) {
        if(s>=25408) return 1;
        if(s<2) {
            if(write) return 1;
            memset(d,0,512);
            if(!s) {d[0]='E';d[1]='R';d[2]=2;d[6]=99;d[7]=64;}
            else {d[0]='P';d[1]='M';d[7]=1;d[10]=88;d[14]=11;d[15]=64;memcpy(d+48,"DOS_FAT_12",10);}
            return 0;
        }
        if(s<22528) return 1;
        if(write) memcpy(exchange+(s-22528)*512,d,512);else memcpy(d,exchange+(s-22528)*512,512);
        return 0;
    }
    if(device||write||s>=2880) return 1;
    memcpy(d,disk+s*512,512);return 0;
}
static void graphics_test(void);
#include "services.h"
int main(int argc,char **argv) {
    if(argc<2) return 1;
    FILE *f=fopen(argv[1],"rb");
    if(!f||fread(disk,1,sizeof disk,f)!=sizeof disk) return 1;
    fclose(f);
    memcpy(exchange,disk,sizeof disk);
    memcpy(exchange+3,"WIN68K  ",8);
    exchange[39]=64;exchange[40]=11;exchange[41]=0x4b;exchange[42]=0x57;
    if(argc==2) {
        services(0);services(1);more_tests();extras();object_tests();extended_tests();boundary_tests();layout_tests();
        puts("PASS service assertions complete");return 0;
    }
    int large=!strcmp(argv[2],"--expanded");
    if(large&&argc==3) return 1;
    for(int i=2+large;i<argc;i++) {
        PC *p=&pc;NE *n=&p->ne;
        pc_load(p,memory,large?FULL_RAM:RAM,vol,0,0,argv[i],"",0x1000);
        for(int j=0;j<500000&&!p->stop;j++) {
            if(p->waiting) {
                printf("idle menu=%u count=%u capture=%u steps=%u paints=%u\n",n->menu,n->menu_count,n->captured,p->steps,n->paints);
                break;
            }
            if(p->s[CS]==NE_GATE&&p->ip<NE_APIS&&argc==3+large) {
                printf("%04x %s ",p->r[SP],ne_imports[p->ip].name);
                unsigned a=ne_map(p,n->data,p->r[SP],4+ne_imports[p->ip].bytes,0);
                for(unsigned k=0;k<ne_imports[p->ip].bytes;k+=2) printf("%04x ",word(p,a+4+k));
                puts("");
            }
            pc_run(p,1);
        }
        printf("%s stop %u code %u detail %x %s steps %u %04x:%04x AX BX CX DX %04x %04x %04x %04x DS %04x SP %04x calls %u last %s resources %u arena %u title %s paints %u\n",
            argv[i],p->stop,p->code,p->detail,p->output,p->steps,p->s[CS],p->start,p->r[AX],p->r[BX],p->r[CX],p->r[DX],p->s[DS],p->r[SP],n->calls,ne_imports[n->last_api].name,n->nres,n->arena,n->title,n->paints);
    }
    return 0;
}
