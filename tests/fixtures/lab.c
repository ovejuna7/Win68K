#include <windows.h>
typedef int (FAR PASCAL *Callback)(int);
typedef int (FAR PASCAL *Twice)(int,Callback);
int FAR PASCAL __export plusone(int i) {return i+1;}
static int hits;
long FAR PASCAL __export LabProc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    PAINTSTRUCT ps;
    HDC dc;
    char s[32];
    switch(msg) {
    case WM_CREATE:
        CreateWindow("EDIT","type",WS_CHILD|WS_VISIBLE,8,38,106,20,w,(HMENU)4,((LPCREATESTRUCT)lp)->hInstance,0);
        CreateWindow("BUTTON","OK",WS_CHILD|WS_VISIBLE,120,38,48,20,w,(HMENU)5,((LPCREATESTRUCT)lp)->hInstance,0);
        CreateWindow("BUTTON","Cancel",WS_CHILD|WS_VISIBLE,172,38,52,20,w,(HMENU)6,((LPCREATESTRUCT)lp)->hInstance,0);
        return 0;
    case WM_USER+1:return 42;
    case WM_TIMER: KillTimer(w,wp);hits=1;InvalidateRect(w,NULL,TRUE);return 0;
    case WM_COMMAND:
        if(wp==6) DestroyWindow(w);
        if(wp==5) {hits++;InvalidateRect(w,NULL,TRUE);}
        return 0;
    case WM_PAINT:
        dc=BeginPaint(w,&ps);
        TextOut(dc,8,1,"DLL result 42",13);
        if(hits) { GetDlgItemText(w,4,s,sizeof s);TextOut(dc,8,18,s,lstrlen(s)); }
        EndPaint(w,&ps);
        return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProc(w,msg,wp,lp);
}
int PASCAL WinMain(HINSTANCE app,HINSTANCE prev,LPSTR cmd,int show) {
    HINSTANCE dll;
    Twice f;
    WNDCLASS wc={0};
    MSG msg;
    HWND w;
    HGLOBAL h;
    char FAR *p;
    int i;
    HFILE file;
    char data[10];
    (void)prev;(void)cmd;
    file=_lcreat("B:\\LAB.TXT",0);
    if(file==HFILE_ERROR||_lwrite(file,"Hello",5)!=5||_hwrite(file,"68K",3)!=3||_lclose(file)) return 21;
    file=_lopen("B:\\LAB.TXT",OF_READ);
    if(file==HFILE_ERROR||_hread(file,data,8)!=8||_lclose(file)) return 22;
    data[8]=0;
    if(lstrcmp(data,"Hello68K")) return 23;
    if((UINT)LoadLibrary("ABSENT.DLL")>=32) return 11;
    for(i=0;i<2;i++) {
        dll=LoadLibrary("MATH.DLL");
        if((UINT)dll<32) return 12;
        f=(Twice)GetProcAddress(dll,"TWICE");
        if(!f||f!=(Twice)GetProcAddress(dll,MAKEINTRESOURCE(7))) return 13;
        if(f(20,plusone)!=42) return 14;
        FreeLibrary(dll);
    }
    h=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,32);
    if(!h) return 15;
    p=GlobalLock(h);
    if(!p||*p) return 16;
    lstrcpy(p,"Services");
    GlobalUnlock(h);
    h=GlobalReAlloc(h,64,GMEM_MOVEABLE);
    if(!h) return 17;
    p=GlobalLock(h);
    if(lstrcmp(p,"Services")) return 18;
    wc.hInstance=app;wc.lpfnWndProc=LabProc;wc.lpszClassName="Lab";
    if(!RegisterClass(&wc)) return 19;
    w=CreateWindow("Lab",p,WS_OVERLAPPEDWINDOW,40,40,240,100,0,0,app,0);
    GlobalUnlock(h);GlobalFree(h);
    if(!w||SendMessage(w,WM_USER+1,0,0)!=42) return 20;
    ShowWindow(w,show);
    UpdateWindow(w);
    SetTimer(w,11,1000,NULL);
    while(GetMessage(&msg,0,0,0)) DispatchMessage(&msg);
    return 0;
}
