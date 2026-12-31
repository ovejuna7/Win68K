#include <windows.h>
#include <windowsx.h>
#include <string.h>
#include "desktop.h"

static Desktop ui;
static unsigned char pixels[640*480];
static struct { BITMAPINFOHEADER hdr; RGBQUAD colors[256]; } dib;
static int zoom=2;

static LRESULT CALLBACK dispatch(HWND h,UINT msg,WPARAM key,LPARAM lp) {
    int event=-1;
    switch(msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(h,&ps);
        Surface s=ui.screen;
        StretchDIBits(dc,0,0,s.width*zoom,s.height*zoom,0,0,s.width,s.height,
                     pixels,(BITMAPINFO *)&dib,DIB_RGB_COLORS,SRCCOPY);
        EndPaint(h,&ps);
        return 0;
    }
    case WM_LBUTTONDOWN: SetCapture(h); event=DOWN; break;
    case WM_LBUTTONUP: event=UP; break;
    case WM_MOUSEMOVE: event=MOVE; break;
    case WM_KILLFOCUS:
    case WM_CANCELMODE:
    case WM_CAPTURECHANGED: if(ui.capture) event=ESC_KEY; break;
    case WM_KEYUP: if(key==VK_SPACE) event=SPACE_UP; break;
    case WM_KEYDOWN:
        if(key==VK_ESCAPE || key=='Q') {DestroyWindow(h);return 0;}
        if(key==VK_SPACE) event=SPACE_DOWN;
        if(key==VK_RETURN) event=ENTER_KEY;
        if(key==VK_TAB) event=TAB_KEY;
        break;
    case WM_DESTROY: PostQuitMessage(0);return 0;
    default: return DefWindowProc(h,msg,key,lp);
    }
    if(event!=-1) {
        desktop_event(&ui,event,GET_X_LPARAM(lp)/zoom,GET_Y_LPARAM(lp)/zoom);
        if(ui.dirty.w) {
            desktop_paint(&ui,0);
            InvalidateRect(h,NULL,FALSE);
        }
    }
    if(msg==WM_LBUTTONUP) ReleaseCapture();
    return 0;
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE prev,LPSTR args,int show) {
    int color=strstr(args,"color")!=NULL;
    Surface s=color?(Surface){pixels,640,480,640,8}:(Surface){pixels,512,342,64,1};
    if(GetSystemMetrics(SM_CYSCREEN)<s.height*2+80 || GetSystemMetrics(SM_CXSCREEN)<s.width*2+40) zoom=1;
    if(!desktop_init(&ui,s)) return 1;
    desktop_paint(&ui,1);
    dib.hdr=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),s.width,-s.height,1,(WORD)s.depth,BI_RGB};
    RGBQUAD palette[]={{255,255,255,0},{0,0,0,0},{128,0,0,0},{192,192,192,0},
                       {128,128,0,0},{255,255,255,0},{128,128,128,0}};
    memcpy(dib.colors,palette,sizeof palette);
    WNDCLASS wc={0};
    wc.lpfnWndProc=dispatch; wc.hInstance=instance;
    wc.lpszClassName="Win68KPreview"; wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    if(!RegisterClass(&wc)) return 2;
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT r={0,0,s.width*zoom,s.height*zoom};
    AdjustWindowRect(&r,style,FALSE);
    HWND h=CreateWindow(wc.lpszClassName,color?"Win68K  |  640 x 480 color preview":"Win68K  |  SE/30 display preview",
        style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,instance,NULL);
    if(!h) return 3;
    if(strstr(args,"--smoke")) {
        Box b=ui.window[COUNTER];
        LPARAM at=MAKELPARAM((b.x+65)*zoom,(b.y+90)*zoom);
        SendMessage(h,WM_LBUTTONDOWN,MK_LBUTTON,at);
        SendMessage(h,WM_LBUTTONUP,0,at);
        SendMessage(h,WM_KEYDOWN,VK_SPACE,0);
        SendMessage(h,WM_KEYUP,VK_SPACE,0);
        int pass=ui.count==2 && !ui.capture && GetCapture()!=h;
        DestroyWindow(h);
        return pass?0:4;
    }
    ShowWindow(h,show);
    MSG m;
    while(GetMessage(&m,NULL,0,0)>0) { TranslateMessage(&m); DispatchMessage(&m); }
    return 0;
}
