#include <stdio.h>
#include <string.h>
#include "pc.h"
#include "../src/core/se30_layout.h"
static PC pc;
static char clipboard[16385];
static Volume vol[4];
static uint8_t memory[FULL_RAM],disk[1474560];
static uint8_t exchange[1474560];
int ram_mode(void) {return 1;}
int disk_io(int device,uint32_t s,uint8_t *d,int write) {
    if(device==1) {
        if(s>=SE30_SECTORS) return 1;
        if(s<2) {
            if(write) return 1;
            memset(d,0,512);
            if(!s) {d[0]='E';d[1]='R';d[2]=2;d[6]=SE30_SECTORS>>8;d[7]=SE30_SECTORS&255;}
            else {d[0]='P';d[1]='M';d[7]=1;d[10]=SE30_EXCHANGE>>8;d[11]=SE30_EXCHANGE&255;d[14]=SE30_FLOPPY>>8;d[15]=SE30_FLOPPY&255;memcpy(d+48,"DOS_FAT_12",10);}
            return 0;
        }
        if(s<SE30_EXCHANGE) return 1;
        if(write) memcpy(exchange+(s-SE30_EXCHANGE)*512,d,512);else memcpy(d,exchange+(s-SE30_EXCHANGE)*512,512);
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
        pc_load(p,memory,large?FULL_RAM:RAM,vol,0,0,argv[i],getenv("WIN68K_ARGS")?getenv("WIN68K_ARGS"):"",0x1000);
        n->edit.clip=clipboard;
        /* Advance synthetic time during busy polling too. Optional replay
           commands run only at idle, through the ordinary input path. */
        const char *actions=getenv("WIN68K_REPLAY");
        unsigned ms=0;
        int limit=getenv("WIN68K_LONG_TRIAL")?5000000:500000;
        for(int j=0;j<limit&&!p->stop;j++) {
            if(n->active&&!(j%256)) {ms+=16;ne_clock(p,ms);}
            if(actions&&*actions=='@') {
                int delay,x,y,len;
                if(sscanf(actions,"@%d,%d,%d%n",&delay,&x,&y,&len)!=3||delay<0) return 2;
                if(p->wave.playing&&ms-p->wave.epoch>=(unsigned)delay) {
                    ne_input(p,0,x,y,1);ne_input(p,0,x,y,0);
                    actions+=len;if(*actions==';') actions++;
                } else if(p->waiting&&p->wave.playing) continue;
            }
            if(p->waiting||(n->captured&&actions&&(*actions=='d'||*actions=='u')&&
               p->s[CS]==NE_GATE&&p->ip==W_PEEKMESSAGE&&!n->used)) {
                if(n->edit.text) printf("edit %u %u %u %u %u first=%u focus=%u handle=%x\n",n->edit.len,n->edit.mark,n->edit.pos,n->edit.modified,n->edit.undo,n->edit.first,n->focus,n->edit.handle);
                for(unsigned k=0;k<n->children;k++) {
                    WControl *c=n->control+k;
                    if(!c->hidden) printf("control %u %d %d %d %d %.63s\n",c->id,c->box.x,c->box.y,c->box.w,c->box.h,k?c->text:n->button);
                }
                if(n->modal) printf("dialog %s\n",n->button);
                printf("idle menu=%u count=%u capture=%u steps=%u paints=%u\n",n->menu,n->menu_count,n->captured,p->steps,n->paints);
                printf("window %d %d %d %d timer %u modal %u time %u pixels %u\n",
                    n->window.x,n->window.y,n->window.w,n->window.h,n->interval,n->modal,ms,n->has_pixels);
                for(unsigned k=0;k<n->menu_count;k++) {
                    Box b=ne_item(n,k);
                    printf("menu %u %d,%d %s %x\n",k,b.x,b.y,n->item[k].label,n->item[k].flags);
                }
                if(!actions||!*actions) break;
                int x,y,len;n->keys[17]=0;
                if(sscanf(actions,"+%d%n",&x,&len)==1&&x>0) {ms+=x;ne_clock(p,ms);}
                else if(sscanf(actions,"c%d%n",&x,&len)==1) {
                    n->keys[17]=128;ne_input(p,x,n->mx,n->my,0);
                } else if(sscanf(actions,"k%d%n",&x,&len)==1) ne_input(p,x,0,0,0);
                else if(sscanf(actions,"d%d,%d%n",&x,&y,&len)==2) ne_input(p,0,x,y,1);
                else if(sscanf(actions,"u%d,%d%n",&x,&y,&len)==2) ne_input(p,0,x,y,0);
                else if(sscanf(actions,"r%d,%d%n",&x,&y,&len)==2) {
                    n->alternate=1;ne_input(p,0,x,y,1);ne_input(p,0,x,y,0);n->alternate=0;
                } else if(sscanf(actions,"%d,%d%n",&x,&y,&len)==2) {
                    ne_input(p,0,x,y,1);ne_input(p,0,x,y,0);
                } else return 2;
                actions+=len;if(*actions==';') actions++;
                continue;
            }
            if(p->s[CS]==NE_GATE&&p->ip<NE_APIS&&argc==3+large) {
                if(p->ip==W_LOCALALLOC) printf("DS %x ",p->s[DS]);
                if(p->ip==REGISTER||p->ip==CREATE) {
                    unsigned q=ne_map(p,n->data,p->r[SP]+4,ne_imports[p->ip].bytes,0);
                    if(q&&p->ip==REGISTER) q=ne_map(p,word(p,q+2),word(p,q),26,0);
                    if(q) {
                        q+=p->ip==REGISTER?22:26;
                        unsigned name=ne_map(p,word(p,q+2),word(p,q),32,0);
                        if(name) printf("class %.31s ",p->ram+name);
                    }
                }
                if(p->ip==W__FPMATH) printf("numeric BX %x AX %x ",p->r[BX],p->r[AX]);
                printf("%04x %s ",p->r[SP],ne_imports[p->ip].name);
                unsigned a=ne_map(p,n->data,p->r[SP],4+ne_imports[p->ip].bytes,0);
                for(unsigned k=0;k<ne_imports[p->ip].bytes;k+=2) printf("%04x ",word(p,a+4+k));
                if(p->ip==W_MCISENDCOMMAND||p->ip==W_MCISENDSTRING) {
                    int command=p->ip==W_MCISENDCOMMAND;
                    unsigned off=command?4:12;
                    unsigned ptr=ne_map(p,word(p,a+off+2),word(p,a+off),command?12:1,0);
                    if(ptr&&command) printf("item %04x ",word(p,ptr+8));
                    if(ptr&&!command&&ptr+80<=p->capacity) printf("string %.79s ",p->ram+ptr);
                }
                pc_run(p,1);
                printf("=> %04x:%04x CX %04x SP %04x\n",p->r[DX],p->r[AX],p->r[CX],p->r[SP]);
            } else pc_run(p,1);
        }
        printf("%s stop %u code %u detail %x %s steps %u %04x:%04x AX BX CX DX %04x %04x %04x %04x DS %04x SP %04x calls %u last %s resources %u arena %u title %s paints %u\n",
            argv[i],p->stop,p->code,p->detail,p->output,p->steps,p->s[CS],p->start,p->r[AX],p->r[BX],p->r[CX],p->r[DX],p->s[DS],p->r[SP],n->calls,ne_imports[n->last_api].name,n->nres,n->arena,n->title,n->paints);
    }
    return 0;
}
