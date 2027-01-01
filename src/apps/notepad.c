#include "../core/se30_layout.h"
/* One printable-ASCII buffer. Keep offsets in characters, translating
   CR, LF and CRLF on input and writing DOS line endings on output. */
#include "ui.h"
Box note_box;
static int columns,lines;
enum { CAP=16384,OPEN=1,SAVE,FIND,PROMPT,OVERWRITE,ALERT,NP_ABOUT,HELPBOX };
static const char *const file[]={"New","Open...","Save","Save As...","","Exit",0};
static const char *const edit[]={"Undo\tCtrl+Z","","Cut\tCtrl+X","Copy\tCtrl+C","Paste\tCtrl+V","Delete\tDel","Select All","","Word Wrap",0};
static const char *const search[]={"Find...","Find Next\tF3",0};
static const char *const help[]={"Contents","","About Notepad...",0};
static Menu bar[]={{"File",2,148,file},{"Edit",48,164,edit},{"Search",94,155,search},{"Help",454,175,help},{0}};
typedef struct {char text[CAP+1];int n,pos,mark,dirty;} Document;
static Document doc,previous;
static char name[40],input[40],query[40];
static int canUndo,wrap=1,scroll,left,after,backToFiles,editable,selectField;
static int files,topFile,visible[MAX_FILES];
static const char *error;
static Entry dir[MAX_FILES];
static uint8_t raw[CAP*2];
static int start[CAP+2],end[CAP+2],rows,row;
static int lo(void) {return doc.mark<doc.pos?doc.mark:doc.pos;}
static int hi(void) {return doc.mark>doc.pos?doc.mark:doc.pos;}
static void alert(const char *s) {error=s;modal=ALERT;after=0;}
static void snapshot(Document *out,const Document *in) {
    out->n=in->n;out->pos=in->pos;out->mark=in->mark;out->dirty=in->dirty;
    for(int i=0;i<=in->n;i++) out->text[i]=in->text[i];
}
static void layout(int follow) {
    int p=0;
    rows=row=0;
    do {
        int a=p,space=-1;
        while(p<doc.n&&doc.text[p]!='\n'&&(!wrap||p-a<columns)) {
            if(doc.text[p++]==' ') space=p;
        }
        if(wrap&&p-a==columns&&p<doc.n&&doc.text[p]!='\n'&&space>a) p=space;
        start[rows]=a;end[rows]=p;
        if(doc.pos>=a) row=rows;
        rows++;
        if(p==doc.n) break;
        if(doc.text[p]=='\n') p++;
    } while(p<=doc.n);
    if(follow) {
        if(row<scroll) scroll=row;
        if(row>=scroll+lines) scroll=row-lines+1;
        int column=doc.pos-start[row];
        if(column<left) left=column;
        if(column>left+columns) left=column-columns;
    }
    if(wrap) left=0;
    if(scroll>=rows) scroll=rows-1;
}
static void replace(const char *s) {
    int a=lo(),b=hi(),len=pm_len(s),change=len-(b-a);
    if(doc.n+change>CAP) {alert("The document exceeds 16 KB.");return;}
    if(a==b&&!len) return;
    snapshot(&previous,&doc);canUndo=1;
    if(change>0) for(int i=doc.n;i>=b;i--) doc.text[i+change]=doc.text[i];
    else if(change<0) for(int i=b;i<=doc.n;i++) doc.text[i+change]=doc.text[i];
    for(int i=0;i<len;i++) doc.text[a+i]=s[i];
    doc.n+=change;doc.pos=doc.mark=a+len;doc.dirty=1;
}
static void new_doc(void) {
    doc=(Document){0};name[0]=0;canUndo=scroll=left=editable=0;
}
static void load(Volume *v,Entry *e,int root) {
    File f;
    if(e->folder||e->size>sizeof raw) {alert("Choose a smaller text file.");return;}
    if(!open_file(&f,v,e,0)) {alert("Cannot open this file.");return;}
    int n=read_file(&f,raw,e->size);close_file(&f);
    if(n!=(int)e->size) {alert("Read error.");return;}
    int j=0;
    for(int i=0;i<n;i++) {
        int c=raw[i];
        if(c==13) {c=10;if(i+1<n&&raw[i+1]==10) i++;}
        if(c==26&&i==n-1) break;
        if(c!=9&&c!=10&&(c<32||c>126)) {alert("Only plain ASCII text is supported.");return;}
        if(j==CAP) {alert("The document exceeds 16 KB.");return;}
        raw[j++]=c;
    }
    new_doc();
    for(int i=0;i<j;i++) doc.text[i]=raw[i];
    doc.n=j;append(name,e->name);
    editable=root&&v->drive==SYSTEM&&pm_len(name)>4&&!compare(name+pm_len(name)-4,".TXT");
}
void note_resize(Box b) {
    note_box=b;
    columns=(b.w-40)/8;
    lines=(b.h-42)/15;
    layout(1);
}
static Menu *note_bar(void) {
    bar[3].x=note_box.w-58;
    return bar;
}
void note_start(int selected) {
    ui_reset();new_doc();after=0;backToFiles=selected;
    if(selected) load(app.disks+app.drive,app.order[app.selected],!app.depth);
    app.mode=NOTEPAD;note_resize(task_has(WIN16)?BOX(172,168,330,162):SCREEN);
}
static int directory(void) {
    Volume *v=app.disks+SYSTEM;
    return mount(v,SYSTEM)?list(v,0,dir):-1;
}
static void prompt(int action) {
    modal=action;selectField=1;input[0]=0;
    if(action==FIND) append(input,query);
    else if(action==SAVE&&editable) append(input,name);
    else if(action==OPEN) {
        int n=directory();topFile=files=0;
        if(n<0) {alert("Cannot read C:");return;}
        for(int i=0;i<n;i++) if(!dir[i].folder) visible[files++]=i;
    }
}
static void finish(int action) {
    after=modal=0;
    if(action==101) new_doc();
    if(action==102) prompt(OPEN);
    if(action==106) {
        if(backToFiles) {
            app.mode=FILES;
            if(app.drive==SYSTEM&&!app.depth) navigate(SYSTEM);
        } else task_close(NOTEPAD);
    }
}
static void save(int replaceOld) {
    if(!input[0]) {alert("Enter a file name.");return;}
    int dot=0;
    for(int i=0;input[i];i++) {
        input[i]=upper(input[i]);if(input[i]=='.') dot=1;
    }
    if(!dot&&pm_len(input)<=8) append(input+pm_len(input),".TXT");
    unsigned n=0;
    for(int i=0;i<doc.n;i++) {
        if(doc.text[i]=='\n') raw[n++]=13;
        raw[n++]=doc.text[i];
    }
    const char *err=save_text(app.disks+SYSTEM,input,raw,n,replaceOld);
    if(err) {
        if(!compare(err,"FILE EXISTS")) {modal=OVERWRITE;return;}
        alert(err);return;
    }
    append(name,input);editable=1;doc.dirty=canUndo=0;
    finish(after);
}
static void save_current(void) {
    if(!editable) prompt(SAVE);
    else {append(input,name);save(1);}
}
static void find_next(void) {
    int n=pm_len(query);modal=0;
    if(!n) {prompt(FIND);return;}
    for(int i=0;i<doc.n;i++) {
        int j=(doc.pos+i)%doc.n,k=0;
        while(k<n&&j+k<doc.n&&upper(doc.text[j+k])==upper(query[k])) k++;
        if(k==n) {doc.mark=j;doc.pos=j+n;return;}
    }
    alert("Cannot find the requested text.");
}
static void command(int c) {
    switch(c) {
    case 101:case 102:case 106:
        if(doc.dirty) {after=c;modal=PROMPT;} else finish(c);
        break;
    case 103:save_current();break;
    case 104:prompt(SAVE);break;
    case 201:if(canUndo) {snapshot(&doc,&previous);canUndo=0;}break;
    case 203:case 204:
        if(hi()>lo()) {
            int n=hi()-lo();
            for(int i=0;i<n;i++) clipboard[i]=doc.text[lo()+i];
            clipboard[n]=0;if(c==203) replace("");
        }break;
    case 205:replace(clipboard);break;
    case 206:if(lo()==hi()&&doc.pos<doc.n) doc.pos++;replace("");break;
    case 207:doc.mark=0;doc.pos=doc.n;break;
    case 209:wrap^=1;break;
    case 301:prompt(FIND);break;
    case 302:find_next();break;
    case 401:modal=HELPBOX;break;
    case 403:modal=NP_ABOUT;break;
    }
}
static void dialog_input(int k,int x,int y) {
    if(modal>=ALERT||k==27||inside(BOX(89,63,21,20),x,y)||inside(BOX(315,242,86,24),x,y)) {
        modal=after=0;return;
    }
    int yes=k==13||inside(BOX(110,242,86,24),x,y);
    if(modal==PROMPT||modal==OVERWRITE) {
        if(yes||upper(k)=='Y') {if(modal==PROMPT) save_current();else save(1);}
        else if(inside(BOX(212,242,86,24),x,y)||upper(k)=='N') {
            if(modal==PROMPT) finish(after);else prompt(SAVE);
        }
        return;
    }
    if(modal==OPEN&&(k==1||k==2||inside(BOX(375,141,24,90),x,y))) {
        if(k==1||(x>=0&&y<185)) {if(topFile) topFile--;}
        else if(topFile+6<files) topFile++;
        return;
    }
    if(modal==OPEN&&inside(BOX(112,141,263,90),x,y)) {
        int i=topFile+(y-141)/15;
        if(i<files) {append(input,dir[visible[i]].name);selectField=1;}
        return;
    }
    if(!yes) {
        if(selectField&&(k==8||(k>=32&&k<127))) input[0]=0;
        if(k) selectField=0;
        scratch(input,modal==FIND?32:12,k);return;
    }
    if(modal==SAVE) save(0);
    else if(modal==FIND) {append(query,input);find_next();}
    else {
        modal=0;int n=directory();
        for(int i=0;i<n;i++) if(!compare(input,dir[i].name)) {load(app.disks+SYSTEM,dir+i,1);return;}
        alert("File not found on C:\\");
    }
}
void note_event(int k,int x,int y) {
    if(modal) {dialog_input(k,x,y);layout(1);return;}
    int c=menus(note_bar(),note_box,k,x,y);
    if(x>=0) {x-=note_box.x;y-=note_box.y;}
    if(c<0) {
        if(k==27||inside(BOX(0,0,20,18),x,y)) c=106;
        if(k==(CTRL|'N')) c=101;
        if(k==(CTRL|'O')) c=102;
        if(k==(CTRL|'S')) c=103;
        if(k==(CTRL|'F')) c=301;
        if(k==(CTRL|'Z')) c=201;
        if(k==(CTRL|'X')) c=203;
        if(k==(CTRL|'C')) c=204;
        if(k==(CTRL|'V')) c=205;
        if(k==(CTRL|'A')) c=207;
        if(k==DELETE_KEY) c=206;
        if(k==19) c=302;
    }
    if(c>=0) command(c);
    else if(x>=note_box.w-19&&y>=38) {
        if(y<58&&scroll>0) scroll--;
        if(y>=note_box.h-35&&scroll+lines<rows) scroll++;
        layout(0);return;
    } else if(inside(BOX(2,39,note_box.w-22,note_box.h-41),x,y)) {
        int line=scroll+(y-39)/15;
        if(line>=rows) doc.pos=doc.n;
        else {int p=start[line]+left+(x-2)/8;doc.pos=p>end[line]?end[line]:p;}
        doc.mark=doc.pos;
    } else if((k&255)>=1&&(k&255)<=4) {
        int a=k&255;
        if(a==3&&doc.pos>0) doc.pos--;
        if(a==4&&doc.pos<doc.n) doc.pos++;
        if((a==1&&row>0)||(a==2&&row+1<rows)) {
            int line=row+(a==1?-1:1),col=doc.pos-start[row];
            doc.pos=start[line]+col;if(doc.pos>end[line]) doc.pos=end[line];
        }
        if(!(k&SHIFTED)) doc.mark=doc.pos;
    } else if(k==8) {
        if(doc.mark==doc.pos&&doc.pos) doc.mark--;
        replace("");
    } else if(k==13||k==9||(k>=32&&k<127)) {
        char s[]={k==13?10:k,0};replace(s);
    }
    layout(1);
}
static void draw_dialog(void) {
    if(!modal) return;
    if(modal>=ALERT) {
        message("Notepad",modal==ALERT?error:modal==NP_ABOUT?"Notepad   /   Win68K for Macintosh":"Save and open .TXT files in the root of C:.",README);return;
    }
    dialog(BOX(85,59,342,224),modal==OPEN?"Open":modal==SAVE?"Save As":modal==FIND?"Find":"Notepad");
    if(modal==PROMPT||modal==OVERWRITE) {
        center(256,137,modal==PROMPT?"Save changes before continuing?":"Replace the existing file?",INK,0);
        center(256,165,modal==PROMPT?(*name?name:"Untitled"):input,INK,1);
        button(212,242,86,"No",0);
    } else {
        ui_text(110,94,modal==FIND?"Find what:":"File name:     C:\\",INK,1);
        field(110,111,290,input,1);
        if(modal==OPEN) {
            ui_frame(BOX(110,139,290,94),WHITE);
            for(int i=0;i<6&&i+topFile<files;i++)
                ui_text(115,142+15*i,dir[visible[i+topFile]].name,INK,1);
            ui_rect(378,140,21,92,TEAL);
            for(int i=0;i<2;i++) {
                int y=139+i*74;
                ui_frame(BOX(378,y,22,20),WHITE);
                for(int j=0;j<5;j++) ui_rect(388-j,y+(i?12-j:7+j),2*j+1,1,INK);
            }
        } else if(modal==SAVE) ui_text(111,148,"Use a DOS name, for example NOTES.TXT.",INK,1);
    }
    button(110,242,86,modal==OPEN?"Open":modal==FIND?"Find Next":modal==SAVE?"Save":"Yes",1);
    button(315,242,86,"Cancel",0);
}
void note_paint(void) {
    char title[68]="Notepad - ";
    append(append(title+10,*name?name:"Untitled"),doc.dirty?" *":"");
    Box b=note_box;
    window(b,title,note_bar(),NOTEPAD);
    for(int i=scroll;i<scroll+lines&&i<rows;i++) {
        int y=b.y+39+15*(i-scroll);
        for(int j=start[i]+left;j<end[i]&&j<start[i]+left+columns;j++) {
            int x=b.x+6+(j-start[i]-left)*8,c=doc.text[j],sel=j>=lo()&&j<hi();
            if(sel) ui_rect(x,y,8,15,INK);
            if(c>=32) sprite(x,y,FIXED+33*(c-32)+1,2,0,8,15,sel?WHITE:INK);
        }
        if(app.mode==NOTEPAD&&row==i&&lo()==hi()&&!modal&&!popup) ui_rect(b.x+6+8*(doc.pos-start[i]-left),y,1,15,INK);
    }
    int right=b.x+b.w-19;
    ui_rect(right,b.y+37,17,b.h-39,TEAL);
    for(int i=0;i<2;i++) {
        int y=b.y+(i?b.h-18:37);ui_frame(BOX(right,y,18,17),WHITE);
        for(int j=0;j<5;j++) ui_rect(right+8-j,y+(i?10-j:5+j),2*j+1,1,INK);
    }
    ui_frame(BOX(right,b.y+54+(rows>lines?scroll*(b.h-89)/(rows-lines):0),18,17),WHITE);
    dropdown(bar,b,popup==2&&wrap?256:0);draw_dialog();
    volatile unsigned *t=(volatile unsigned *)SE30_TRACE;
    t[62]=(uintptr_t)doc.text;t[63]=doc.n;t[64]=doc.dirty;t[65]=hi()-lo();
}
