/* Original Win16 probes. One bounded ASCII report per fresh exchange volume. */
#include <windows.h>
static char report[4096];
static unsigned used,overflow;
static void byteout(unsigned x) {
    static const char hex[]="0123456789ABCDEF";
    if(used>sizeof(report)-2) { overflow=1;return; }
    report[used++]=hex[(x>>4)&15];report[used++]=hex[x&15];
}
static void wordout(unsigned x) { byteout(x>>8);byteout(x); }
static void eol(void) {
    if(used>sizeof(report)-2) { overflow=1;return; }
    report[used++]='\r';report[used++]='\n';
}
static void line(char tag) {
    if(used>=sizeof(report)) {overflow=1;return;}
    report[used++]=tag;
}
static void begin(unsigned id) {
    DWORD ver=GetVersion(),mode=GetWinFlags();
    line('Q');wordout(1);wordout(id);wordout(LOWORD(ver));wordout(LOWORD(mode));eol();
}
static int finish(LPCSTR path) {
    unsigned i,sum=0,n=used;
    HFILE fd;
    for(i=0;i<n;i++) sum=sum*31+(BYTE)report[i];
    line('Z');wordout(n);wordout(sum);eol();
    if(overflow) return 81;
    fd=_lcreat(path,0);
    if(fd==HFILE_ERROR) return 82;
    i=_lwrite(fd,report,used);
    if(_lclose(fd)==HFILE_ERROR) return 83;
    return i==used?0:84;
}
static unsigned getsp(void);
#pragma aux getsp = "mov ax,sp" value [ax] modify exact [ax];
static unsigned getds(void);
#pragma aux getds = "mov ax,ds" value [ax] modify exact [ax];
#define MAIN int PASCAL WinMain(HINSTANCE app,HINSTANCE prev,LPSTR cmd,int show)
#define UNUSED (void)app;(void)prev;(void)cmd;(void)show
