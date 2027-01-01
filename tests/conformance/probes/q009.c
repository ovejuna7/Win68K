/* One original executable, two instances. The child must see its own tail
   and show command. The owner must keep pumping until the child exits. */
#include "report.h"
#include "owner.h"
static unsigned child;
LRESULT FAR PASCAL __export LaunchProc(HWND w,UINT msg,WPARAM key,LPARAM data) {
    if(msg==WM_KEYDOWN) {
        line('K');wordout(key);wordout(GetNumTasks());eol();
        if(key==(child?'3':'4')) DestroyWindow(w);
        return 0;
    }
    if(msg==WM_DESTROY) {PostQuitMessage(0);return 0;}
    return DefWindowProc(w,msg,key,data);
}
MAIN {
    MSG m;
    unsigned sp=getsp(),ds=getds(),r;
    while(cmd&&*cmd==' ')cmd++;
    child=cmd&&*cmd;
    begin(9);line('I');byteout(child);byteout(!!prev);eol();
    if(!owner(app,prev,LaunchProc,"Q009",child?230:25))return 11;
    if(child) {
        line('T');byteout(!lstrcmp(cmd,"child \"two words\" /test"));wordout(show);eol();
    } else {
        line('E');wordout(WinExec("A:\\ABSENT.EXE",1));
        wordout(WinExec("A:\\BROKEN.EXE",1));
        wordout(WinExec("\"A:\\Q009.EXE",1));eol();
        r=WinExec("\"A:\\Q009.EXE\"   child \"two words\" /test",SW_SHOWNORMAL);
        line('L');byteout(r>31);wordout(GetNumTasks());eol();
        if(r<=31)return 12;
        line('F');wordout(WinExec("A:\\Q009.EXE extra",1));eol();
    }
    while(GetMessage(&m,NULL,0,0))DispatchMessage(&m);
    line('X');wordout(getsp()-sp);byteout(ds==getds());eol();
    return finish(child?"B:\\Q009B.TXT":"B:\\Q009.TXT");
}
