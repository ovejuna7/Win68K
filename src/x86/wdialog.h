/* Modal calls resume the saved guest return address only after the last
   dialog callback has returned. Each level saves its own parent controls. */
extern void *memcpy(void *,const void *,size_t);
static int dialog_text(PC *p,unsigned *pos,unsigned end,char *dst,unsigned cap) {
    unsigned j=0;
    while(*pos<end) {
        unsigned c=p->ram[(*pos)++];
        if(!c) {dst[j]=0;return 1;}
        if(j+1<cap) dst[j++]=c;
    }
    return 0;
}
static void modal_restore(PC *p) {
    NE *n=&p->ne;
    WModal *m=n->dialogs+--n->modal;
    memcpy(n->title,m->title,sizeof n->title);memcpy(n->button,m->button,sizeof n->button);
    memcpy(n->control,m->control,sizeof n->control);
    n->window=m->window;n->child=m->child;n->visible=m->visible;n->focus=m->focus;
    n->children=m->children;n->menu=m->menu;n->proc=m->proc;n->proc_cs=m->proc_cs;
    n->runs=m->runs;n->has_pixels=m->has_pixels;n->disabled=m->disabled;
    p->r[AX]=m->result;p->r[DX]=0;n->dirty=1;n->capture=0;
    p->waiting=0;
}
static int dialog_template(PC *p,unsigned pos,unsigned bytes,int registered) {
    NE *n=&p->ne;
    unsigned end=pos+bytes;
    if(end-pos<16) return 0;
    unsigned count=p->ram[pos+4],style=farval(p,pos);
    if(count>NE_CHILDREN) return 0;
    int width=smaller(504,word(p,pos+9)*2+8),height=smaller(320,word(p,pos+11)*2+24);
    n->window=(Box){(512-width)/2,(342-height)/2,width,height};
    pos+=13;
    char discard[2];
    char cls[32];
    if(p->ram[pos]==255) pos+=3;
    else if(!dialog_text(p,&pos,end,discard,2)) return 0;
    if(!dialog_text(p,&pos,end,cls,sizeof cls)||
       (registered==1&&(!*cls||compare(cls,n->class_name)))||
       !dialog_text(p,&pos,end,n->title,64)) return 0;
    if(style&64) {pos+=2;if(!dialog_text(p,&pos,end,discard,2)) return 0;}
    for(unsigned i=0;i<count;i++) {
        if(pos+15>end) return 0;
        WControl *c=n->control+i;
        c->box=(Box){2*word(p,pos),2*word(p,pos+2),2*word(p,pos+4),2*word(p,pos+6)};
        *c=(WControl){.box=c->box};
        c->id=word(p,pos+8);c->style=word(p,pos+10);c->style_hi=word(p,pos+12);
        unsigned type=p->ram[pos+14];pos+=15;
        if(type<128&&registered==2) {
            pos--;
            if(!dialog_text(p,&pos,end,cls,sizeof cls)||!*cls) return 0;
            WClass *entry=other_class(n,cls);
            if(!entry) return 0;
            c->edit=4;c->cls=entry-n->classes;
        } else {
            if(type<128||type>133) return 0;
            c->edit=type==128?0:type==129?1:type==132?3:2;
        }
        if(pos>=end) return 0;
        if(p->ram[pos]==255) pos+=3;
        else if(!dialog_text(p,&pos,end,window_text(n,BUTTON+i),64)) return 0;
        if(pos>=end) return 0;
        pos+=1+p->ram[pos];if(pos>end) return 0;
        if(!c->edit&&(!n->focus||c->id==1)) n->focus=BUTTON+i;
        n->children++;
    }
    return 1;
}
/* Native text-entry file picker. No directory enumeration or hooks.
   Validate both output spans before touching either caller buffer. */
/* Modeless Find sends registered notifications. The owner performs
   the actual search and can continue to receive edit commands. */
enum { FIND_WINDOW=0x181 };
static unsigned find_start(PC *p,unsigned ref) {
    NE *n=&p->ne;
    unsigned req=mapped(p,ref,36,1);
    n->common_error=1;
    if(!req||farval(p,req)<36||word(p,req+4)!=WINDOW||n->find.ref) return 0;
    unsigned cap=word(p,req+20),buf=mapped(p,farval(p,req+12),cap,1);
    if(!cap||!buf) return 0;
    unsigned i=0;
    while(i<cap&&i<63&&p->ram[buf+i]) {n->find.query[i]=p->ram[buf+i];i++;}
    n->find.query[i]=0;
    for(i=0;i<24;i++) if(n->atoms[i].refs&&!compare(n->atoms[i].name,"commdlg_FindReplace")) {
        n->find.ref=ref;n->find.msg=0xc000+i;n->find.active=1;
        n->find.box=(Box){n->window.x+12,n->window.y+larger(40,n->window.h-70),260,60};
        n->common_error=0;n->dirty=1;return FIND_WINDOW;
    }
    return 0;
}
static void find_action(PC *p,int close) {
    NE *n=&p->ne;
    unsigned ref=n->find.ref,req=mapped(p,ref,36,1);
    if(!req) {n->find.ref=n->find.active=0;n->dirty=1;return;}
    if(!close) {
        unsigned size=0;
        while(n->find.query[size]) size++;
        if(!size||size>=word(p,req+20)||!copy_out(p,farval(p,req+12),n->find.query,size+1)) return;
    }
    if(!post(p,WINDOW,n->find.msg,0,(uint16_t)ref,ref>>16)) return;
    putw16(p,req+8,(word(p,req+8)&~0x78)|(close?64:8));
    if(close) n->find.ref=n->find.active=0;
    n->dirty=1;
}
static int find_input(PC *p,int key,int x,int y,int down) {
    NE *n=&p->ne;
    Box b=n->find.box;
    if(down&&!n->pressed) {
        n->find.active=visible(b,x,y);
        if(n->find.active) n->find.down=1;
    }
    if(n->find.down) {
        if(!down) {
            n->find.down=0;
            if(visible(b,x,y)&&y>b.y+34&&x>=b.x+100) find_action(p,x>=b.x+180);
        }
        n->pressed=down;return 1;
    }
    if(!key||!n->find.active) return 0;
    char *s=n->find.query;unsigned i=0;while(s[i]) i++;
    if(key==8&&i) s[i-1]=0;
    if(key>=32&&key<127&&i<63) {s[i]=key;s[i+1]=0;}
    if(key==13||key==27) find_action(p,key==27);
    n->dirty=1;return 1;
}
static int file_choice(PC *p,unsigned req,int save) {
    NE *n=&p->ne;
    const char *name=n->button;
    unsigned len=0,base=0,ext=0;
    while(name[len]) {
        char c=name[len++];
        if(c==':'||c=='/'||c=='\\') {base=len;ext=0;}
        if(c=='.') ext=len;
    }
    if(len==base) return -1;
    if(!save&&(farval(p,req+48)&0x1000)) {
        File f;
        if(pc_open(p,&f,name)) {
            memcpy(n->title,"File not found",15);n->dirty=1;return -1;
        }
        close_file(&f);
    }
    if(save) {
        int err=pc_check_output(p,name,1,0);
        if(err) {
            if(err==112) memcpy(n->title,"Disk full",10);
            else memcpy(n->title,"Cannot write file",18);
            n->dirty=1;return -1;
        }
    }
    unsigned buf=farval(p,req+24),title=farval(p,req+32);
    unsigned path=mapped(p,buf,len+1,1),leaf=title?mapped(p,title,len-base+1,1):0;
    if(farval(p,req+28)<=len||!path||(title&&(!leaf||farval(p,req+36)<=len-base))) {
        n->common_error=0x3003;return 0;
    }
    memcpy(p->ram+path,name,len+1);
    if(leaf) memcpy(p->ram+leaf,name+base,len-base+1);
    putw16(p,req+52,base);putw16(p,req+54,ext);
    return 1;
}
static int modal_start(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    if(n->modal==3) return 0;
    WModal *m=n->dialogs+n->modal++;
    *m=(WModal){.window=n->window,.child=n->child,.visible=n->visible,.focus=n->focus,
        .children=n->children,.menu=n->menu,.proc=n->proc,.proc_cs=n->proc_cs,
        .disabled=n->disabled,.runs=n->runs,.has_pixels=n->has_pixels,.depth=n->depth};
    memcpy(m->title,n->title,sizeof m->title);memcpy(m->button,n->button,sizeof m->button);
    memcpy(m->control,n->control,sizeof m->control);
    memset(n->control,0,sizeof n->control);n->button[0]=0;
    n->runs=n->has_pixels=n->children=n->focus=n->disabled=n->menu=n->menu_open=0;
    n->dirty=n->visible=1;n->capture=n->captured=0;
    if(api==W_GETOPENFILENAME||api==W_GETSAVEFILENAME) {
        m->plain=api==W_GETOPENFILENAME?3:4;
        n->common_error=1;
        unsigned req=mapped(p,farval(p,a),72,1);
        if(!req||farval(p,req)<72) goto fail;
        unsigned cap=farval(p,req+28),buf=farval(p,req+24);
        if(!cap||!mapped(p,buf,cap,1)) goto fail;
        unsigned start=mapped(p,buf,cap,1),i=0;
        while(i<cap&&i<64&&(n->button[i]=p->ram[start+i])) i++;
        if(i==cap||i==64) goto fail;
        if(n->button[0]=='*') n->button[0]=0;
        n->common_error=0;n->font_request=req;
        if(m->plain==3) memcpy(n->title,"Open",5);
        else memcpy(n->title,"Save As",8);
        n->window=(Box){48,105,416,110};
        n->control[0]=(WControl){.box={10,8,392,20},.edit=1};
        n->control[1]=(WControl){.box={142,48,58,23},.id=1,.text="OK"};
        n->control[2]=(WControl){.box={210,48,68,23},.id=2,.text="Cancel"};
        n->focus=BUTTON;n->children=3;p->waiting=1;
    } else if(api==W_CHOOSEFONT||api==W_SHELLABOUT) {
        m->plain=api==W_CHOOSEFONT?2:1;
        n->window=(Box){48,105,416,110};
        n->control[0]=(WControl){.box={10,8,392,20},.edit=2};
        n->control[1]=(WControl){.box={142,48,58,23},.id=1,.text="OK"};
        n->focus=BUTTON+1;n->children=2;
        if(api==W_CHOOSEFONT) {
            unsigned request=mapped(p,farval(p,a),46,1);
            if(!request||farval(p,request)<46||!mapped(p,farval(p,request+8),50,1)) goto fail;
            n->font_request=request;
            memcpy(n->title,"Font",5);
            memcpy(n->button,"System",7);
            n->control[2]=(WControl){.box={210,48,68,23},.id=2,.text="Cancel"};
            n->control[3]=(WControl){.box={90,6,120,22},.id=3,.text="Regular"};
            n->children=4;
        } else {
            memcpy(n->title,"About ",6);
            if(string(p,a+6,n->title+6,sizeof n->title-6)<0) goto fail;
            if(farval(p,a+2)&&string(p,a+2,n->button,sizeof n->button)<0) goto fail;
            if(!n->button[0]) memcpy(n->button,n->title+6,sizeof n->title-6);
        }
        p->waiting=1;
    } else if(api==MESSAGE_BOX) {
        m->plain=1;
        unsigned buttons=word(p,a)&15;
        if(buttons>1&&buttons!=3&&buttons!=4) goto fail;
        if(farval(p,a+2)&&string(p,a+2,n->title,sizeof n->title)<0) goto fail;
        unsigned src=farval(p,a+6),span=readable_span(p,src);
        unsigned start=mapped(p,src,span,0),j=0;
        if(!span) goto fail;
        while(j<span&&j<63&&p->ram[start+j]) {n->button[j]=p->ram[start+j];j++;}
        if(j==span) goto fail;
        n->button[j]=0;
        n->window=(Box){48,105,416,110};
        n->control[0]=(WControl){.box={10,8,392,20},.edit=2};
        n->control[1]=(WControl){.box={142,48,58,23},.id=1,.text="OK"};
        n->control[2]=(WControl){.box={210,48,68,23},.id=2,.text="Cancel"};
        n->focus=BUTTON+1;n->children=2+buttons;p->waiting=1;
        if(buttons>=3) {
            n->control[1]=(WControl){.box={90,48,58,23},.id=6,.text="Yes"};
            n->control[2]=(WControl){.box={160,48,58,23},.id=7,.text="No"};
            n->control[3]=(WControl){.box={230,48,68,23},.id=2,.text="Cancel"};
            n->children=buttons==3?4:3;
        }
    } else {
        int param=api==W_DIALOGBOXPARAM||api==W_DIALOGBOXINDIRECTPARAM;
        unsigned arg=param?farval(p,a):0;
        if(param) a+=4;
        if(api==W_DIALOGBOXINDIRECT||api==W_DIALOGBOXINDIRECTPARAM) {
            unsigned ref=pack(0,word(p,a+6)),len=readable_span(p,ref);
            if(!len||!dialog_template(p,mapped(p,ref,len,0),len,0)) goto fail;
        } else {
            unsigned r=find_res(p,5,farval(p,a+6));
            if(!r||!dialog_template(p,n->res[r-1].base,n->res[r-1].size,0)) goto fail;
        }
        n->proc=word(p,a);n->proc_cs=word(p,a+2);
        if(!executable_address(p,n->proc_cs,n->proc)) goto fail;
        callback(p,272,n->focus,arg,arg>>16,0);
        if(!p->stop) n->frame[n->depth-1].send=2;
    }
    return 1;
fail:
    m->result=m->plain?0:65535;modal_restore(p);return 0;
}
static void dialog_input(PC *p,int key,int x,int y,int down) {
    NE *n=&p->ne;WModal *m=n->dialogs+n->modal-1;
    if(!p->waiting||m->depth!=n->depth) return;
    unsigned id=0,control=0;
    if(key==27) id=m->plain&&n->children==2?1:2;
    if(key==13) id=m->plain==1?n->control[1].id:1;
    if(m->plain==1&&n->control[1].id==6) {
        if(key=='y'||key=='Y') id=6;
        if(key=='n'||key=='N') id=7;
        if(id==2&&n->children==3) id=0;
    }
    if(key==9&&n->children) {n->focus=n->focus+1>=BUTTON+n->children?BUTTON:n->focus+1;n->dirty=1;}
    if(key>0&&n->focus>=BUTTON&&n->control[n->focus-BUTTON].edit==1) {
        char *s=window_text(n,n->focus);int j=0;while(s[j]) j++;
        if(key==8&&j) s[j-1]=0;
        if(key>=32&&key<127&&j<63) {s[j]=key;s[j+1]=0;}
        n->dirty=1;
    }
    if(down&&!n->pressed) {
        if(y<n->window.y+20&&x<n->window.x+20) n->capture=1;
        for(unsigned i=0;i<n->children;i++) if(visible(ne_control(n,i),x,y)) {
            WControl *c=n->control+i;
            if(c->hidden||c->edit==2||(!c->edit&&(c->style&15)==7)) continue;
            n->focus=BUTTON+i;n->capture=BUTTON+i;n->dirty=1;break;
        }
    } else if(!down&&n->pressed) {
        if(n->capture==1) id=2;
        if(n->capture>=BUTTON) {
            unsigned i=n->capture-BUTTON;
            if(visible(ne_control(n,i),x,y)&&!n->control[i].edit) {
                id=n->control[i].id;control=BUTTON+i;
                if((n->control[i].style&15)==3) n->control[i].checked^=1;
            }
        }
        n->capture=0;n->dirty=1;
    }
    n->pressed=down;
    if(!id) return;
    p->waiting=0;
    if(m->plain) {
        if(m->plain==3||m->plain==4) {
            int ok=id==1?file_choice(p,n->font_request,m->plain==4):0;
            if(ok<0) {p->waiting=1;return;}
            id=ok;n->font_request=0;
        } else if(m->plain==2) {
            WControl *style=n->control+3;
            if(id==3) {
                style->checked^=1;
                if(style->checked) memcpy(style->text,"Bold",5);
                else memcpy(style->text,"Regular",8);
                p->waiting=1;return;
            }
            unsigned cf=n->font_request,lf=mapped(p,farval(p,cf+8),50,1);
            if(id==1&&lf) {
                memset(p->ram+lf,0,50);
                putw16(p,lf,12);putw16(p,lf+8,style->checked?700:400);
                memcpy(p->ram+lf+18,"System",7);
                putw16(p,cf+12,90);
            } else id=0;
            n->font_request=0;
        }
        m->result=id;modal_restore(p);
    }
    else {
        callback(p,WM_COMMAND,id,control,0,0);
        if(!p->stop) n->frame[n->depth-1].send=2;
    }
}
