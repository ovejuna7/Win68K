#include <windows.h>
static unsigned count;
long FAR PASCAL __export CounterProc(HWND w,UINT what,WPARAM p,LPARAM l) {
    PAINTSTRUCT paint;
    char buf[8];
    HDC dc;
    switch(what) {
    case WM_CREATE:
        CreateWindow("BUTTON","&Add",WS_CHILD|WS_VISIBLE|BS_DEFPUSHBUTTON,
                     30,40,70,23,w,(HMENU)1,((LPCREATESTRUCT)l)->hInstance,0);
        return 0;
    case WM_COMMAND:
        if(p==1 && HIWORD(l)==BN_CLICKED) {
            count=(count+1)%10000;
            InvalidateRect(w,NULL,TRUE);
        }
        return 0;
    case WM_PAINT:
        dc=BeginPaint(w,&paint);
        wsprintf(buf,"%u",count);
        TextOut(dc,60,12,buf,lstrlen(buf));
        EndPaint(w,&paint);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(w,what,p,l);
}
int PASCAL WinMain(HINSTANCE app,HINSTANCE prev,LPSTR cmd,int show) {
    WNDCLASS wc={0};
    HWND w;
    MSG m;
    (void)cmd;
    wc.lpfnWndProc=CounterProc;
    wc.hInstance=app;
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName="ClickCount";
    if(!prev && !RegisterClass(&wc)) return 1;
    w=CreateWindow("ClickCount","Counter",WS_OVERLAPPEDWINDOW,
                   40,40,150,110,NULL,NULL,app,NULL);
    if(!w) return 2;
    ShowWindow(w,show);
    while(GetMessage(&m,NULL,0,0)) { TranslateMessage(&m); DispatchMessage(&m); }
    return 0;
}
