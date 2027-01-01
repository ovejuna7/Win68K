#include "../core/se30_layout.h"
/* Native SE/30 layout for the first WinFile port. No Win32 dependencies. */
#include "ui.h"
#include "guest.h"
Browser app;
static const char *const media[]={"FLOPPY","EXCHANGE","WIN68K","MACINTOSH"};
static const char *const info[]={"FAT12   READ ONLY","FAT12   WRITABLE","FAT16   WRITABLE","HFS   READ ONLY"};
static const char *const sortname[]={"Name","Size","Type"};
static char preview[18][79];
static const char *drive_info(void) {
    if(app.drive==FLOPPY) {
        if(!app.disks[FLOPPY].format) return "Disk not ready";
        if(app.disks[FLOPPY].format==16) return "FAT16   READ ONLY";
    }
    return info[app.drive];
}

void decimal(char *p,unsigned n) {
    char digits[10]; int j=0;
    do { digits[j++]='0'+n%10; n/=10; } while(n);
    while(j) *p++=digits[--j];
    *p=0;
}
static void refresh(void) {
    app.selected=app.first=0;
    app.count=list(app.disks+app.drive,app.depth?app.path[app.depth-1].id:0,app.items);
    if(app.count<0) {
        app.count=0;
        app.status=app.drive==FLOPPY&&!app.disks[FLOPPY].format?
            "Insert Win68K or DOS disk, click A:":"DRIVE NOT READY OR DIRECTORY ERROR";
        return;
    }
    SortDirList(app.items,app.count,app.order,app.sort);
    app.status=drive_info();
}
void navigate(int drive) {
    app.drive=drive; app.depth=0;
    mount(app.disks+drive,drive);
    refresh();
}
void enter_dir(const Entry *e) {
    if(!e) { if(app.depth) app.depth--; }
    else if(app.depth==MAX_DEPTH) { app.status="PATH TOO DEEP"; return; }
    else { app.path[app.depth]=*e; app.depth++; }
    refresh();
}
void start_files(void) {
    for(int i=0;i<4;i++) app.disks[i].drive=i;
    app.mode=FILES;
    navigate(SYSTEM);
}
const char *send_file(const Entry *e,int drive,const char *name) {
    if(drive!=SYSTEM&&drive!=EXCHANGE) return "READ ONLY";
    const char *result=copy_file(app.disks+app.drive,e,app.disks+drive,name);
    if(drive==app.drive) refresh();
    return result;
}
static void open_item(void) {
    if(!app.count) return;
    Entry *e=app.order[app.selected];
    if(e->folder) { enter_dir(e); return; }
    if(executable(e->name)) { guest_start(e->name,""); return; }
    File f;
    if(!open_file(&f,app.disks+app.drive,e,0)) return;
    uint8_t data[1536];
    int n=read_file(&f,data,sizeof data);
    close_file(&f);
    if(n<0) { app.status="READ ERROR"; return; }
    for(int i=0;i<18;i++) preview[i][0]=0;
    int row=0,col=0;
    for(int i=0;i<n&&row<18;i++) {
        int c=data[i];
        if(c==10&&i&&data[i-1]==13) continue;
        if(c==10||c==13) { row++; col=0; continue; }
        preview[row][col++]=(c>=32&&c<127)?c:'.';
        preview[row][col]=0;
        if(col==62) { row++; col=0; }
    }
    app.mode=VIEW;
}
void readme(void) {
    navigate(SYSTEM);
    app.mode=FILES;
    for(int i=0;i<app.count;i++) if(!compare(app.order[i]->name,"README.TXT")) {
        app.selected=i; open_item(); return;
    }
}
static void sort(int by) {
    Entry *selected=app.count?app.order[app.selected]:0;
    app.sort=by;
    SortDirList(app.items,app.count,app.order,by);
    for(int i=0;i<app.count;i++) if(app.order[i]==selected) app.selected=i;
}
static int subdir(int index) {
    for(int i=0;i<app.count;i++) if(app.order[i]->folder && !index--) return i;
    return -1;
}
static void copy_selected(void) {
    if(!app.count) return;
    Entry *e=app.order[app.selected];
    app.status=send_file(e,app.drive==SYSTEM?EXCHANGE:SYSTEM,e->name);
}
static void speed(int slower) {
    if(slower) app.sensitivity=app.sensitivity>SPEED_MIN+10?app.sensitivity-10:SPEED_MIN;
    else app.sensitivity=app.sensitivity<SPEED_MAX-10?app.sensitivity+10:SPEED_MAX;
}
static int layout,compact,collapsed,nostatus;
static unsigned lastTick;
static int lastItem=-1;
static char target[16];
static const char *notice;
static const char *const file[]={"Open\tEnter","Open in Notepad","Copy...\tF8","Properties...","Run...","","Exit",0};
static const char *const disk[]={"Select Drive...","", "A:  Floppy","B:  Exchange","C:  Win68K","D:  Macintosh","","Eject Floppy",0};
static const char *const tree[]={"Expand One Level\t+","Collapse Branch\t-","Up One Level\tBackspace",0};
static const char *const view[]={"Tree and Directory","Tree Only","Directory Only","","Name","All File Details","","Sort by Name","Sort by Type","Sort by Size",0};
static const char *const options[]={"Status Bar","Mouse...",0};
static const char *const windows[]={"Refresh","MS-DOS Prompt","Program Manager",0};
static const char *const help[]={"Contents","","About File Manager...",0};
static const Menu bar[]={{"File",2,193,file},{"Disk",47,165,disk},{"Tree",96,236,tree},
    {"View",149,178,view},{"Options",206,148,options},{"Window",286,186,windows},{"Help",454,199,help},{0}};
enum { PROP=1,COPY_TO,RUN_APP,MOUSE_SPEED,NOTICE,DRIVES };
static void say(const char *s) { modal=NOTICE;notice=s; }
static void copy_dialog(void) {
    if(!app.count||app.order[app.selected]->folder) {say("Select a file first.");return;}
    target[0]=app.drive==SYSTEM?'B':'C';target[1]=':';target[2]='\\';target[3]=0;
    modal=COPY_TO;
}
static void command(int cmd) {
    switch(cmd) {
    case 101:open_item();break;
    case 102:if(task_has(NOTEPAD)) say("Close the open Notepad document first.");
        else if(app.count&&!app.order[app.selected]->folder) note_start(1);
        else say("Select a text file.");
        break;
    case 103:copy_dialog();break;
    case 104:if(app.count) modal=PROP;break;
    case 105:target[0]=0;modal=RUN_APP;break;
    case 107:case 603:pm_return();break;
    case 201:modal=DRIVES;break;
    case 203:case 204:case 205:case 206:navigate(cmd-203);break;
    case 208:
        if(eject_floppy()) say("Could not eject the floppy.");
        else {
            if(app.drive==FLOPPY) navigate(SYSTEM);
            app.status="Floppy ejected";
        }
        break;
    case 301:collapsed=0;break;
    case 302:collapsed=1;break;
    case 303:enter_dir(0);break;
    case 401:case 402:case 403:layout=cmd-401;break;
    case 405:case 406:compact=cmd==405;break;
    case 408:sort(IDD_NAME);break;
    case 409:sort(IDD_TYPE);break;
    case 410:sort(IDD_SIZE);break;
    case 501:nostatus^=1;break;
    case 502:pm.originalSpeed=app.sensitivity;modal=MOUSE_SPEED;break;
    case 601:
        if(app.drive==FLOPPY) navigate(FLOPPY);
        else refresh();
        break;
    case 602:console_start();break;
    case 701:say("1-4 drives, C copy, S sort, D prompt, F Counter.");break;
    case 703:say("File Manager   /   Win68K for Macintosh");break;
    }
}
static void dialog_input(int k,int x,int y) {
    if(k==K_ESC||inside(BOX(78,92,25,22),x,y)||inside(BOX(268,215,80,25),x,y)) {
        if(modal==MOUSE_SPEED) app.sensitivity=pm.originalSpeed;
        modal=0;return;
    }
    if(modal==NOTICE) {modal=0;return;}
    if(modal==DRIVES) {
        int choice=k>='1'&&k<='4'?k-'1':inside(BOX(98,135,316,41),x,y)?(x-98)/79:-1;
        if(choice>=0) {navigate(choice);modal=0;}
        else if(k==13) modal=0;
        return;
    }
    if(modal==MOUSE_SPEED) {
        if(inside(BOX(143,146,56,23),x,y)||k=='-') {speed(1);return;}
        if(inside(BOX(313,146,56,23),x,y)||k=='='||k=='+') {speed(0);return;}
    }
    if(k!=13&&!inside(BOX(166,215,80,25),x,y)) {
        if(modal==COPY_TO||modal==RUN_APP) scratch(target,15,k);
        return;
    }
    int action=modal;modal=0;
    if(action==MOUSE_SPEED) {
        pm_save();
        if(pm.ioerror) say("Unable to save the mouse speed.");
    } else if(action==COPY_TO) {
        int drive=upper(target[0])-'A';
        if((drive!=SYSTEM&&drive!=EXCHANGE)||target[1]!=':') {say("Use B:\\ or C:\\ and an optional 8.3 name.");return;}
        char *name=target+2;if(*name=='\\') name++;
        Entry *e=app.order[app.selected];
        app.status=send_file(e,drive,*name?name:e->name);
        if(compare(app.status,"COPIED")&&compare(app.status,"COPIED WITH APPLEDOUBLE")) say(app.status);
    } else if(action==RUN_APP) {
        int prog=pm_program(target);
        if(prog==COMMAND) console_start();
        else if(prog==WIN16_APP||prog==CALC_APP||prog==NOTE_APP) {
            int mode=prog==WIN16_APP?WIN16:prog==CALC_APP?CALCULATOR:NOTEPAD;
            if(!task_show(mode,target)) say("Cannot load Windows application.");
        }
        else if(prog==WINFILE) refresh();
        else say("Use CLICK, CALC, NOTEPAD, COMMAND or WINFILE.");
    }
}
static int rows(void) {return nostatus?15:14;}
static int split(void) {return layout==1?510:layout==2?2:167;}
static void browser_input(int k,int x,int y) {
    if(modal) {dialog_input(k,x,y);return;}
    int cmd=menus(bar,SCREEN,k,x,y);
    if(cmd>=0) {lastItem=-1;command(cmd);return;}
    int was=lastItem;lastItem=-1;
    if(k==K_ESC||inside(BOX(0,0,20,18),x,y)) {pm_return();return;}
    if(k==K_RETURN) open_item();
    else if(k==K_BACK) enter_dir(0);
    else if(k==K_UP&&app.selected>0) app.selected--;
    else if(k==K_DOWN&&app.selected+1<app.count) app.selected++;
    else if(k=='S') sort((app.sort+1)%SORT_COUNT);
    else if(k=='D') console_start();
    else if(k=='F') app.mode=DESKTOP;
    else if(k=='C') copy_selected();
    else if(k==F8_KEY) copy_dialog();
    else if(k>='1'&&k<='4') navigate(k-'1');
    else if(k=='-'||k=='=') speed(k=='-');
    else if(inside(BOX(4,58,220,25),x,y)) {navigate((x-4)/55);collapsed=0;}
    else if(inside(BOX(2,85,508,rows()*16),x,y)) {
        int i=(y-85)/16;
        if(x<split()) {
            if(i<=app.depth) {app.depth=i;refresh();collapsed=0;}
            else if(!collapsed) {
                int j=subdir(i-app.depth-1);
                if(j>=0) enter_dir(app.order[j]);
            }
        } else if(x>=493) {
            if(i==0&&app.first>0) app.selected=--app.first;
            if(i==rows()-1&&app.first+rows()<app.count) app.selected=app.first++ + rows();
        } else if(i+app.first<app.count) {
            app.selected=app.first+i;
            unsigned tick=rom_ticks();
            if(was==app.selected&&tick-lastTick<=35) open_item();
            else {lastItem=app.selected;lastTick=tick;}
        }
    }
    if(app.selected<app.first) app.first=app.selected;
    if(app.selected>=app.first+rows()) app.first=app.selected-rows()+1;
}
Box files_event(int key,int x,int y) {
    app.actions++;
    if(app.mode==DOS) {
        if(x>=0) {if(y<19) console_key(K_ESC);}
        else console_key(key);
        if(app.mode==DOS&&key!=K_RETURN) return console_line();
    } else if(app.mode==VIEW) app.mode=FILES;
    else if(app.mode==CALCULATOR) calc_event(key,x,y);
    else if(app.mode==NOTEPAD) note_event(key,x,y);
    else browser_input(key,x,y);
    return SCREEN;
}
static void number(int right,int y,unsigned n,int c) {
    char buf[12];decimal(buf,n);
    ui_text(right-ui_width(buf,1),y,buf,c,1);
}
static void glyph(int x,int y,int id,int ink) {
    sprite(x,y,0,26,id*16,16,16,ink);
}
static void drive(int i,int x,int y,int w) {
    int active=i==app.drive;
    if(active) ui_frame(BOX(x,y,w,21),WHITE);
    sprite(x+3,y+4,32*26,26,i<2?27:54,27,14,INK);
    char letter[]="a:";letter[0]+=i;
    ui_text(x+33,y+4,letter,INK,1);
}
static void draw_tree(void) {
    ui_clip(BOX(4,85,split()-6,rows()*16));
    for(int i=0;i<rows();i++) {
        int level=i>app.depth?app.depth+1:i,x=7+level*14,y=85+16*i;
        const char *s="\\";
        if(i&&i<=app.depth) s=app.path[i-1].name;
        if(i>app.depth) {
            int j=subdir(i-app.depth-1);
            if(j<0||collapsed) break;
            s=app.order[j]->name;
        }
        if(level) {
            ui_rect(x-7,i>app.depth+1?y-8:y,1,i>app.depth+1?17:9,INK);
            ui_rect(x-7,y+8,8,1,INK);
        }
        glyph(x,y,i>app.depth?5:i==app.depth&&collapsed?8:7,INK);
        int active=i==app.depth;
        if(active) ui_rect(x+17,y,ui_width(s,1)+6,16,INK);
        ui_text(x+20,y+1,s,active?WHITE:INK,1);
    }
    ui_clip(SCREEN);
}
static void draw_list(void) {
    int x=split()+4;
    for(int j=0;j<rows()&&j+app.first<app.count;j++) {
        int i=j+app.first,y=85+j*16,c=i==app.selected?WHITE:INK;
        Entry *e=app.order[i];
        int id=e->folder?5:(pm_len(e->name)>4&&!compare(e->name+pm_len(e->name)-4,".68K")?0:1);
        glyph(x,y,id,INK);
        ui_clip(BOX(x,y,(compact?490:319)-x,16));
        if(i==app.selected) ui_rect(x+17,y,ui_width(e->name,1)+5,16,INK);
        ui_text(x+19,y+1,e->name,c,1);
        ui_clip(SCREEN);
        if(!compact) {
            if(e->folder) ui_text(327,y+1,"<DIR>",INK,1);
            else number(364,y+1,e->size,INK);
            if(e->resource) {number(431,y+1,e->resource,INK);ui_text(437,y+1,"rsrc",INK,1);}
            else if(e->date) {
                char date[]="00/00/00  00:00";
                int parts[]={e->date>>5&15,e->date&31,(1980+(e->date>>9))%100,e->time>>11,e->time>>5&63};
                for(int k=0;k<5;k++) {
                    int pos=3*k+(k>=3);
                    date[pos]+=(parts[k]/10);date[pos+1]+=parts[k]%10;
                }
                ui_text(382,y+1,date,INK,1);
            }
        }
    }
    int bottom=85+16*rows();
    ui_rect(491,84,1,bottom-84,INK);
    for(int i=0;i<2;i++) {
        int y=i?bottom-16:85;
        ui_frame(BOX(492,y,17,16),WHITE);
        for(int j=0;j<5;j++) ui_rect(500-j,y+(i?10-j:5+j),2*j+1,1,INK);
    }
    ui_rect(492,101,17,bottom-117,TEAL);
    int offset=app.count>rows()?app.first*(bottom-133)/(app.count-rows()):0;
    ui_frame(BOX(492,101+offset,17,16),WHITE);
}
static void draw_dialog(void) {
    if(!modal) return;
    if(modal==NOTICE) {message("File Manager",notice,WINFILE);return;}
    const char *title[]={"","Properties","Copy","Run","Mouse","Select Drive"};
    dialog(BOX(74,88,364,167),title[modal]);
    if(modal==PROP) {
        Entry *e=app.order[app.selected];
        glyph(96,121,e->folder?5:1,INK);ui_text(119,120,e->name,INK,0);
        ui_text(96,147,"Data bytes",INK,1);number(236,147,e->size,INK);
        ui_text(96,165,"Resource bytes",INK,1);number(236,165,e->resource,INK);
        ui_text(96,185,drive_info(),INK,1);
    } else if(modal==DRIVES) {
        for(int i=0;i<4;i++) drive(i,98+i*79,141,56);
    } else if(modal==MOUSE_SPEED) {
        center(256,121,"Mouse speed",INK,0);
        button(143,146,56,"-",0);button(313,146,56,"+",0);
        number(260,150,app.sensitivity,INK);ui_text(261,150,"%",INK,1);
    } else {
        if(modal==COPY_TO) {
            ui_text(95,122,"From:",INK,1);ui_text(157,122,app.order[app.selected]->name,INK,1);
        }
        ui_text(95,151,modal==COPY_TO?"To:":"Run:",INK,1);field(153,147,259,target,1);
        ui_text(95,180,modal==COPY_TO?"Use B:\\ or C:\\ and an optional file name.":"Enter the program name.",INK,1);
    }
    button(166,215,80,"OK",1);button(268,215,80,"Cancel",0);
}
static void paint_browser(void) {
    window(SCREEN,"File Manager",bar,FILES);
    char path[280]="A:\\";path[0]+=app.drive;
    char *p=path+3;
    for(int i=0;i<app.depth;i++) {p=append(p,app.path[i].name);p=append(p,"\\");}
    append(p,"*.*");
    ui_frame(BOX(2,38,508,nostatus?302:276),WHITE);
    ui_title(BOX(2,38,508,276),path,0);
    for(int i=0;i<4;i++) drive(i,4+i*55,59,52);
    static const char *const ram_labels[]={"Floppy","RAM exchange","RAM system","RAM sample"};
    const char *name=ram_mode()?ram_labels[app.drive]:media[app.drive];
    if(app.drive==FLOPPY && app.disks[FLOPPY].format==16) name="Boot floppy";
    ui_text(242,63,name,INK,1);
    ui_text(344,63,drive_info(),INK,1);
    ui_rect(2,83,508,1,INK);
    if(layout!=2) draw_tree();
    if(layout!=1) draw_list();
    if(!layout) ui_frame(BOX(166,83,5,16*rows()+2),WHITE);
    if(!nostatus) {
        ui_frame(BOX(2,317,509,23),WHITE);
        char n[16];decimal(n,app.count);append(n+pm_len(n)," items");
        ui_text(9,322,n,INK,1);ui_rect(90,317,1,23,INK);
        ui_text(98,322,app.status,INK,1);
        ui_rect(372,317,1,23,INK);ui_text(381,322,"Sort by",INK,1);
        ui_text(430,322,sortname[app.sort],INK,1);
    }
    int mark=popup==4?((1<<layout)|(1<<(compact?4:5))|(1<<(app.sort==0?7:app.sort==1?9:8))):
             popup==5?!nostatus:popup==2?1<<(app.drive+2):0;
    dropdown(bar,SCREEN,mark);draw_dialog();
}
void paint_files(Surface *s,Box dirty) {
    if(app.mode==DOS) {console_paint(s,dirty);return;}
    ui_bind(s);
    if(app.mode==CALCULATOR) calc_paint();
    else if(app.mode==NOTEPAD) note_paint();
    else if(app.mode==VIEW) {
        ui_frame(SCREEN,WHITE);ui_title(SCREEN,app.order[app.selected]->name,0);
        for(int i=0;i<18;i++) {
            for(int j=0;preview[i][j]&&j<62;j++) sprite(8+8*j,26+15*i,FIXED+33*(preview[i][j]-32)+1,2,0,8,15,INK);
        }
        ui_rect(1,309,510,1,INK);ui_text(12,317,"First page. Press any key or click to return.",INK,1);
    } else paint_browser();
    volatile unsigned *state=(volatile unsigned *)SE30_TRACE;
    state[60]=popup;state[61]=modal;
}
