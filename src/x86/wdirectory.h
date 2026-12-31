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
static void directory_add(WDirectory *d,const char *name,int folder) {
    char row[16]={0};
    unsigned i=0;
    if(folder) row[i++]='[';
    while(*name&&i<14) row[i++]=*name++;
    if(*name||d->count>=132) return;
    if(folder) row[i]=']';
    i=d->count++;
    while(i&&compare(d->row[i-1],row)>0) {
        memcpy(d->row[i],d->row[i-1],16);i--;
    }
    memcpy(d->row[i],row,16);
}
static unsigned directory_message(PC *p,WControl *c,unsigned msg,unsigned index,unsigned dest) {
    NE *n=&p->ne;
    WDirectory *d=directory_rows(n,c);
    unsigned count=d?d->count:0;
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
    if(msg==0x40a) {
        unsigned copied=copy_out(p,dest,d->row[index],16);
        return copied?copied:65535;
    }
    if(msg==0x40b) {
        unsigned len=0;while(d->row[index][len]) len++;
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
        const char *row=d->row[c->checked-1];
        char temp[16]={0};
        if(*row=='[') {
            if(row[1]=='-'&&row[3]=='-'&&row[4]==']') {temp[0]=row[2];temp[1]=':';}
            else {
                unsigned i=0;
                while(i<13&&row[i+1]!=']') {temp[i]=row[i+1];i++;}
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
    if(!d) {
        unsigned i=0;
        while(i<NE_BLOCKS&&n->global[i].handle) i++;
        if(i==NE_BLOCKS) return 0;
        unsigned pos=hole(p,0,sizeof *d,0);
        if(!pos) return 0;
        n->global[i]=(NEBlock){.handle=65535,.base=pos,.size=sizeof *d};
        c->extra[0]=i+1;
        d=directory_rows(n,c);
        if(!d) {n->global[i]=(NEBlock){0};c->extra[0]=0;return 0;}
    }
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
