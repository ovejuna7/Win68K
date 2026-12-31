#include "ui.h"
char clipboard[16385];
int popup,modal;
static int line;
void ui_reset(void) { popup=modal=line=0; }
int inside(Box b,int x,int y) { return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h; }
char *append(char *p,const char *s) {
    while(*s) *p++=*s++;
    *p=0;return p;
}
int ui_key(int c,int mods) {
    if(mods&4) return ALT|c;
    if((mods&8||mods&0x80)&&c>='A'&&c<='Z') return CTRL|c;
    if(mods&3) {
        if(c>=1&&c<=4) return SHIFTED|c;
        const char *a="1234567890-=[]\\:',./";
        const char *b="!@#$%^&*()_+{}|:\"<>?";
        for(int i=0;a[i];i++) if(c==a[i]) return b[i];
    } else if(app.mode==NOTEPAD) {
        if(c>='A'&&c<='Z') return c+32;
        if(c==':') return ';';
    }
    return c;
}
void sprite(int x,int y,int off,int stride,int bit,int w,int h,int ink) {
    for(int j=0;j<h;j++) {
        const uint8_t *p=desk_art+off+j*stride;
        for(int i=0;i<w;i++) if(p[(bit+i)/8]&(128>>((bit+i)&7))) ui_dot(x+i,y+j,ink);
    }
}
void center(int x,int y,const char *s,int c,int small) {
    ui_text(x-ui_width(s,small)/2,y,s,c,small);
}
static int count(const Menu *m) { int i=0;while(m->lines[i]) i++;return i; }
static int origin(const Menu *m,Box b) {
    int x=b.x+m->x;
    return x+m->w>511?511-m->w:x;
}
void window(Box b,const char *title,const Menu *m,int mode) {
    ui_frame(b,WHITE);
    if(task_has(mode)) ui_app_title(b,title,app.mode==mode,mode==NOTEPAD);
    else ui_title(b,title,0);
    ui_rect(b.x+1,b.y+36,b.w-2,1,INK);
    for(int i=0;m[i].name;i++) {
        int x=b.x+m[i].x,active=popup==i+1,w=ui_width(m[i].name,0);
        if(active) ui_rect(x,b.y+18,w+16,18,INK);
        ui_text(x+8,b.y+19,m[i].name,active?WHITE:INK,0);
        char first[]={m[i].name[0],0};
        ui_rect(x+8,b.y+33,ui_width(first,0),1,active?WHITE:INK);
    }
}
void dropdown(const Menu *m,Box b,int checked) {
    if(!popup) return;
    m+=popup-1;
    int x=origin(m,b),n=count(m),y=b.y+36;
    ui_rect(x+3,y+3,m->w,n*18+4,INK);
    ui_frame(BOX(x,y,m->w,n*18+4),WHITE);
    for(int i=0;i<n;i++) {
        int yy=y+2+18*i,c=i==line?WHITE:INK;
        const char *s=m->lines[i];
        if(!*s) {ui_rect(x+3,yy+8,m->w-6,1,INK);continue;}
        if(i==line) ui_rect(x+1,yy,m->w-2,18,INK);
        if(checked&(1<<i)) {
            for(int j=0;j<4;j++) ui_rect(x+4+j,yy+9+j,1,2,c);
            for(int j=0;j<8;j++) ui_rect(x+7+j,yy+12-j,1,2,c);
        }
        char title[40];int k=0;
        while(*s&&*s!='\t'&&k<39) title[k++]=*s++;
        title[k]=0;
        ui_text(x+20,yy+1,title,c,0);
        if(*s=='\t') {s++;ui_text(x+m->w-8-ui_width(s,0),yy+1,s,c,0);}
    }
}
/* -1 means the caller should handle the input. Positive commands encode
   the one-based menu and row as menu*100+row. */
int menus(const Menu *m,Box b,int key,int x,int y) {
    int n=0;
    while(m[n].name) {
        int left=b.x+m[n].x;
        if((key==(ALT|m[n].name[0]))||inside(BOX(left,b.y+18,16+ui_width(m[n].name,0),18),x,y)) {
            popup=popup==n+1?0:n+1;line=0;return 0;
        }
        n++;
    }
    if(!popup) return -1;
    const Menu *item=m+popup-1;
    int rows=count(item);
    if(key==LEFT_KEY||key==RIGHT_KEY) {
        popup=(popup-1+n+(key==LEFT_KEY?-1:1))%n+1;line=0;return 0;
    }
    if(key==K_DOWN||key==K_UP) {
        do line=(line+rows+(key==K_DOWN?1:-1))%rows;while(!item->lines[line][0]);
        return 0;
    }
    int menu=popup;popup=0;
    if(x>=0) {
        if(!inside(BOX(origin(item,b),b.y+38,item->w,18*rows),x,y)) return 0;
        line=(y-b.y-38)/18;
    } else if(key!=K_RETURN) {
        if(key==K_ESC) return 0;
        for(line=0;line<rows;line++) if(upper(item->lines[line][0])==upper(key)) break;
        if(line==rows) return 0;
    }
    return item->lines[line][0]?menu*100+line+1:0;
}
void dialog(Box b,const char *title) {
    ui_rect(b.x+3,b.y+3,b.w,b.h,INK);ui_frame(b,WHITE);
    b.x+=3;b.y+=3;b.w-=6;b.h-=6;
    ui_frame(b,WHITE);ui_title(b,title,0);
}
void button(int x,int y,int w,const char *s,int def) {
    if(def) ui_frame(BOX(x-1,y-1,w+2,25),WHITE);
    ui_frame(BOX(x,y,w,23),WHITE);
    ui_rect(x+w-2,y+2,1,20,INK);ui_rect(x+2,y+21,w-3,1,INK);
    center(x+w/2,y+3,s,INK,0);
}
void field(int x,int y,int w,const char *s,int edit) {
    ui_frame(BOX(x,y,w,21),WHITE);
    while(*s&&ui_width(s,1)>w-9) s++;
    ui_text(x+4,y+4,s,INK,1);
    if(edit) ui_rect(x+4+ui_width(s,1),y+3,1,15,INK);
}
void scratch(char *s,int cap,int k) {
    int n=pm_len(s);
    if(k==8&&n) s[n-1]=0;
    else if(k>=32&&k<127&&n<cap) {s[n]=k;s[n+1]=0;}
}
void message(const char *title,const char *s,int id) {
    dialog(BOX(70,98,372,142),title);
    ui_icon(89,140,id);ui_text(135,148,s,INK,1);
    button(218,194,76,"OK",1);
}
