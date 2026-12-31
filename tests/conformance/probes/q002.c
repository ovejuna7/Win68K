#include "report.h"
#include <commdlg.h>
#include "owner.h"
static struct { WORD left; LOGFONT lf; WORD right; } font;
static struct { WORD left; CHOOSEFONT cf; WORD right; } box;
static unsigned hooks,focus;
static unsigned events[48],count;
static void event(unsigned e) { if(count<48) events[count++]=e; else overflow=1; }
long FAR PASCAL __export OwnerProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    if(m==WM_KILLFOCUS||m==WM_SETFOCUS) {event(m);focus++;}
    return DefWindowProc(w,m,a,b);
}
UINT FAR PASCAL __export FontHook(HWND w,UINT m,WPARAM a,LPARAM b) {
    (void)w;(void)b;
    if(m==WM_INITDIALOG||m==WM_DESTROY||(m==WM_COMMAND&&(a==IDOK||a==IDCANCEL))) {
        hooks++; event(m==WM_COMMAND?0x4000+a:0x8000+m);
    }
    return 0;
}
MAIN {
    HWND w;
    FARPROC hook;
    unsigned i,j,sp,ds,ok;
    DWORD err;
    (void)cmd;(void)show;
    begin(2);
    w=owner(app,prev,OwnerProc,"Q002",40);
    if(!w) return 11;
    hook=MakeProcInstance((FARPROC)FontHook,app);
    if(!hook) return 12;
    for(i=0;i<4;i++) {
        LOGFONT lf={0};
        CHOOSEFONT cf={0};
        font.left=box.left=0xA137;font.right=box.right=0x59CF;
        lf.lfHeight=-12;lf.lfWeight=400;
        lstrcpy(lf.lfFaceName,"System");
        font.lf=lf;
        cf.lStructSize=sizeof(cf);cf.hwndOwner=w;cf.lpLogFont=&font.lf;
        cf.Flags=CF_SCREENFONTS|CF_INITTOLOGFONTSTRUCT;
        if(i>=2){cf.Flags|=CF_ENABLEHOOK;cf.lpfnHook=(LPCFHOOKPROC)hook;}
        box.cf=cf;
        count=hooks=focus=0;
        sp=getsp();ds=getds();
        ok=!!ChooseFont(&box.cf);
        err=ok?0:CommDlgExtendedError();
        line('F');byteout(i);byteout(ok);wordout(HIWORD(err));wordout(LOWORD(err));
        byteout(GetFocus()==w);byteout(font.left==0xA137&&box.left==0xA137&&font.right==0x59CF&&box.right==0x59CF);
        wordout(getsp()-sp);byteout(ds==getds());byteout(hooks);byteout(focus);
        wordout(box.cf.iPointSize);wordout(box.cf.nFontType);
        for(j=0;j<sizeof(LOGFONT);j++) byteout(((BYTE FAR *)&font.lf)[j]);
        for(j=0;j<count;j++) wordout(events[j]);
        eol();
    }
    FreeProcInstance(hook);
    DestroyWindow(w);
    return finish("B:\\Q002.TXT");
}
