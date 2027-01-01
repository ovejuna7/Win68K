/* A client is a native container. Documents still run registered guest
   procedures with checked Win16 parameters and the normal callback stack. */
static int mdi_client(NE *n,unsigned id) {
    return id>=BUTTON&&id<BUTTON+n->children&&n->control[id-BUTTON].edit==7;
}
static unsigned mdi_owner(NE *n,unsigned child) {
    if(!custom_child(n,child)) return 0;
    unsigned owner=n->control[child-BUTTON].parent;
    return mdi_client(n,owner)?owner:0;
}
static void mdi_activate(NE *n,unsigned client,unsigned child) {
    if(mdi_owner(n,child)!=client||!client||ne_child_hidden(n,child-BUTTON)) return;
    n->control[client-BUTTON].checked=child;
    n->focus=child;n->dirty=1;
}
static int mdi_next(NE *n,unsigned client,unsigned from,int back) {
    if(!from) from=n->control[client-BUTTON].checked;
    if(from&&mdi_owner(n,from)!=client) return 0;
    unsigned i=from?from-BUTTON:client-BUTTON;
    for(unsigned j=0;j<n->children;j++) {
        i=back?(i?i-1:n->children-1):(i+1==n->children?0:i+1);
        if(mdi_owner(n,i+BUTTON)==client&&!ne_child_hidden(n,i)) {
            mdi_activate(n,client,i+BUTTON);return 1;
        }
    }
    return 0;
}
static unsigned mdi_key(PC *p,unsigned client,unsigned event) {
    NE *n=&p->ne;
    if(!event||!mdi_client(n,client)||word(p,event+2)!=256||
       !(n->keys[17]&128)||(n->keys[18]&128)) return 0;
    unsigned key=word(p,event+4),active=n->control[client-BUTTON].checked;
    if(!active||mdi_owner(n,active)!=client) return 0;
    if(key==0x73) return post(p,active,WM_CLOSE,0,0,0);
    if(key==0x75||key==9) return mdi_next(n,client,active,n->keys[16]&128);
    return 0;
}
static unsigned mdi_new(PC *p,unsigned client,unsigned farptr,uint8_t *create) {
    NE *n=&p->ne;
    unsigned src=mapped(p,farptr,26,0);
    char name[32],title[64]={0};
    if(!src||n->children>=control_limit(n)||n->depth>=NE_CALLBACKS||
       checked_string(p,src,name,sizeof name)<=0||
       (farval(p,src+4)&&checked_string(p,src+4,title,sizeof title)<0)) return 0;
    WClass *cls=other_class(n,name);
    if(!cls) return 0;
    unsigned i=n->children;
    WControl *parent=n->control+client-BUTTON;
    unsigned order=0;
    for(unsigned j=0;j<i;j++) if(mdi_owner(n,BUTTON+j)==client) order++;
    int x=(int16_t)word(p,src+10),y=(int16_t)word(p,src+12);
    int w=(int16_t)word(p,src+14),h=(int16_t)word(p,src+16);
    if(x==-32768) x=y=16*order%64;
    if(w==-32768) {w=parent->box.w-60;h=parent->box.h-60;}
    if(w<1||h<1) return 0;
    unsigned id=parent->extra[0]+256*parent->extra[1];
    id+=order;
    unsigned style=word(p,src+20)|0x5000;
    n->control[i]=(WControl){.edit=4,.bars=MDI_FRAME,.parent=client,.box={x,y,w,h},.cls=cls-n->classes,
        .id=id,.style=word(p,src+18),.style_hi=style};
    memcpy(n->control[i].text,title,sizeof title);
    n->children++;
    uint16_t fields[15]={farptr,farptr>>16,word(p,src+8),id,client,h,w,y,x,
        word(p,src+18),style,word(p,src+4),word(p,src+6),word(p,src),word(p,src+2)};
    for(unsigned j=0;j<15;j++) {create[2*j]=fields[j];create[2*j+1]=fields[j]>>8;}
    n->extended=0x40;
    mdi_activate(n,client,BUTTON+i);
    n->resize_pending|=1ULL<<i;n->paint_pending|=1ULL<<i;
    return BUTTON+i;
}
