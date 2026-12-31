static HWND owner(HINSTANCE app,HINSTANCE prev,WNDPROC proc,LPSTR name,int x) {
    WNDCLASS wc={0};
    HWND w;
    wc.lpfnWndProc=proc;wc.hInstance=app;
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName=name;
    if(!prev&&!RegisterClass(&wc)) return NULL;
    w=CreateWindow(name,name,WS_OVERLAPPEDWINDOW,x,35,180,105,NULL,NULL,app,NULL);
    if(w) { ShowWindow(w,SW_SHOWNORMAL); UpdateWindow(w);SetFocus(w); }
    return w;
}
