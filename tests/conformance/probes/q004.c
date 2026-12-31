#include "report.h"
#include "owner.h"
static WORD marker;
static WORD __near transfer;
static FARPROC thunk;
static unsigned depth,serial,initial;
long FAR PASCAL __export Nested(HWND w,UINT m,WPARAM a,LPARAM b) {
    LONG result;
    unsigned sp,ds;
    if(m!=WM_USER+7&&m!=WM_USER+8)return 0;
    depth++;
    line('E');byteout(serial++);byteout(depth);wordout(marker);wordout(m);wordout(a);
    wordout(HIWORD(b));wordout(LOWORD(b));byteout(getds()==initial);eol();
    sp=getsp();ds=getds();
    result=m==WM_USER+7?CallWindowProc(thunk,w,WM_USER+8,0x5678,0x6543210aL):0x76540000L|marker;
    line('L');byteout(serial++);byteout(depth);wordout(marker);wordout(HIWORD(result));
    wordout(LOWORD(result));wordout(getsp()-sp);byteout(ds==getds());eol();
    depth--;
    return result;
}
long FAR PASCAL __export Outer(HWND w,UINT m,WPARAM a,LPARAM b) {
    if(m==WM_DESTROY) PostQuitMessage(0);
    if(m==WM_USER+7)return CallWindowProc(thunk,w,m,a,b);
    return DefWindowProc(w,m,a,b);
}
MAIN {
    unsigned i,n=0,sp,ds;
    LONG r;
    HWND w;
    (void)cmd;(void)show;
    marker=prev?0x2222:0x1111;initial=getds();
    if(prev)n=GetInstanceData(prev,(BYTE __near *)&transfer,sizeof(transfer));
    begin(4);line('I');byteout(!!prev);wordout(n);wordout(transfer);eol();
    transfer=marker;
    w=owner(app,prev,Outer,"Q004",prev?230:30);
    if(!w)return 11;
    for(i=0;i<10;i++) {
        sp=getsp();ds=getds();
        thunk=MakeProcInstance((FARPROC)Nested,app);
        if(!thunk)return 12;
        r=SendMessage(w,WM_USER+7,0x1234,0x11223344L);
        FreeProcInstance((FARPROC)thunk);
        line('R');byteout(i);wordout(HIWORD(r));wordout(LOWORD(r));wordout(getsp()-sp);
        byteout(ds==getds());byteout(depth);eol();
    }
    i=finish((prev||(cmd&&*cmd=='B'))?"B:\\Q004B.TXT":"B:\\Q004.TXT");
    if(!prev&&cmd&&*cmd=='W') {
        MSG m;
        while(GetMessage(&m,NULL,0,0)){TranslateMessage(&m);DispatchMessage(&m);}
    } else DestroyWindow(w);
    return i;
}
