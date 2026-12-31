#include "report.h"
#include "owner.h"
static unsigned role,ticks,paints,closing,late,clicks,after,closed,killed,badid;
long FAR PASCAL __export TaskProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    PAINTSTRUCT ps;
    HDC dc;
    if(m==WM_TIMER) {
        if(a!=7) badid++;
        if(closing) late++;
        ticks++;
        if(ticks==1) {line('T');wordout(a);eol();}
        if(clicks&&role&&!closing&&!after) {after=1;InvalidateRect(w,NULL,TRUE);}
        return 0;
    }
    if(m==WM_KEYDOWN&&a==VK_SPACE) {
        clicks++;line('C');byteout(!!ticks);eol();
        if(!role) PostMessage(w,WM_CLOSE,0,0);
        return 0;
    }
    if(m==WM_PAINT) {
        dc=BeginPaint(w,&ps);
        TextOut(dc,4,4,role?(after?"ALIVE":"SECOND"):"FIRST",role?(after?5:6):5);
        EndPaint(w,&ps);paints++;
        if(after&&!closing) {line('P');byteout(1);eol();PostMessage(w,WM_CLOSE,0,0);}
        return 0;
    }
    if(m==WM_CLOSE){
        closing=1;killed=!!KillTimer(w,7);DestroyWindow(w);return 0;
    }
    if(m==WM_DESTROY){
        closed++;PostQuitMessage(0);return 0;
    }
    return DefWindowProc(w,m,a,b);
}
MAIN {
    MSG m;
    HWND w;
    unsigned sp,ds;
    (void)show;
    while(cmd&&*cmd==' ')cmd++;
    role=cmd&&*cmd=='B';
    begin(5);line('I');byteout(role);eol();
    w=owner(app,prev,TaskProc,"Q005",role?230:25);
    if(!w||!SetTimer(w,7,250,NULL))return 11;
    sp=getsp();ds=getds();
    while(GetMessage(&m,NULL,0,0)) {TranslateMessage(&m);DispatchMessage(&m);}
    line('X');byteout(killed);byteout(closed);wordout(late);wordout(badid);wordout(clicks);
    byteout(after);wordout(getsp()-sp);byteout(ds==getds());wordout(ticks);wordout(paints);eol();
    return finish(role?"B:\\Q005B.TXT":"B:\\Q005.TXT");
}
