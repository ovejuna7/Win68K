#define STRICT
#include "report.h"
LRESULT FAR PASCAL __export Hook(int code,WPARAM key,LPARAM data){return 0;}
MAIN {
    HHOOK hook;
    UNUSED;
    begin(12);
    line('N');hook=SetWindowsHook(99,Hook);wordout(HIWORD(hook));wordout(LOWORD(hook));
    byteout(UnhookWindowsHook(99,Hook));eol();
    line('N');hook=SetWindowsHook(-99,Hook);wordout(HIWORD(hook));wordout(LOWORD(hook));
    byteout(UnhookWindowsHook(-99,Hook));eol();
    return finish("B:\\Q012.TXT");
}
