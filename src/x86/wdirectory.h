/* Mounted FAT directories. A read-only snapshot lets UI paint and
   select entries without re-reading removable media or changing DOS DTA. */
static void directory_reset(NE *n,WControl *c) {
    if(c->edit!=6) return;
    if(directory_rows(n,c)) n->global[c->extra[0]-1]=(NEBlock){0};
    c->extra[0]=0;c->checked=0;n->dirty=1;
}
static int directory_pick(NE *n,unsigned i,int y) {
    WControl *c=n->control+i;
    WDirectory *d=directory_rows(n,c);
    if(!d) return 0;
    unsigned off=y-ne_control(n,i).y-2;
    if(off>=(unsigned)c->box.h||off/13+d->top>=d->count) return 0;
    c->checked=1+d->top+off/13;n->dirty=1;return 1;
}
static int directory_match(const char *pattern,const char *s) {
    const char *star=0,*retry=0;
    if(!compare(pattern,"*.*")) return 1;
    while(*s) {
        if(*pattern=='*') {star=++pattern;retry=s;}
        else if(*pattern=='?'||upper(*pattern)==upper(*s)) {pattern++;s++;}
        else if(star) {pattern=star;s=++retry;}
        else return 0;
    }
    while(*pattern=='*') pattern++;
    return !*pattern||!compare(pattern,".*");
}
static WDirectory *list_create(PC *p,WControl *c) {
    unsigned base;
    NEBlock *block=ne_private_span(p,sizeof(WDirectory),2,&base);
    if(!block) return 0;
    *block=(NEBlock){.handle=65535,.base=base,.size=sizeof(WDirectory)};
    c->extra[0]=1+(block-p->ne.global);
    WDirectory *d=directory_rows(&p->ne,c);
    if(!d) {*block=(NEBlock){0};c->extra[0]=0;return 0;}
    d->used=d->count=d->top=c->checked=0;
    return d;
}
static unsigned list_insert(WDirectory *d,const char *text,unsigned len,unsigned at) {
    if(d->count>=132||len+1>sizeof d->text-d->used) return 65534;
    for(unsigned i=d->count;i>at;i--) d->offset[i]=d->offset[i-1];
    d->offset[at]=d->used;
    memcpy(d->text+d->used,text,len+1);d->used+=len+1;d->count++;
    return at;
}
static unsigned list_order(WDirectory *d,const char *text) {
    unsigned i=d->count;
    while(i&&compare(list_row(d,i-1),text)>0) i--;
    return i;
}
static void directory_add(WDirectory *d,const char *name,int folder) {
    char row[16]={0};
    unsigned i=0;
    if(folder) row[i++]='[';
    while(*name&&i<14) row[i++]=*name++;
    if(*name||d->count>=132) return;
    if(folder) row[i++]=']';
    list_insert(d,row,i,list_order(d,row));
}
static unsigned directory_message(PC *p,WControl *c,unsigned msg,unsigned index,unsigned dest) {
    NE *n=&p->ne;
    WDirectory *d=directory_rows(n,c);
    unsigned count=d?d->count:0;
    if(msg==0x401||msg==0x402) {
        /* Owner-drawn lists without LBS_HASSTRINGS carry opaque item data. */
        if((c->style&0x30)&&!(c->style&0x40)) return 65535;
        unsigned len=0,src;
        do {
            if(len==256) return 65534;
            src=mapped(p,dest,len+1,0);
            if(!src) return 65535;
        } while(p->ram[src+len++]);
        const char *text=(const char *)p->ram+src;
        if(msg==0x401||index==65535) index=count;
        if(index>count) return 65535;
        if(!d&&!(d=list_create(p,c))) return 65534;
        if(msg==0x401&&(c->style&2)) index=list_order(d,text);
        unsigned at=list_insert(d,text,len-1,index);
        if(at<count+1) {
            if(c->checked>at) c->checked++;
            n->dirty=1;
        }
        return at;
    }
    if(msg==0x403) {
        if(index>=count) return 65535;
        unsigned pos=d->offset[index],end=pos;
        while(d->text[end++]) {}
        move_bytes((uint8_t *)d->text+pos,(uint8_t *)d->text+end,d->used-end);
        d->used-=end-pos;
        for(unsigned i=0;i<count;i++) if(i!=index) {
            unsigned off=d->offset[i];
            d->offset[i-(i>index)]=off>pos?off-(end-pos):off;
        }
        if(c->checked==index+1) c->checked=0;
        else if(c->checked>index+1) c->checked--;
        d->count--;
        if(d->top&&d->top>=d->count) d->top--;
        n->dirty=1;
        return d->count;
    }
    if(msg==0x405) {directory_reset(n,c);return 0;}
    if(msg==0x40c) return count;
    if(msg==0x409) return c->checked?c->checked-1:65535;
    if(msg==0x407) {
        if(index==65535) {c->checked=0;n->dirty=1;return 65535;}
        if(index>=count) return 65535;
        c->checked=index+1;n->dirty=1;
        unsigned rows=c->box.h>15?(c->box.h-2)/13:1;
        if(index<d->top) d->top=index;
        if(index>=d->top+rows) d->top=index-rows+1;
        return index;
    }
    if(index>=count) return 65535;
    if(msg==0x40a||msg==0x40b) {
        const char *row=list_row(d,index);
        unsigned len=0;while(row[len]) len++;
        if(msg==0x40a) {
            unsigned addr=mapped(p,dest,len+1,1);
            if(!addr) return 65535;
            memcpy(p->ram+addr,row,len+1);
        }
        return len;
    }
    return 65535;
}
static unsigned directory_dialog(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    int select=api==W_DLGDIRSELECT;
    unsigned parent=word(p,a+(select?6:10)),id=word(p,a+(select?0:4));
    unsigned child=control_id(n,parent,id);
    if(!child) return 0;
    WControl *c=n->control+child-BUTTON;
    if(c->edit!=6) return 0;
    WDirectory *d=directory_rows(n,c);
    if(select) {
        if(!d||!c->checked||c->checked>d->count) return 0;
        const char *row=list_row(d,c->checked-1);
        if(!*row) return 0;
        char temp[16]={0};
        if(*row=='[') {
            if(row[1]=='-'&&row[2]&&row[3]=='-'&&row[4]==']') {temp[0]=row[2];temp[1]=':';}
            else {
                unsigned i=0;
                while(i<13&&row[i+1]&&row[i+1]!=']') {temp[i]=row[i+1];i++;}
                temp[i]='\\';
            }
        }
        return copy_out(p,farval(p,a+2),*temp?temp:row,16)&&*temp;
    }
    char spec[64];
    unsigned flags=word(p,a),label=word(p,a+2),title=label?control_id(n,parent,label):0;
    if(!p->vol||(flags&~0xc010u)||checked_string(p,a+6,spec,sizeof spec)<0) return 0;
    const char *pattern=spec;
    unsigned drive=p->drive,folder=p->folder;
    if(*pattern&&pattern[1]==':') {drive=upper(*pattern)-'A';pattern+=2;folder=0;}
    if(drive>3||!p->vol[drive].format) return 0;
    if(*pattern=='\\'||*pattern=='/') {pattern++;folder=0;}
    for(const char *s=pattern;*s;s++) if(*s=='\\'||*s=='/'||*s==':') return 0;
    if(!*pattern) pattern="*.*";
    if(title&&folder) return 0;
    Entry items[MAX_FILES];
    int count=list(p->vol+drive,folder,items);
    if(count<0||count>MAX_FILES) return 0;
    if(!d&&!(d=list_create(p,c))) return 0;
    d->used=0;
    d->count=d->top=c->checked=0;
    for(int i=0;i<count;i++) {
        Entry *item=items+i;
        if(item->folder?!!(flags&16):(!(flags&0x8000)&&directory_match(pattern,item->name)))
            directory_add(d,item->name,item->folder);
    }
    if(flags&0x4000) for(int k=0;k<4;k++) if(p->vol[k].format) {
        char name[]="-A-";name[1]+=k;directory_add(d,name,1);
    }
    if(title) {
        char path[]="A:\\";path[0]+=drive;
        memcpy(window_text(n,title),path,sizeof path);
    }
    n->dirty=1;return 1;
}
