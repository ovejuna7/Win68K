/* Small task-local USER tables. Keep the handles disjoint from window
   handles and map pointers only while running a single gate. */
/* US keyboard, set 1 scan codes. Keep extended prefixes out of the
   legacy MapVirtualKey return value. */
static unsigned virtual_key(unsigned code,unsigned mode) {
    static const uint8_t scan[]={
        0,27,'1','2','3','4','5','6','7','8','9','0',189,187,8,9,
        'Q','W','E','R','T','Y','U','I','O','P',219,221,13,17,
        'A','S','D','F','G','H','J','K','L',186,222,192,16,220,
        'Z','X','C','V','B','N','M',188,190,191,16,106,18,32,20,
        112,113,114,115,116,117,118,119,120,121,144,145,
        36,38,33,109,37,101,39,107,35,40,34,45,46,0,0,226,122,123
    };
    if(!code||code>255) return 0;
    if(mode==1) return code<sizeof scan?scan[code]:0;
    if(mode==0) {
        static const uint8_t keypad[]={82,79,80,81,75,76,77,71,72,73};
        if(code>=96&&code<=105) return keypad[code-96];
        if(code==110) return 83;
        if(code==111) return 53;
        for(unsigned i=1;i<sizeof scan;i++) if(scan[i]==code) return i;
    }
    if(mode==2) {
        if((code>='A'&&code<='Z')||(code>='0'&&code<='9')||code==32||
           code==8||code==9||code==13||code==27) return code;
        if(code>=186&&code<=192) return ";=,-./\x60"[code-186];
        if(code>=219&&code<=222) return "[\\]'"[code-219];
        if(code>=96&&code<=105) return '0'+code-96;
    }
    return 0;
}
static const char *key_name(unsigned bits,char buf[4]) {
    unsigned sc=bits&255,vk=virtual_key(sc,1),c=virtual_key(vk,2);
    int right=(bits&768)==256;
    switch(vk) {
    case 8:return "Backspace";
    case 9:return "Tab";
    case 13:return right?"Num Enter":"Enter";
    case 16:return sc==54&&!(bits&512)?"Right Shift":"Shift";
    case 17:return right?"Right Ctrl":"Ctrl";
    case 18:return right?"Right Alt":"Alt";
    case 20:return "Caps Lock";
    case 27:return "Esc";
    case 32:return "Space";
    case 33:return "Page Up";
    case 34:return "Page Down";
    case 35:return "End";
    case 36:return "Home";
    case 37:return "Left";
    case 38:return "Up";
    case 39:return "Right";
    case 40:return "Down";
    case 45:return "Insert";
    case 46:return "Delete";
    case 144:return "Num Lock";
    case 145:return "Scroll Lock";
    }
    if(vk>=112&&vk<=123) {
        unsigned k=vk-111,j=1;
        buf[0]='F';if(k>=10) buf[j++]='1';
        buf[j++]='0'+k%10;buf[j]=0;
    } else {buf[0]=c;buf[1]=0;}
    return buf;
}
/* Volatile classes tree. One default REG_SZ value per key. Handles
   belong to the caller, contents live until deletion or reboot. */
typedef struct {uint16_t parent;char name[32],value[80];} ClassKey;
static ClassKey class_keys[16];
static unsigned registry_call(PC *p,unsigned api,unsigned a,unsigned bytes) {
    NE *n=&p->ne;
    unsigned key=farval(p,a+bytes-4);
    if(!key||key>16||(key!=1&&!n->reg_refs[key-1])) return 2;
    if(api==W_REGCLOSEKEY) {
        if(key!=1) n->reg_refs[key-1]--;
        return 0;
    }
    if(api==W_REGENUMKEY) {
        unsigned index=farval(p,a+8);
        for(unsigned i=1;i<16;i++) if(class_keys[i].parent==key&&!index--) {
            unsigned len=0;
            while(class_keys[i].name[len]) len++;
            if(farval(p,a)<=len) return 7;
            return copy_out(p,farval(p,a+4),class_keys[i].name,len+1)==len?0:7;
        }
        return 2;
    }
    char path[96]={0};
    unsigned name=a+bytes-8;
    if(farval(p,name)&&checked_string(p,name,path,sizeof path)<0) return 7;
    unsigned opening=api==W_REGOPENKEY||api==W_REGCREATEKEY;
    unsigned out=opening?mapped(p,farval(p,a),4,1):0;
    if(opening&&!out) return 7;
    unsigned created=0,err=7;
    char *s=path;
    while(*s) {
        unsigned len=0,free_slot=0,next=0;
        while(s[len]&&s[len]!='\\') len++;
        if(!len||len>=32) goto rollback;
        int more=s[len]!=0;
        s[len]=0;
        for(unsigned i=1;i<16;i++) {
            ClassKey *child=class_keys+i;
            if(!child->parent&&!free_slot) free_slot=i;
            if(child->parent==key&&!compare(s,child->name)) {next=i;break;}
        }
        if(!next) {
            if(api!=W_REGCREATEKEY) return 2;
            if(!free_slot) {err=6;goto rollback;}
            next=free_slot;created|=1u<<next;
            class_keys[next].parent=key;
            memcpy(class_keys[next].name,s,len+1);
        }
        key=next+1;s+=len+more;
    }
    ClassKey *node=class_keys+key-1;
    if(opening) {
        if(n->reg_refs[key-1]==255) return 6;
        if(key!=1) n->reg_refs[key-1]++;
        putw16(p,out,key);putw16(p,out+2,0);return 0;
    }
    if(api==W_REGDELETEKEY) {
        if(key==1||n->reg_refs[key-1]||(p->peer&&p->peer->ne.reg_refs[key-1])) return 8;
        for(unsigned i=1;i<16;i++) if(class_keys[i].parent==key) return 8;
        *node=(ClassKey){0};return 0;
    }
    if(api==W_REGSETVALUE) {
        unsigned count=farval(p,a),src=mapped(p,farval(p,a+4),count,0);
        if(farval(p,a+8)!=1||!src||!count||count>sizeof node->value||p->ram[src+count-1]) return 7;
        memcpy(node->value,p->ram+src,count);return 0;
    }
    unsigned len=1,size=mapped(p,farval(p,a),4,1);
    if(!size) return 7;
    while(node->value[len-1]) len++;
    if(farval(p,a+4)) {
        if(farval(p,size)<len) return 4;
        unsigned dst=mapped(p,farval(p,a+4),len,1);
        if(!dst) return 7;
        memcpy(p->ram+dst,node->value,len);
    }
    putw16(p,size,len);putw16(p,size+2,0);return 0;
rollback:
    for(unsigned i=1;i<16;i++) if(created>>i&1) class_keys[i]=(ClassKey){0};
    return err;
}
static unsigned menu_call(PC *p,unsigned api,unsigned a,unsigned bytes) {
    NE *n=&p->ne;
    unsigned h=word(p,a+bytes-2),flags=word(p,a);
    unsigned item=bytes>=4?word(p,a+bytes-4):0;
    unsigned mode=0,id=0,text=0;
    if(api==W_HILITEMENUITEM) {
        if(h!=WINDOW||!n->window.w) return 0;
        h=word(p,a+4);item=word(p,a+2);
    } else if(api==W_CHANGEMENU) {
        id=word(p,a+2);text=a+4;
        unsigned op=flags&(128|256|512|4096);
        if(op&&(op&(op-1))) return 0;
        api=op==128?W_MODIFYMENU:op==256?W_APPENDMENU:op==512?W_DELETEMENU:
            op==4096?W_REMOVEMENU:W_INSERTMENU;
        mode=flags&=~op;
    } else if(api==W_APPENDMENU||api==W_INSERTMENU||api==W_MODIFYMENU) {
        id=word(p,a+4);mode=word(p,a+6);text=a;
    }
    if(api==W_GETSYSTEMMENU) {
        if(h!=WINDOW||!n->window.w) return 0;
        n->system_menu=!flags;
        return flags?0:0x340;
    }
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
    if(parent==64) {
        if(!n->system_menu) return 0;
        if(api==W_ISMENU) return 1;
        if(api==W_GETMENUITEMCOUNT) return 1;
        if(api==W_GETMENUITEMID) return flags?65535:0xf060;
        if(api==W_GETMENUSTATE) return word(p,a+2)==((flags&1024)?0:0xf060)?0:65535;
        if(api==W_GETMENUSTRING&&word(p,a+8)==((flags&1024)?0:0xf060))
            return copy_out(p,farval(p,a+4),"Close",word(p,a+2));
        return 0;
    }
    if(!(n->menu_created||n->menu)||parent>n->menu_count||
       (parent&&!(n->item[parent-1].flags&16))) return api==W_GETMENUITEMCOUNT?65535:0;
    if(api==W_ISMENU) return 1;
    if(api==W_DESTROYMENU) {
        if(parent) return 0;
        n->menu=n->menu_created=n->menu_count=n->menu_open=0;n->dirty=1;return 1;
    }
    if(api==W_INSERTMENU||api==W_MODIFYMENU) {
        unsigned target=item,i=0;
        if(parent||(mode&(4|16|256))) return 0;
        while(i<n->menu_count&&target!=((mode&1024)?i:n->item[i].id)) i++;
        if(i==n->menu_count&&(target!=65535||api==W_MODIFYMENU)) return 0;
        char label[32]={0};
        if(farval(p,text)&&string(p,text,label,32)<0) return 0;
        if(api==W_INSERTMENU) {
            if(n->menu_count==NE_MENU) return 0;
            for(unsigned j=n->menu_count;j>i;j--) {
                n->item[j]=n->item[j-1];
                if(n->item[j].parent>i) n->item[j].parent++;
            }
            n->menu_count++;
        } else if(n->item[i].flags&16) return 0;
        n->item[i].flags=mode&~1024u;n->item[i].id=id;n->item[i].parent=0;
        for(unsigned j=0;j<32;j++) n->item[i].label[j]=label[j];
        n->dirty=1;return 1;
    }
    if(api==W_APPENDMENU) {
        if(n->menu_count>=NE_MENU||mode&(4|16|256)) return 0;
        unsigned i=n->menu_count;
        n->item[i].flags=mode;n->item[i].id=id;n->item[i].parent=parent;
        n->item[i].label[0]=0;
        if(farval(p,text)&&string(p,text,n->item[i].label,32)<0) return 0;
        n->menu_count++;n->dirty=1;return 1;
    }
    unsigned pos=0;
    if(api==W_GETSUBMENU||api==W_GETMENUITEMID) flags=1024;
    for(unsigned i=0;i<n->menu_count;i++) {
        /* A by-command lookup on the root also searches its submenus. */
        if(n->item[i].parent!=parent&&(parent||api==W_GETMENUITEMCOUNT||(flags&1024))) continue;
        unsigned index=pos++;
        if(api==W_GETMENUITEMCOUNT||item!=((flags&1024)?index:n->item[i].id)) continue;
        unsigned old=n->item[i].flags;
        switch(api) {
        case W_GETSUBMENU:return old&16?0x301+i:0;
        case W_GETMENUITEMID:return n->item[i].id;
        case W_GETMENUSTATE:return old;
        case W_HILITEMENUITEM:
            n->item[i].flags=(old&~128u)|(flags&128);
            n->dirty=1;return 1;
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
/* Text is shared with native editors. Guest selectors and bitmap objects
   remain per-task. Materialize CF_TEXT only when a handle is requested. */
static unsigned available_format(NE *n) {
    return n->format?n->format:n->edit.clip&&n->edit.clip[0]?1:0;
}
static unsigned clipboard_text(PC *p) {
    NE *n=&p->ne;
    if(n->text_copy) return n->text_copy;
    unsigned len=0;
    while(len<16384&&n->edit.clip[len]) len++;
    unsigned sel=heap_op(p,W_GLOBALALLOC,0,len+1,66);
    if(!sel) return 0;
    unsigned dest=ne_map(p,sel,0,len+1,1);
    if(!dest) {heap_op(p,W_GLOBALFREE,sel,0,0);return 0;}
    memcpy(p->ram+dest,n->edit.clip,len+1);
    return n->text_copy=sel;
}
static void release_text(PC *p) {
    NE *n=&p->ne;
    if(n->text_copy&&!heap_op(p,W_GLOBALFREE,n->text_copy,0,0)) n->text_copy=0;
}
static unsigned clipboard_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned h=word(p,a);
    /* Each context has a local HWND namespace. Notify the other
       context through its queue, never by reusing its window handle. */
    if(api==W_GETCLIPBOARDVIEWER) return n->viewer;
    if(api==W_SETCLIPBOARDVIEWER) {
        if(!h||!valid_window(n,h)||n->viewer) return 0;
        n->viewer=h;post(p,h,0x308,0,0,0);return 0;
    }
    if(api==W_CHANGECLIPBOARDCHAIN) {
        if(!n->viewer||word(p,a+2)!=n->viewer||h) return 0;
        n->viewer=0;return 1;
    }
    if(api==W_OPENCLIPBOARD) {
        if(p->peer&&p->peer->ne.opened) return 0;
        if(n->opened||(h&&!valid_window(n,h))) return 0;
        n->opened=1;n->opener=h;return 1;
    }
    if(api==W_CLOSECLIPBOARD) {
        release_text(p);h=n->opened;n->opened=n->opener=0;
        if(h&&n->clip_changed) {
            n->clip_changed=0;
            for(PC *q=p;q;q=q==p?p->peer:0) {
                if(q!=p) q->ne.format=q->ne.clip_handle=q->ne.clip_owner=0;
                if(q->ne.viewer) post(q,q->ne.viewer,0x308,0,0,0);
            }
        }
        return h;
    }
    if(api==W_GETOPENCLIPBOARDWINDOW) return n->opener;
    if(api==W_GETCLIPBOARDOWNER) return n->clip_owner;
    if(api==W_COUNTCLIPBOARDFORMATS) return !!available_format(n);
    if(api==W_ISCLIPBOARDFORMATAVAILABLE) return h&&h==available_format(n);
    if(!n->opened) return 0;
    if(api==W_EMPTYCLIPBOARD) {
        release_text(p);if(n->edit.clip) n->edit.clip[0]=0;
        n->clip_changed=1;n->format=n->clip_handle=0;n->clip_owner=n->opener;return 1;
    }
    if(api==W_SETCLIPBOARDDATA) {
        unsigned type=word(p,a+2);
        if(!type||!h||(!ne_map(p,h,0,1,0)&&obj_type(n,h)!=BITMAP)) return 0;
        if(type==1&&n->edit.clip) {
            unsigned bytes=heap_op(p,W_GLOBALSIZE,h,0,0),len=0;
            if(bytes>16385) bytes=16385;
            unsigned source=bytes?ne_map(p,h,0,bytes,0):0;
            if(!source) return 0;
            while(len<bytes&&p->ram[source+len]) len++;
            if(len==bytes) return 0;
            memcpy(n->edit.clip,p->ram+source,len+1);
        }
        n->clip_changed=1;n->format=type;n->clip_handle=h;return h;
    }
    if(api==W_GETCLIPBOARDDATA) {
        if(h==1&&!n->format&&available_format(n)==1) return clipboard_text(p);
        return h==n->format?n->clip_handle:0;
    }
    return !h?available_format(n):0;
}
static int edit_character(PC *p,unsigned child,unsigned key) {
    NE *n=&p->ne;
    WControl *c=n->control+child-BUTTON;
    char *text=window_text(n,child);
    unsigned len=0;
    while(len<63&&text[len]) len++;
    if(key==8&&len) text[len-1]=0;
    else if(key>=32&&key<256&&len<63) {text[len]=key;text[len+1]=0;}
    else return 0;
    n->dirty=1;
    post(p,c->parent?c->parent:WINDOW,WM_COMMAND,c->id,child,0x300);
    return 1;
}
#include "wdirectory.h"
static unsigned controls(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned id=word(p,a+(api==W_GETDLGITEMINT?6:api==W_SENDDLGITEMMESSAGE?8:4));
    unsigned child=control_id(n,word(p,a+(api==W_GETDLGITEMINT?8:api==W_SENDDLGITEMMESSAGE?10:6)),id);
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
    unsigned msg=word(p,a+6),wp=word(p,a+4);
    WControl *control=n->control+child-BUTTON;
    if(control->edit==1&&msg==0x102) {edit_character(p,child,wp);return 0;}
    if(control->edit==6&&msg>=0x400) return directory_message(p,control,msg,wp,farval(p,a));
    if(control->edit==5) {
        /* One entry suffices for a single installed face. Reject overflow. */
        switch(msg) {
        case 0x403:
            if(*text||!farval(p,a)) return 65535;
            if(checked_string(p,a,text,64)<0) return 65535;
            n->dirty=1;return 0;
        case 0x406:return !!*text;
        case 0x407:return control->checked?0:65535;
        case 0x408:return !wp&&*text?copy_out(p,farval(p,a),text,64):65535;
        case 0x40a:*text=0;control->checked=0;n->dirty=1;return 0;
        case 0x40c:case 0x40d:{
            char name[64];
            if(!*text||checked_string(p,a,name,sizeof name)<0||compare(name,text)) return 65535;
            if(msg==0x40d) control->checked=1;
            return 0;
        }
        case 0x40e:control->checked=!wp&&*text;return control->checked?0:65535;
        }
    }
    switch(msg) {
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
