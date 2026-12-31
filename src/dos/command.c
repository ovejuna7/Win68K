/* Small native command interpreter over the same directory and file handles. */
#include "ui.h"
#include "guest.h"
enum { COLS=62, ROWS=20, TOP=23, HEIGHT=15 };
static char history[ROWS][COLS+1],line[70];
static int used,rows,first;
static void emit(const char *s) {
    do {
        if(rows==ROWS) { first=(first+1)%ROWS; rows--; }
        char *out=history[(first+rows++)%ROWS];
        for(int i=0;*s&&i<COLS;i++) *out++=*s++;
        *out=0;
    } while(*s);
}
void console_emit(const char *s) { emit(s); }
static void drives(void) {
    emit("Drive   Format   Access      Location");
    emit(" A:     FAT16/12 Read only   Win68K boot or DOS data floppy");
    if(ram_mode()) {
        emit(" B:     FAT12    Read/write  Exchange in RAM");
        emit(" C:     FAT16    Read/write  Win68K system in RAM");
        emit(" D:     HFS      Read only   Sample Mac volume in RAM");
        emit("");
        emit("Changes last until restart. Mac hard disk is not mounted.");
    } else {
        emit(" B:     FAT12    Read/write  SCSI exchange partition");
        emit(" C:     FAT16    Read/write  SCSI system partition");
        emit(" D:     HFS      Read only   SCSI sample Mac partition");
    }
}
static void leave(void) {
    used=rows=first=0;
    pm.minimized=0;
    pm_return();
}
void console_start(void) {
    used=rows=first=0;
    emit("DOS/68K   Win68K for Macintosh");
    emit("Type HELP for commands or EXIT for Program Manager.");
    emit("");
    app.mode=DOS;
}
static Entry *find(const char *name) {
    for(int i=0;i<app.count;i++) if(!compare(app.items[i].name,name)) return app.items+i;
    return 0;
}
static char *token(char **p) {
    while(**p==' ') (*p)++;
    char *start=*p;
    while(**p && **p!=' ') (*p)++;
    if(**p) *(*p)++=0;
    return start;
}
static void type_file(Entry *e) {
    File f;
    if(!open_file(&f,&app.disks[app.drive],e,0)) { emit("CANNOT OPEN"); return; }
    char buf[82];
    int i=0;
    while(f.pos<e->size && f.pos<65536) {
        uint8_t data[512];
        int n=read_file(&f,data,sizeof data);
        if(n<=0) { emit("READ ERROR"); break; }
        for(int j=0;j<n;j++) {
            int c=data[j];
            if(c==10) continue;
            if(c!=13) buf[i++]=c>=32&&c<127?c:'.';
            if(c==13 || i==80) { buf[i]=0; emit(buf); i=0; }
        }
    }
    buf[i]=0;
    if(i) emit(buf);
    if(e->size>65536) emit("64K LIMIT");
    close_file(&f);
}
static int drive(const char *s) { return *s>='A'&&*s<='D'&&s[1]==':'; }
static void execute(void) {
    char *p=line,*cmd=token(&p);
    if(executable(cmd)) { guest_start(cmd,p); return; }
    char *arg=token(&p),*dest=token(&p);
    if(!*cmd) return;
    if(drive(cmd)&&!cmd[2]) { navigate(*cmd-'A'); emit(app.status); }
    else if(!compare(cmd,"FILES")||!compare(cmd,"WINFILE")) app.mode=FILES;
    else if(!compare(cmd,"EXIT")) leave();
    else if(!compare(cmd,"MEM")) guest_memory();
    else if(!compare(cmd,"DRIVES")) drives();
    else if(!compare(cmd,"CLS")) rows=first=0;
    else if(!compare(cmd,"HELP")) {
        emit("Run a DOS executable by path, e.g. A:\\CHECK.COM");
        emit("MEM       Show Macintosh RAM, DOS memory and load cache");
        emit("DRIVES    Show drive letters and where files are stored");
        emit("A: B: C: D:    Change drive      DIR    List files");
        emit("CD name   CD ..   CD \\           TYPE name");
        emit("COPY name C:    COPY A:FLOPPY.TXT B:NEW.TXT");
        emit("MOUSE 20-200    Set mouse speed in percent");
        emit("CLS       Clear screen           FILES  File Manager");
        emit("EXIT      Return to Program Manager");
    } else if(!compare(cmd,"MOUSE")) {
        unsigned n=0;
        while(*arg>='0'&&*arg<='9'&&n<=SPEED_MAX) n=10*n+*arg++-'0';
        if(*arg||*dest||n<SPEED_MIN||n>SPEED_MAX) emit("Use MOUSE 20 to 200.");
        else {
            char value[24]="Mouse speed ";
            decimal(value+12,n);
            append(value,"%");
            emit(value);
            app.sensitivity=n;
        }
    } else if(!compare(cmd,"DIR")) {
        if(!app.disks[app.drive].format) { emit("DRIVE NOT READY"); return; }
        for(int i=0;i<app.count;i++) {
            Entry *e=app.order[i];
            char text[64]={0};
            int j=0;
            while(e->name[j]) { text[j]=e->name[j]; j++; }
            while(j<34) text[j++]=' ';
            if(e->folder) append(text+j,"<DIR>");
            else {
                char size[11]; decimal(size,e->size);
                while(j<44-pm_len(size)) text[j++]=' ';
                append(text+j,size);
            }
            emit(text);
        }
    } else if(!compare(cmd,"CD")) {
        Entry *e=find(arg);
        if(!compare(arg,"..")) enter_dir(0);
        else if(!compare(arg,"\\")) navigate(app.drive);
        else if(e&&e->folder) enter_dir(e);
        else emit("DIRECTORY NOT FOUND");
    } else if(!compare(cmd,"TYPE")||!compare(cmd,"COPY")) {
        int old=app.drive,depth=app.depth;
        int change=drive(arg);
        if(change) { navigate(*arg-'A'); arg+=2; }
        Entry *e=find(arg);
        if(!e||e->folder) emit("FILE NOT FOUND");
        else if(*cmd=='T') type_file(e);
        else if(!drive(dest)) emit("USE COPY NAME B: OR COPY NAME C:NAME.TXT");
        else emit(send_file(e,*dest-'A',dest[2]?dest+2:e->name));
        if(change) {
            /* An explicit drive reads its root without losing the caller's path. */
            navigate(old);
            for(int i=0;i<depth;i++) enter_dir(&app.path[i]);
        }
    } else emit("UNKNOWN COMMAND. TYPE HELP.");
}
static int prompt(char *buf) {
    char *p=buf;
    *p++='A'+app.drive; *p++=':'; *p++='\\';
    for(int i=0;i<app.depth;i++) {
        if(i) *p++='\\';
        p=append(p,app.path[i].name);
    }
    *p++='>';
    for(int j=0;j<used;j++) *p++=line[j];
    *p=0;
    return p-buf;
}
enum { PROMPT_SIZE=MAX_DEPTH*32+sizeof line+6 };
void console_key(int key) {
    if(key==K_ESC) leave();
    else if(key==K_RETURN) {
        char buf[PROMPT_SIZE];
        prompt(buf); emit(buf); line[used]=0; execute(); used=0;
    } else if(key==K_BACK) { if(used) used--; }
    else if(key>=32&&key<127&&used<68) line[used++]=key;
}
Box console_line(void) { return BOX(0,TOP+rows*HEIGHT,512,HEIGHT); }
/* The fixed font fits 62 byte-aligned columns on the SE/30.
   Redraw just the input row between commands. */
static void textrow(Surface *s,int row,const char *p) {
    int y=TOP+row*HEIGHT;
    for(int i=0;p[i]&&i<COLS;i++) {
        unsigned c=(unsigned char)p[i];
        if(c<32||c>126) c='?';
        int off=FIXED+33*(c-32)+1;
        if(s->depth==1) {
            uint8_t *dst=s->pixels+y*s->stride+1+i;
            for(int j=0;j<HEIGHT;j++) dst[j*s->stride]=~desk_art[off+2*j];
        } else sprite(8+i*8,y,off,2,0,8,HEIGHT,WHITE);
    }
}
void console_paint(Surface *s,Box dirty) {
    fill(s,dirty,dirty,INK);
    ui_bind(s);
    if(dirty.y<TOP) {
        ui_title(SCREEN,"DOS/68K Prompt",0);
        ui_rect(0,18,512,1,WHITE);
        for(int i=0;i<rows;i++) textrow(s,i,history[(first+i)%ROWS]);
    }
    char buf[PROMPT_SIZE];
    int n=prompt(buf);
    buf[n++]='_'; buf[n]=0;
    textrow(s,rows,buf+(n>COLS?n-COLS:0));
}
