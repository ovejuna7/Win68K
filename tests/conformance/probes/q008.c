/* Use real keyboard input in the disposable guest. Posted messages do not
   exercise WH_KEYBOARD. A leaves a hook installed when it exits. */
#define STRICT
#include "report.h"
#include "owner.h"
static HHOOK older,newer;
static unsigned peer,bad,seen;
static void record(char id,int code,WPARAM key,LPARAM data) {
    line(id);wordout(code);wordout(key);wordout(LOWORD(data));eol();
}
LRESULT FAR PASCAL __export First(int code,WPARAM key,LPARAM data) {
    if(code==HC_ACTION && !(HIWORD(data)&0x8000)) {
        record('A',code,key,data);
        if(key=='1') return 1;
    }
    return DefHookProc(code,key,data,&older);
}
LRESULT FAR PASCAL __export Second(int code,WPARAM key,LPARAM data) {
    unsigned sp=getsp(),ds=getds();
    LRESULT r;
    if(code==HC_ACTION && !(HIWORD(data)&0x8000)) record('B',code,key,data);
    r=DefHookProc(code,key,data,&newer);
    if(getsp()!=sp||getds()!=ds) bad++;
    if(code==HC_ACTION && !(HIWORD(data)&0x8000)) {
        line('R');wordout(HIWORD(r));wordout(LOWORD(r));eol();
    }
    return r;
}
LRESULT FAR PASCAL __export Window(HWND w,UINT m,WPARAM key,LPARAM data) {
    if(m==WM_KEYDOWN) {
        line('K');wordout(key);eol();seen++;
        if(!peer&&key=='2') {
            line('U');
            byteout(!!UnhookWindowsHook(WH_KEYBOARD,Second));
            byteout(!!UnhookWindowsHook(WH_KEYBOARD,Second));
            byteout(!!UnhookWindowsHook(WH_KEYBOARD,First));eol();
        }
        if(key==(peer?'4':'3')) {
            if(!peer) older=SetWindowsHook(WH_KEYBOARD,First);
            DestroyWindow(w);
        }
        return 0;
    }
    if(m==WM_DESTROY) {PostQuitMessage(0);return 0;}
    return DefWindowProc(w,m,key,data);
}
MAIN {
    MSG m;
    HWND w;
    unsigned sp,ds;
    (void)show;
    while(cmd&&*cmd==' ')cmd++;
    peer=cmd&&*cmd=='B';
    begin(8);line('I');byteout(peer);eol();
    w=owner(app,prev,Window,"Q008",peer?230:25);
    if(!w)return 11;
    sp=getsp();ds=getds();
    if(!peer) {
        line('N');byteout(!!SetWindowsHook(99,First));
        byteout(!!UnhookWindowsHook(WH_KEYBOARD,First));eol();
        older=SetWindowsHook(WH_KEYBOARD,First);
        newer=SetWindowsHook(WH_KEYBOARD,Second);
        PostMessage(w,WM_KEYDOWN,'0',1L);
    }
    while(GetMessage(&m,NULL,0,0)) DispatchMessage(&m);
    line('X');wordout(seen);wordout(bad);wordout(getsp()-sp);byteout(ds==getds());eol();
    return finish(peer?"B:\\Q008B.TXT":"B:\\Q008.TXT");
}
