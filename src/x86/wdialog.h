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
static int dialog_template(PC *p,unsigned pos,unsigned bytes) {
    NE *n=&p->ne;
    unsigned end=pos+bytes;
    if(end-pos<16) return 0;
    unsigned count=p->ram[pos+4],style=farval(p,pos);
    if(count>NE_CHILDREN) return 0;
    int width=smaller(504,word(p,pos+9)*2+8),height=smaller(320,word(p,pos+11)*2+24);
    n->window=(Box){(512-width)/2,(342-height)/2,width,height};
    pos+=13;
    char discard[2];
    if(!dialog_text(p,&pos,end,discard,2)||!dialog_text(p,&pos,end,discard,2)||
        !dialog_text(p,&pos,end,n->title,64)) return 0;
    if(style&64) {pos+=2;if(!dialog_text(p,&pos,end,discard,2)) return 0;}
    for(unsigned i=0;i<count;i++) {
        if(pos+15>end) return 0;
        WControl *c=n->control+i;
        c->box=(Box){2*word(p,pos),2*word(p,pos+2),2*word(p,pos+4),2*word(p,pos+6)};
        c->id=word(p,pos+8);c->style=word(p,pos+10);
        unsigned type=p->ram[pos+14];pos+=15;
        if(type<128||type>133) return 0;
        c->edit=type==128?0:type==129?1:2;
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
    if(api==MESSAGE_BOX) {
        m->plain=1;
        unsigned buttons=word(p,a)&15;
        if(buttons>1) goto fail;
        if(farval(p,a+2)&&string(p,a+2,n->title,sizeof n->title)<0) goto fail;
        if(string(p,a+6,n->button,sizeof n->button)<0) goto fail;
        n->window=(Box){48,105,416,110};
        n->control[0]=(WControl){.box={10,8,392,20},.edit=2};
        n->control[1]=(WControl){.box={142,48,58,23},.id=1,.text="OK"};
        n->control[2]=(WControl){.box={210,48,68,23},.id=2,.text="Cancel"};
        n->focus=BUTTON+1;n->children=2+buttons;p->waiting=1;
    } else {
        int param=api==W_DIALOGBOXPARAM||api==W_DIALOGBOXINDIRECTPARAM;
        unsigned arg=param?farval(p,a):0;
        if(param) a+=4;
        if(api==W_DIALOGBOXINDIRECT||api==W_DIALOGBOXINDIRECTPARAM) {
            unsigned ref=pack(0,word(p,a+6)),len=readable_span(p,ref);
            if(!len||!dialog_template(p,mapped(p,ref,len,0),len)) goto fail;
        } else {
            unsigned r=find_res(p,5,farval(p,a+6));
            if(!r||!dialog_template(p,n->res[r-1].base,n->res[r-1].size)) goto fail;
        }
        n->proc=word(p,a);n->proc_cs=word(p,a+2);
        if(!executable_address(p,n->proc_cs,n->proc)) goto fail;
        callback(p,272,n->focus,arg,arg>>16,0);
        if(!p->stop) n->frame[n->depth-1].send=2;
    }
    return 1;
fail:
    m->result=api==MESSAGE_BOX?0:65535;modal_restore(p);return 0;
}
static void dialog_input(PC *p,int key,int x,int y,int down) {
    NE *n=&p->ne;WModal *m=n->dialogs+n->modal-1;
    if(!p->waiting||m->depth!=n->depth) return;
    unsigned id=0,control=0;
    if(key==27) id=m->plain&&n->children==2?1:2;
    if(key==13) id=1;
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
    if(m->plain) {m->result=id;modal_restore(p);}
    else {
        callback(p,WM_COMMAND,id,control,0,0);
        if(!p->stop) n->frame[n->depth-1].send=2;
    }
}
