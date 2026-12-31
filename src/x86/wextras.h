/* Small task-local USER tables. Keep the handles disjoint from window
   handles and map pointers only while running a single gate. */
static unsigned menu_call(PC *p,unsigned api,unsigned a,unsigned bytes) {
    NE *n=&p->ne;
    unsigned h=word(p,a+bytes-2),flags=word(p,a);
    if(api==W_CREATEMENU||api==W_CREATEPOPUPMENU) {
        if(n->menu_count||n->menu_created) return 0;
        return n->menu_created=0x300;
    }
    if(api==W_SETMENU) {
        if(h!=WINDOW||(flags&&flags!=n->menu_created)) return 0;
        n->menu=flags;n->dirty=1;return 1;
    }
    if(api==W_GETMENUCHECKMARKDIMENSIONS) return pack(12,12);
    unsigned parent=h-0x300;
    if(!(n->menu_created||n->menu)||parent>n->menu_count||
       (parent&&!(n->item[parent-1].flags&16))) return api==W_GETMENUITEMCOUNT?65535:0;
    if(api==W_ISMENU) return 1;
    if(api==W_DESTROYMENU) {
        if(parent) return 0;
        n->menu=n->menu_created=n->menu_count=n->menu_open=0;n->dirty=1;return 1;
    }
    if(api==W_INSERTMENU||api==W_MODIFYMENU) {
        unsigned target=word(p,a+8),mode=word(p,a+6),i=0;
        if(parent||(mode&(4|16|256))) return 0;
        while(i<n->menu_count&&target!=((mode&1024)?i:n->item[i].id)) i++;
        if(i==n->menu_count&&(target!=65535||api==W_MODIFYMENU)) return 0;
        char label[32]={0};
        if(farval(p,a)&&string(p,a,label,32)<0) return 0;
        if(api==W_INSERTMENU) {
            if(n->menu_count==24) return 0;
            for(unsigned j=n->menu_count;j>i;j--) {
                n->item[j]=n->item[j-1];
                if(n->item[j].parent>i) n->item[j].parent++;
            }
            n->menu_count++;
        } else if(n->item[i].flags&16) return 0;
        n->item[i].flags=mode&~1024u;n->item[i].id=word(p,a+4);n->item[i].parent=0;
        for(unsigned j=0;j<32;j++) n->item[i].label[j]=label[j];
        n->dirty=1;return 1;
    }
    if(api==W_APPENDMENU) {
        if(n->menu_count>=24||word(p,a+6)&(4|16|256)) return 0;
        unsigned i=n->menu_count;
        n->item[i].flags=word(p,a+6);n->item[i].id=word(p,a+4);n->item[i].parent=parent;
        n->item[i].label[0]=0;
        if(farval(p,a)&&string(p,a,n->item[i].label,32)<0) return 0;
        n->menu_count++;n->dirty=1;return 1;
    }
    unsigned item=word(p,a+bytes-4),pos=0;
    if(api==W_GETSUBMENU||api==W_GETMENUITEMID) flags=1024;
    for(unsigned i=0;i<n->menu_count;i++) {
        if(n->item[i].parent!=parent) continue;
        unsigned index=pos++;
        if(api==W_GETMENUITEMCOUNT||item!=((flags&1024)?index:n->item[i].id)) continue;
        unsigned old=n->item[i].flags;
        switch(api) {
        case W_GETSUBMENU:return old&16?0x301+i:0;
        case W_GETMENUITEMID:return n->item[i].id;
        case W_GETMENUSTATE:return old;
        case W_CHECKMENUITEM:case W_ENABLEMENUITEM:{
            unsigned mask=api==W_CHECKMENUITEM?8:3;
            n->item[i].flags=(old&~mask)|(flags&mask);n->dirty=1;
            return old&mask;
        }
        case W_GETMENUSTRING:return copy_out(p,farval(p,a+4),n->item[i].label,word(p,a+2));
        case W_REMOVEMENU:case W_DELETEMENU:
            if(old&16) return 0;
            n->menu_count--;
            for(unsigned j=i;j<n->menu_count;j++) {
                n->item[j]=n->item[j+1];
                if(n->item[j].parent>i+1) n->item[j].parent--;
            }
            n->dirty=1;return 1;
        }
    }
    if(api==W_GETMENUITEMCOUNT) return pos;
    return api==W_GETMENUSTATE||api==W_GETMENUITEMID||api==W_ENABLEMENUITEM||api==W_CHECKMENUITEM?65535:0;
}
static unsigned clipboard_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned h=word(p,a);
    if(api==W_OPENCLIPBOARD) {
        if(n->opened||(h&&!valid_window(n,h))) return 0;
        n->opened=1;n->opener=h;return 1;
    }
    if(api==W_CLOSECLIPBOARD) {
        h=n->opened;n->opened=n->opener=0;return h;
    }
    if(api==W_GETOPENCLIPBOARDWINDOW) return n->opener;
    if(api==W_GETCLIPBOARDOWNER) return n->clip_owner;
    if(api==W_COUNTCLIPBOARDFORMATS) return !!n->format;
    if(api==W_ISCLIPBOARDFORMATAVAILABLE) return h&&h==n->format;
    if(!n->opened) return 0;
    if(api==W_EMPTYCLIPBOARD) {
        n->format=n->clip_handle=0;n->clip_owner=n->opener;return 1;
    }
    if(api==W_SETCLIPBOARDDATA) {
        unsigned type=word(p,a+2);
        if(!type||!h||(!ne_map(p,h,0,1,0)&&obj_type(n,h)!=BITMAP)) return 0;
        n->format=type;n->clip_handle=h;return h;
    }
    if(api==W_GETCLIPBOARDDATA) return h==n->format?n->clip_handle:0;
    return !h?n->format:0;
}
static unsigned controls(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned id=word(p,a+(api==W_GETDLGITEMINT?6:api==W_SENDDLGITEMMESSAGE?8:4));
    unsigned child=control_id(n,id);
    if(!child) return 0;
    char *text=window_text(n,child);
    if(api==W_SETDLGITEMINT) {
        unsigned v=word(p,a+2),j=0;
        int neg=word(p,a)&&(int16_t)v<0;
        if(neg) v=65536-v;
        char digits[6];
        do {digits[j++]='0'+v%10;v/=10;} while(v);
        if(neg) *text++='-';
        while(j) *text++=digits[--j];
        *text=0;n->dirty=1;return 1;
    }
    if(api==W_GETDLGITEMINT) {
        int sign=word(p,a),neg=sign&&*text=='-';
        if(neg) text++;
        int ok=*text>='0'&&*text<='9';
        unsigned x=0;
        while(*text>='0'&&*text<='9'&&x<65536) x=x*10+(*text++-'0');
        if(x>(sign?32767u+neg:65535u)) ok=0;
        if(farval(p,a+2)) {
            unsigned b=ptr(p,a+2,2,1);
            if(b) putw16(p,b,ok);
        }
        return ok?(uint16_t)(neg?-x:x):0;
    }
    switch(word(p,a+6)) {
    case 12:n->dirty=1;return string(p,a,text,32)>=0;
    case 13:return copy_out(p,farval(p,a),text,word(p,a+4));
    case 14:{unsigned i=0;while(text[i]) i++;return i;}
    case 0x400:return n->control[child-BUTTON].checked;
    case 0x401:n->control[child-BUTTON].checked=word(p,a+4);n->dirty=1;return 0;
    default:return 0;
    }
}
static unsigned user_extra(PC *p,unsigned api,unsigned a,unsigned bytes) {
    NE *n=&p->ne;
    unsigned h=bytes?word(p,a):0,id=bytes?word(p,a+bytes-2):0;
    unsigned v=0;
    switch(api) {
    case W_GETNEXTDLGGROUPITEM:case W_GETNEXTDLGTABITEM:
        if(!n->children) return 0;
        v=word(p,a+2);
        for(unsigned j=0;j<n->children;j++) {
            v=h?(v<=BUTTON?BUTTON+n->children-1:v-1):(v<BUTTON||v+1>=BUTTON+n->children?BUTTON:v+1);
            if(valid_window(n,v)&&!n->control[v-BUTTON].hidden&&!(n->disabled>>v&1)) return v;
        }
        return 0;
    case W_GETDIALOGBASEUNITS:return pack(8,16);
    case W_GETWINDOWTASK:return valid_window(n,h)?n->task:0;
    case W_GETTOPWINDOW:return !h?WINDOW:h==WINDOW&&n->children?BUTTON:0;
    case W_GETWINDOW:case W_GETNEXTWINDOW:
        if(!valid_window(n,id)) return 0;
        if(h==5) return id==WINDOW&&n->children?BUTTON:0;
        if(id==WINDOW) return h<2?WINDOW:0;
        if(!h) return BUTTON;
        if(h==1) return BUTTON+n->children-1;
        if(h==2&&id+1<BUTTON+n->children) return id+1;
        if(h==3&&id>BUTTON) return id-1;
        return 0;
    case W_WINDOWFROMPOINT:case W_CHILDWINDOWFROMPOINT:{
        int x=(int16_t)h,y=(int16_t)word(p,a+2);
        if(api==W_CHILDWINDOWFROMPOINT) {x+=n->window.x+4;y+=n->window.y+20+(n->menu?16:0);}
        for(unsigned i=n->children;i;i--) if(visible(ne_control(n,i-1),x,y)) return BUTTON+i-1;
        return visible(n->window,x,y)?WINDOW:0;
    }
    case W_FINDWINDOW:{
        char name[64];
        if(!n->window.w) return 0;
        if(farval(p,a)&&(string(p,a,name,64)<0||compare(name,n->title))) return 0;
        if(farval(p,a+4)&&(string(p,a+4,name,64)<0||compare(name,n->class_name))) return 0;
        return WINDOW;
    }
    case W_MAPWINDOWPOINTS:{
        int dx=0,dy=0;
        for(int i=0;i<2;i++) {
            unsigned w=word(p,a+8-i*2);
            if(!w||w==0x100) continue;
            if(!valid_window(n,w)) return 0;
            Box b=w==WINDOW?n->window:ne_control(n,w-BUTTON);
            if(w==WINDOW) {b.x+=4;b.y+=20+(n->menu?16:0);}
            dx+=i?-b.x:b.x;dy+=i?-b.y:b.y;
        }
        v=ptr(p,a+2,h*4,1);if(!v) return 0;
        for(unsigned i=0;i<h;i++,v+=4) {putw16(p,v,word(p,v)+dx);putw16(p,v+2,word(p,v+2)+dy);}
        return pack(dx,dy);
    }
    case W_ADJUSTWINDOWRECT:case W_ADJUSTWINDOWRECTEX:{
        unsigned b=a+bytes-4;
        WRect r=read_rect(p,b);
        r.x-=4;r.r+=4;r.y-=20+(word(p,b-6)?16:0);r.b+=4;
        return write_rect(p,b,r);
    }
    case W_CREATECARET:
        if(!valid_window(n,id)) return 0;
        n->caret=id;n->caret_shown=0;n->cw=word(p,a+2);n->ch=h;return 1;
    case W_DESTROYCARET:n->caret=n->caret_shown=0;n->dirty=1;return 1;
    case W_SETCARETPOS:n->cx=word(p,a+2);n->cy=h;n->dirty=1;return 1;
    case W_GETCARETPOS:
        v=ptr(p,a,4,1);if(v) {putw16(p,v,n->cx);putw16(p,v+2,n->cy);}return !!v;
    case W_HIDECARET:case W_SHOWCARET:
        if(!n->caret||(h&&h!=n->caret)) return 0;
        n->caret_shown=api==W_SHOWCARET;n->dirty=1;return 1;
    case W_SETCARETBLINKTIME:n->blink=h;return 1;
    case W_GETCARETBLINKTIME:return n->blink?n->blink:500;
    case W_CLIPCURSOR:{
        WRect r={0,0,512,342};
        if(farval(p,a)) r=overlap(r,read_rect(p,a));
        if(empty(r)) return 0;
        n->cursor_box=(Box){r.x,r.y,r.r-r.x,r.b-r.y};return 1;
    }
    case W_GETCLIPCURSOR:{
        Box b=n->cursor_box;
        return write_rect(p,a,b.w?(WRect){b.x,b.y,b.x+b.w,b.y+b.h}:(WRect){0,0,512,342});
    }
    case W_SWAPMOUSEBUTTON:v=n->swapped;n->swapped=!!h;return v;
    case W_GETKEYSTATE:case W_GETASYNCKEYSTATE:
        return h<256?(n->keys[h]&128)*256+(n->keys[h]&1):0;
    case W_GETKEYBOARDSTATE:case W_SETKEYBOARDSTATE:
        v=ptr(p,a,256,api==W_GETKEYBOARDSTATE);
        if(v) for(int i=0;i<256;i++) {
            if(api==W_GETKEYBOARDSTATE) p->ram[v+i]=n->keys[i];else n->keys[i]=p->ram[v+i];
        }
        return !!v;
    default:fault(p,BAD_API,ne_imports[api].ordinal);return 0;
    }
}
