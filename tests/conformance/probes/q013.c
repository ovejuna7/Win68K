/* Record one real key. Supply one independent playback event and unhook
   from HC_SKIP. Posted WM_KEYDOWN must bypass the journal. */
#define STRICT
#include "report.h"
#include "owner.h"
static unsigned captured,requests,skips;
LRESULT FAR PASCAL __export Record(int code,WPARAM key,LPARAM data) {
    EVENTMSG FAR *e=(EVENTMSG FAR *)data;
    if(code==HC_ACTION&&e&&e->message==WM_KEYDOWN) {
        captured++;
        line('R');wordout(e->paramL&255);eol();
    }
    return 0;
}
LRESULT FAR PASCAL __export Play(int code,WPARAM key,LPARAM data) {
    EVENTMSG FAR *e=(EVENTMSG FAR *)data;
    if(code==HC_GETNEXT&&e) {
        requests++;
        e->message=WM_KEYDOWN;e->paramL='2';e->paramH=0;e->time=0;
    }
    if(code==HC_SKIP) {
        skips++;
        line('U');byteout(!!UnhookWindowsHook(WH_JOURNALPLAYBACK,Play));eol();
    }
    return 0;
}
LRESULT FAR PASCAL __export Journal(HWND w,UINT msg,WPARAM key,LPARAM data) {
    if(msg==WM_KEYDOWN) {
        line('K');wordout(key);eol();
        if(key=='1') {
            line('S');byteout(!!UnhookWindowsHook(WH_JOURNALRECORD,Record));
            byteout(!!SetWindowsHook(WH_JOURNALPLAYBACK,Play));eol();
        }
        if(key=='2')DestroyWindow(w);
        return 0;
    }
    if(msg==WM_DESTROY) {PostQuitMessage(0);return 0;}
    return DefWindowProc(w,msg,key,data);
}
MAIN {
    MSG m;
    HWND w;
    unsigned sp=getsp(),ds=getds();
    begin(13);
    w=owner(app,prev,Journal,"Q013",25);
    if(!w)return 10;
    if(!SetWindowsHook(WH_JOURNALRECORD,Record))return 11;
    PostMessage(w,WM_KEYDOWN,'0',1L);
    while(GetMessage(&m,NULL,0,0)) DispatchMessage(&m);
    line('X');wordout(captured);wordout(requests);wordout(skips);
    wordout(getsp()-sp);byteout(ds==getds());eol();
    return finish("B:\\Q013.TXT");
}
