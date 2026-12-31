/* DOS 8.3 profiles. On disk all words are little endian, offsets relative to PMCC. */
#include "pm.h"
#include "../core/command.h"
#include "sol_image.h"
#pragma GCC optimize ("Os")
Manager pm;
uint8_t art[20*512];
const char *const commands[]={"WINFILE.EXE","CONTROL.EXE","COMMAND.COM","README.TXT","COUNTER.EXE","SOL.68K","CALC.EXE","NOTEPAD.EXE","CLICK.EXE"};
const char *const groupfiles[]={"MAIN.GRP","ACCESSOR.GRP","GAMES.GRP","STARTUP.GRP","GROUP5.GRP","GROUP6.GRP"};
static uint8_t bank[7][3072],saved[7][3072];
static int locked;
int pm_len(const char *s) {
    const char *end=s;
    while(*end) ++end;
    return end-s;
}
void pm_copy(char *d,const char *s,int n) {
    while(n-- && *s) *d++=*s++;
    *d=0;
}
const char *pm_command(const Item *it) {
    return it->program==WIN16_APP&&it->path[0]?it->path:commands[it->program];
}
int pm_program(const char *s) {
    char path[128];
    const char *tail=command_path(path,s);
    if(!tail) return -1;
    if(*tail) {
        int n=pm_len(path);
        if(n>4&&!compare(path+n-4,".EXE")) return WIN16_APP;
        return -1;
    }
    s=path;
    int len=pm_len(s),exe=len>4&&!compare(s+len-4,".EXE");
    if(exe) for(const char *p=s;*p;p++)
        if(*p==':'||*p=='\\'||*p=='/') return WIN16_APP;
    for(const char *p=s;*p;p++) if(*p=='\\') s=p+1;
    if(!compare(s,"CLICK")||!compare(s,"CLICK.EXE")) return WIN16_APP;
    if(SOL_BYTES&&(!compare(s,"SOL.EXE")||!compare(s,"SOLITAIRE"))) return SOL_APP;
    for(int i=0;i<=NOTE_APP;i++) {
        if(i==SOL_APP&&!SOL_BYTES) continue;
        const char *a=commands[i],*b=s;
        while(*b && *a==upper(*b)) { a++; b++; }
        if(!*b && (!*a||*a=='.')) return i;
    }
    if(exe) return WIN16_APP;
    if(!compare(s,"DOS")) return COMMAND;
    if(!compare(s,"COUNTER")) return COUNT_APP;
    return -1;
}
static void word(uint8_t *p,int n) { p[0]=n; p[1]=n>>8; }
static int rd(const uint8_t *p) { return p[0]+256*p[1]; }
static int checksum(uint8_t *b) {
    unsigned sum=0;
    for(int i=0;i<3072;i+=2) sum+=rd(b+i);
    return sum&65535;
}
static int string(uint8_t *b,int pos,uint8_t *ref,const char *s) {
    word(ref,pos);
    while(*s) b[pos++]=*s++;
    return (pos+2)&~1;
}
static void encode(uint8_t *b,Group *g,int slot) {
    Box r=g->box;
    b[0]='P'; b[1]='M'; b[2]='C'; b[3]='C';
    word(b+6,3072); word(b+8,g->show);
    word(b+10,r.x); word(b+12,r.y-39);
    word(b+14,r.x+r.w); word(b+16,r.y-39+r.h);
    word(b+18,slot*80); word(b+20,238);
    word(b+24,32); word(b+26,32); word(b+28,257); word(b+32,g->count);
    int pos=string(b,34+2*g->count,b+22,g->name);
    for(int i=0;i<g->count;i++) {
        Item *it=g->item+i;
        word(b+34+2*i,pos);
        uint8_t *e=b+pos;
        pos+=24;
        word(e,it->x); word(e+2,it->y);
        word(e+6,12); word(e+8,128); word(e+10,128);
        word(e+12,pos); word(e+14,pos+12); word(e+16,pos+140);
        word(b+pos+4,32); word(b+pos+6,32); word(b+pos+8,4);
        word(b+pos+10,257);
        pos+=12;
        int id=program_icon(it->program);
        int offset=id>=SOL_ICON?SOL_ART+(id-SOL_ICON)*256:ICONS+id*256;
        for(int j=0;j<256;j++) b[pos++]=art[offset+j];
        pos=string(b,pos,e+18,it->name);
        pos=string(b,pos,e+20,pm_command(it));
        pos=string(b,pos,e+22,"");
    }
    word(b+4,-checksum(b));
}
static int decode(uint8_t *b,Group *g) {
    if(rd(b)!=0x4d50||rd(b+2)!=0x4343||rd(b+6)!=3072||checksum(b)||
       rd(b+32)>ITEMS||rd(b+22)>3047||rd(b+8)<1||rd(b+8)>3) return 0;
    g->show=rd(b+8); g->count=rd(b+32);
    g->box=(Box){rd(b+10),rd(b+12)+39,rd(b+14)-rd(b+10),rd(b+16)-rd(b+12)};
    if(g->box.x+g->box.w>512||g->box.y+g->box.h>342||g->box.w<130||g->box.h<80) return 0;
    pm_copy(g->name,(char *)b+rd(b+22),24);
    for(int i=0;i<g->count;i++) {
        int p=rd(b+34+i*2);
        if(p>3048) return 0;
        uint8_t *e=b+p;
        if(rd(e+18)>3047||rd(e+20)>3040) return 0;
        Item *it=g->item+i;
        it->x=rd(e); it->y=rd(e+2);
        pm_copy(it->name,(char *)b+rd(e+18),24);
        char command[32];
        pm_copy(command,(char *)b+rd(e+20),31);
        it->program=pm_program(command);
        pm_copy(it->path,command,31);
        if(it->program<0) return 0;
    }
    return 1;
}
static char *add(char *p,const char *s) { while(*s) *p++=*s++; return p; }
static void ini(char *p) {
    p=add(p,"[Settings]\r\nWindow=0 0 512 342 3\r\nAutoArrange=");
    *p++='0'+pm.autoarrange;
    p=add(p,"\r\nMinOnRun="); *p++='0'+pm.minuse;
    p=add(p,"\r\nSaveSettings="); *p++='0'+pm.save;
    p=add(p,"\r\nOrder=");
    for(int i=GROUPS-1;i>=0;i--) if(pm.g[pm.order[i]].show) {
        *p++='1'+pm.order[i]; *p++=' ';
    }
    p=add(p,"\r\n[Groups]\r\n");
    for(int i=0;i<GROUPS;i++) if(pm.g[i].show) {
        p=add(p,"Group"); *p++='1'+i;
        p=add(p,"=C:\\WINDOWS\\"); p=add(p,groupfiles[i]); p=add(p,"\r\n");
    }
    p=add(p,"[Win68K]\r\nSpeed="); decimal(p,app.sensitivity);
    add(p+pm_len(p),"\r\n");
}
static const char *value(const char *s) {
    const char *p=(char *)bank[0];
    while(*p) {
        int i=0;
        while(s[i]&&p[i]==s[i]) i++;
        if(!s[i]) return p+i;
        while(*p&&*p++!='\n') {}
    }
    return "";
}
static void snapshot(void) {
    for(int i=0;i<7;i++) for(int j=0;j<3072;j++) saved[i][j]=bank[i][j];
}
void pm_save(void) {
    if(locked) { pm.ioerror=1; return; }
    unsigned changed=0,visible=1;
    for(int i=0;i<7;i++) {
        int n=i?3072:1024;
        for(int j=0;j<n;j++) bank[i][j]=i?0:' ';
        if(!i) ini((char *)bank[0]);
        else if(pm.g[i-1].show) {
            visible|=1u<<i;
            encode(bank[i],pm.g+i-1,i-1);
        }
        for(int j=0;j<n;j++) if(bank[i][j]!=saved[i][j]) { changed|=1u<<i; break; }
    }
    if(changed && !profiles(&app.disks[SYSTEM],bank,changed,visible)) {
        pm.ioerror=locked=1; return;
    }
    snapshot();
}
static void defaults(void) {
    pm.autoarrange=pm.save=1;
    pm.active=0; pm.selected=0;
    for(int i=0;i<GROUPS;i++) pm.order[i]=GROUPS-1-i;
    pm.g[0]=(Group){{19,55,474,155},NORMAL,4,"Main",
        {{39,15,WINFILE,"File Manager",""},{153,15,CONTROL,"Control Panel",""},
         {267,15,COMMAND,"MS-DOS Prompt",""},{381,15,README,"Read Me",""}}};
    pm.g[1]=(Group){{40,88,370,130},MINIMIZED,3,"Accessories",
        {{39,14,CALC_APP,"Calculator",""},{150,14,NOTE_APP,"Notepad",""},{261,14,COUNT_APP,"Counter",""}}};
    Group *accessories=pm.g+1;
    accessories->box.w=456;
    accessories->item[accessories->count++]=(Item){366,14,WIN16_APP,"Win16 Counter","CLICK.EXE"};
    pm.g[2]=(Group){{77,107,320,122},MINIMIZED,0,"Games",{{0}}};
    if(SOL_BYTES) pm.g[2]=(Group){{77,107,320,122},MINIMIZED,1,"Games",{{35,10,SOL_APP,"Solitaire",""}}};
    pm.g[3]=(Group){{105,125,300,122},MINIMIZED,0,"StartUp",{{0}}};
}
void pm_load(void) {
    defaults();
    if(!profiles(&app.disks[SYSTEM],bank,0,0)) goto bad;
    if(!bank[0][0]) { pm_save(); return; }
    bank[0][1023]=0;
    pm.autoarrange=*value("AutoArrange=")=='1';
    pm.minuse=*value("MinOnRun=")=='1';
    pm.save=*value("SaveSettings=")=='1';
    const char *p=value("Speed=");
    unsigned speed=0;
    while(*p>='0'&&*p<='9'&&speed<=SPEED_MAX) speed=speed*10+*p++-'0';
    if(speed>=SPEED_MIN&&speed<=SPEED_MAX) app.sensitivity=speed;
    int k=GROUPS,mask=0;
    for(int i=0;i<GROUPS;i++) pm.g[i].show=UNUSED;
    for(p=value("Order=");*p>='1'&&*p<'1'+GROUPS;p+=2) {
        int id=*p-'1';
        if((mask&(1<<id))||p[1]!=' '||!decode(bank[1+id],pm.g+id)) goto bad;
        mask|=1<<id; pm.order[--k]=id;
    }
    if(!mask) goto bad;
    for(int i=0;i<GROUPS;i++) if(!(mask&(1<<i))) pm.order[--k]=i;
    pm.active=pm.order[GROUPS-1];
    pm.selected=pm.g[pm.active].count?0:-1;
    snapshot();
    return;
bad:
    defaults(); locked=pm.ioerror=1;
}
