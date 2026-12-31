#include "report.h"
#include "owner.h"
static BYTE src[128];
static unsigned painted,failed;
long FAR PASCAL __export PaintProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    PAINTSTRUCT ps;
    HDC d,s;
    HBITMAP bm;
    HGDIOBJ old;
    if(m==WM_PAINT){
        d=BeginPaint(w,&ps);
        s=CreateCompatibleDC(d);
        bm=CreateBitmap(64,16,1,1,src);
        old=SelectObject(s,bm);
        if(!d||!s||!bm||!old)failed|=1;
        if(!BitBlt(d,16,4,32,8,s,8,2,SRCCOPY))failed|=2;
        if(!BitBlt(d,13,20,32,8,s,8,2,SRCCOPY))failed|=4;
        if(SelectObject(s,old)!=bm)failed|=8;
        if(!DeleteObject(bm))failed|=16;
        if(!DeleteDC(s))failed|=32;
        EndPaint(w,&ps);
        painted++;return 0;
    }
    if(m==WM_KEYDOWN&&a==VK_SPACE){DestroyWindow(w);return 0;}
    if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
    return DefWindowProc(w,m,a,b);
}
MAIN {
    MSG m;
    HWND w;
    unsigned i;
    UNUSED;
    begin(7);
    for(i=0;i<128;i++)src[i]=(BYTE)(((i/8)&1?0x55:0xaa)^((i%8)==(i/8)%8?1<<(i/8%8):0));
    w=owner(app,prev,PaintProc,"Q007",40);
    if(!w)return 11;
    while(GetMessage(&m,NULL,0,0)){TranslateMessage(&m);DispatchMessage(&m);}
    line('V');wordout(painted);wordout(failed);eol();
    return finish("B:\\Q007.TXT");
}
