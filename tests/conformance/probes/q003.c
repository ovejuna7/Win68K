#include "report.h"
#include <commdlg.h>
#include "owner.h"
static struct { WORD pre; OPENFILENAME of; WORD post; } dialog;
static BYTE file[68],title[36],bytes[64];
static char payload[]="alpha\r\nsecond line\r\n";
long FAR PASCAL __export FileProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    return DefWindowProc(w,m,a,b);
}
MAIN {
    unsigned i,j,cap,guard,ok,n,sp,ds,io;
    DWORD err;
    HFILE f;
    HWND w;
    (void)cmd;(void)show;
    begin(3);
    w=owner(app,prev,FileProc,"Q003",40);
    if(!w)return 11;
    for(i=0;i<6;i++) {
        OPENFILENAME o={0};
        cap=i%3==1?8:64;
        for(j=0;j<68;j++)file[j]=0xa5;
        for(j=0;j<36;j++)title[j]=0x5a;
        lstrcpy((LPSTR)file+2,cap==8?"":(i<3?"B:\\IN.TXT":"B:\\OUT.TXT"));
        title[2]=0;
        o.lStructSize=sizeof(o);o.hwndOwner=w;o.lpstrFile=(LPSTR)file+2;o.nMaxFile=cap;
        o.lpstrFileTitle=(LPSTR)title+2;o.nMaxFileTitle=32;o.lpstrInitialDir="B:\\";
        o.Flags=OFN_HIDEREADONLY|OFN_NOCHANGEDIR|(i<3?OFN_FILEMUSTEXIST:0);
        dialog.pre=0x6192;dialog.post=0x8241;dialog.of=o;
        n=0;io=0;sp=getsp();ds=getds();
        ok=i<3?!!GetOpenFileName(&dialog.of):!!GetSaveFileName(&dialog.of);
        err=ok?0:CommDlgExtendedError();
        guard=dialog.pre==0x6192&&dialog.post==0x8241&&file[0]==165&&file[1]==165&&title[0]==90&&title[1]==90&&title[34]==90&&title[35]==90;
        for(j=2+cap;j<68;j++)if(file[j]!=165)guard=0;
        /* Never write a path supplied by a dialog unless the fixture matches exactly. */
        for(j=0;j<cap&&file[j+2];j++){}
        if(ok&&guard&&j<cap&&i%3==2&&!lstrcmpi((LPSTR)file+2,i<3?"B:\\IN.TXT":"B:\\OUT.TXT")) {
            if(i>=3) {
                f=_lcreat("B:\\OUT.TXT",0);
                if(f!=HFILE_ERROR) {
                    if(_lwrite(f,payload,sizeof(payload)-1)==sizeof(payload)-1)io|=1;
                    if(!_lclose(f))io|=2;
                }
            }
            f=_lopen((LPSTR)file+2,OF_READ);
            if(f!=HFILE_ERROR){
                io|=4;n=_lread(f,bytes,sizeof(bytes));
                if(!_lclose(f))io|=8;
            }
        }
        line('O');byteout(i);byteout(ok);wordout(HIWORD(err));wordout(LOWORD(err));
        byteout(GetFocus()==w);byteout(guard);wordout(getsp()-sp);byteout(ds==getds());
        wordout(dialog.of.nFileOffset);wordout(dialog.of.nFileExtension);
        byteout(io);wordout(n);
        for(j=2;j<cap+2;j++)byteout(file[j]);
        for(j=2;j<34;j++)byteout(title[j]);
        for(j=0;j<n&&j<64;j++)byteout(bytes[j]);
        eol();
    }
    DestroyWindow(w);
    return finish("B:\\Q003.TXT");
}
