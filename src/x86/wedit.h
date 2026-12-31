/* One multiline control per task. The native editing operations use
   byte offsets and CRLF. Only the adapter decodes Win16 messages. */
extern void *memcpy(void *,const void *,size_t);
static int is_editor(NE *n,unsigned id) {
    return !n->modal&&id&&n->edit.owner==id;
}
static NEBlock *edit_block(NE *n,unsigned handle) {
    if(handle) for(unsigned i=0;i<NE_BLOCKS;i++)
        if(n->local[i].handle==handle) return n->local+i;
    return 0;
}
static int edit_attach(PC *p,unsigned handle) {
    NE *n=&p->ne;
    NEBlock *block=edit_block(n,handle);
    if(!block||!(block->flags&2)) return 0;
    unsigned b=ne_map(p,n->data,block->base,block->size,1);
    if(!b) return 0;
    unsigned len=0;
    while(len<block->size&&p->ram[b+len]) len++;
    if(len>=block->size||len>32767) return 0;
    n->edit.handle=handle;n->edit.text=(char *)p->ram+b;
    n->edit.len=len;n->edit.mark=n->edit.pos=n->edit.modified=n->edit.first=n->edit.undo=0;
    n->dirty=1;
    return 1;
}
static int edit_create(PC *p,unsigned id) {
    NE *n=&p->ne;
    char *initial=window_text(n,id);
    unsigned h=heap_op(p,W_LOCALALLOC,0,128,66);
    if(!h||!edit_attach(p,h)) return 0;
    n->edit.owner=id;n->edit.limit=32767;
    while(initial[n->edit.len]) {
        n->edit.text[n->edit.len]=initial[n->edit.len];n->edit.len++;
    }
    return 1;
}
static unsigned edit_line(NE *n,unsigned pos) {
    unsigned line=0;
    for(unsigned i=0;i<pos&&i<n->edit.len;i++) line+=n->edit.text[i]=='\n';
    return line;
}
static void edit_scroll(NE *n) {
    unsigned line=edit_line(n,n->edit.pos);
    unsigned rows=larger(1,(n->control[n->edit.owner-BUTTON].box.h-4)/10);
    if(line<n->edit.first) n->edit.first=line;
    if(line>=n->edit.first+rows) n->edit.first=line+1-rows;
    n->dirty=1;
}
static int edit_replace(PC *p,const char *s,unsigned count,int remember) {
    NE *n=&p->ne;
    unsigned low=smaller(n->edit.mark,n->edit.pos),high=larger(n->edit.mark,n->edit.pos);
    unsigned length=n->edit.len-(high-low)+count;
    NEBlock *block=edit_block(n,n->edit.handle);
    if(!block||!n->edit.text||length>n->edit.limit||high>n->edit.len) return 0;
    /* Private low RAM below the PSP is inaccessible through guest selectors.
       Use a snapshot for one undo and a separate overlapping input copy. */
    unsigned room=n->psp_base>0x1100?n->psp_base-0x1100:0;
    uint8_t *old=p->ram+0x1000;
    if(n->edit.len+1u+count>room) return 0;
    uint8_t *input=old+room-count;
    if(count) memcpy(input,s,count);
    if(length+1>block->size) {
        if(!heap_op(p,W_LOCALREALLOC,block->handle,length+1,66)) return 0;
        n->edit.text=(char *)p->ram+ne_map(p,n->data,block->base,block->size,1);
    }
    uint8_t *text=(uint8_t *)n->edit.text;
    if(remember) {
        memcpy(old,text,n->edit.len+1);
        n->edit.oldlen=n->edit.len;n->edit.oldmod=n->edit.modified;
        n->edit.oldmark=n->edit.mark;n->edit.oldpos=n->edit.pos;n->edit.undo=1;
    }
    move_bytes(text+low+count,text+high,n->edit.len-high+1);
    if(count) memcpy(text+low,input,count);
    n->edit.len=length;n->edit.modified=1;n->edit.mark=n->edit.pos=low+count;
    edit_scroll(n);
    post(p,WINDOW,WM_COMMAND,n->control[n->edit.owner-BUTTON].id,n->edit.owner,0x300);
    return 1;
}
static unsigned edit_message(PC *p,unsigned msg,unsigned wp,unsigned lp) {
    NE *n=&p->ne;
    if(msg==0x40d) return n->edit.handle;
    if(msg==0x40c) return edit_attach(p,wp);
    if(!n->edit.text) return 0;
    unsigned low=smaller(n->edit.mark,n->edit.pos),high=larger(n->edit.mark,n->edit.pos);
    unsigned len=n->edit.len;
    switch(msg) {
    case 12:case 0x412:{
        unsigned span=readable_span(p,lp),b=mapped(p,lp,span,0),size=0;
        while(size<span&&p->ram[b+size]) size++;
        if(size==span) return 0;
        if(msg==12) {n->edit.mark=0;n->edit.pos=len;}
        int ok=edit_replace(p,(char *)p->ram+b,size,msg!=12);
        if(ok&&msg==12) n->edit.modified=n->edit.undo=n->edit.mark=n->edit.pos=n->edit.first=0;
        return ok;
    }
    case 13:{
        unsigned size=wp?smaller(len,wp-1):0,b=mapped(p,lp,size+1,1);
        if(!wp||!b) return 0;
        move_bytes(p->ram+b,(uint8_t *)n->edit.text,size);p->ram[b+size]=0;
        return size;
    }
    case 14:return len;
    case 0x400:return pack(low,high);
    case 0x401:
        if((uint16_t)lp==65535) n->edit.mark=n->edit.pos;
        else {n->edit.mark=smaller((uint16_t)lp,len);n->edit.pos=smaller(lp>>16,len);}
        edit_scroll(n);return 1;
    case 0x406:n->edit.first=larger(0,smaller(edit_line(n,len),n->edit.first+(int16_t)lp));n->dirty=1;return 1;
    case 0x408:return n->edit.modified;
    case 0x409:n->edit.modified=!!wp;return 1;
    case 0x40a:return edit_line(n,len)+1;
    case 0x415:n->edit.limit=wp?smaller(32767,wp):32767;return 1;
    case 0x416:return n->edit.undo;
    case 0x417:case 0x304:{
        NEBlock *block=edit_block(n,n->edit.handle);
        if(!block||!n->edit.undo||block->size<=n->edit.oldlen) return 0;
        memcpy(n->edit.text,p->ram+0x1000,n->edit.oldlen+1);
        n->edit.pos=n->edit.oldpos;n->edit.mark=n->edit.oldmark;n->edit.modified=n->edit.oldmod;
        n->edit.undo=0;n->edit.len=n->edit.oldlen;edit_scroll(n);return 1;
    }
    case 0x419:return edit_line(n,wp==65535?n->edit.pos:wp);
    case 0x41d:n->edit.undo=0;return 1;
    case 0x41e:return n->edit.first;
    case 0x300:case 0x301:
        if(!n->edit.clip||low==high||high-low>16384) return 0;
        n->format=n->clip_handle=0;
        memcpy(n->edit.clip,n->edit.text+low,high-low);n->edit.clip[high-low]=0;
        return msg==0x301||edit_replace(p,"",0,1);
    case 0x302:{
        unsigned size=0;
        if(!n->edit.clip) return 0;
        while(size<16384&&n->edit.clip[size]) size++;
        return size&&edit_replace(p,n->edit.clip,size,1);
    }
    case 0x303:return high>low&&edit_replace(p,"",0,1);
    default:return 0;
    }
}
static void edit_key(PC *p,int key) {
    NE *n=&p->ne;
    if(!n->edit.text) return;
    if(key==8) {
        if(n->edit.mark==n->edit.pos&&n->edit.pos) {
            n->edit.mark--;
            if(n->edit.mark&&n->edit.text[n->edit.mark]=='\n'&&n->edit.text[n->edit.mark-1]=='\r') n->edit.mark--;
        }
        edit_message(p,0x303,0,0);
    } else if(key==13) edit_replace(p,"\r\n",2,1);
    else if(key==9||(key>=32&&key<127)) {
        char c=key;edit_replace(p,&c,1,1);
    } else if(key==1) edit_message(p,0x401,0,0xffff0000);
    else if(key==24||key==3||key==22||key==26)
        edit_message(p,key==24?0x300:key==3?0x301:key==22?0x302:0x304,0,0);
}
static void edit_click(NE *n,int x,int y) {
    if(!n->edit.text) return;
    Box b=ne_control(n,n->edit.owner-BUTTON);
    int row=larger(0,(y-b.y-2)/10)+n->edit.first,col=larger(0,(x-b.x-2+3)/6);
    unsigned i=0;
    while(i<n->edit.len&&row) if(n->edit.text[i++]=='\n') row--;
    while(i<n->edit.len&&col--&&n->edit.text[i]!='\r'&&n->edit.text[i]!='\n') i++;
    n->edit.mark=n->edit.pos=i;n->dirty=1;
}
