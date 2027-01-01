/* The baseline keyboard and text services use single-byte ASCII. */
static unsigned next_char(PC *p,unsigned farptr,unsigned i,int write) {
    return ne_address(p,farptr>>16,(uint16_t)farptr+i,1,write);
}
static int fold(int c,int lower) {
    return lower?(c>='A'&&c<='Z'?c+32:c):(c>='a'&&c<='z'?c-32:c);
}
static unsigned string_call(PC *p,unsigned api,unsigned a) {
    unsigned src=farval(p,a),dst=0,cap=65536;
    if(api>=W_ISCHARALPHA&&api<=W_ISCHARLOWER) {
        int c=src&255,up=c>='A'&&c<='Z',low=c>='a'&&c<='z';
        return api==W_ISCHARUPPER?up:api==W_ISCHARLOWER?low:up||low||(api==W_ISCHARALPHANUMERIC&&c>='0'&&c<='9');
    }
    if(api==W_ANSINEXT) return src+!!p->ram[next_char(p,src,0,0)];
    if(api==W_ANSIPREV) return src-(src>farval(p,a+4));
    if(api==W_ANSIUPPER||api==W_ANSILOWER||api==W_ANSIUPPERBUFF||api==W_ANSILOWERBUFF) {
        int buffer=api==W_ANSIUPPERBUFF||api==W_ANSILOWERBUFF;
        int lower=api==W_ANSILOWER||api==W_ANSILOWERBUFF;
        if(buffer) {
            if(word(p,a)) cap=word(p,a);
            src=farval(p,a+2);
        } else if(!(src>>16)) return fold(src&255,lower);
        for(unsigned i=0;i<cap;i++) {
            unsigned b=next_char(p,src,i,1);
            if(!b) return 0;
            if(!buffer&&!p->ram[b]) break;
            p->ram[b]=fold(p->ram[b],lower);
        }
        return buffer?(uint16_t)cap:src;
    }
    if(api==W_LSTRCMP||api==W_LSTRCMPI) {
        dst=farval(p,a+4);
        for(unsigned i=0;i<65536;i++) {
            int x=p->ram[next_char(p,dst,i,0)],y=p->ram[next_char(p,src,i,0)];
            if(api==W_LSTRCMPI) {x=fold(x,0);y=fold(y,0);}
            if(x!=y||!x||p->stop) return (uint16_t)(x-y);
        }
        return 0;
    }
    if(api==W_LSTRCPYN) {cap=word(p,a);src=farval(p,a+2);a+=2;}
    dst=farval(p,a+4);
    unsigned pos=0;
    if(api==W_LSTRCAT) while(p->ram[next_char(p,dst,pos,0)]&&!p->stop) pos++;
    for(unsigned i=0;i<cap;i++) {
        unsigned ch=i+1==cap&&api==W_LSTRCPYN?0:p->ram[next_char(p,src,i,0)];
        unsigned b=next_char(p,dst,pos+i,1);
        if(p->stop||!b) return 0;
        p->ram[b]=ch;
        if(!ch) break;
    }
    return dst;
}
static unsigned atom_id(NE *n,const char *name,int find) {
    int slot=-1;
    for(int i=0;i<24;i++) {
        if(!n->atoms[i].refs) {if(slot<0) slot=i;continue;}
        if(!compare(name,n->atoms[i].name)) {
            if(!find&&n->atoms[i].refs<65535) n->atoms[i].refs++;
            return 0xc000+i;
        }
    }
    if(find||slot<0) return 0;
    for(int j=0;(n->atoms[slot].name[j]=name[j])!=0;j++) {}
    n->atoms[slot].refs=1;return 0xc000+slot;
}
static unsigned atom_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned atom=word(p,a);
    if(api==W_INITATOMTABLE) return atom<=24;
    if(api==W_DELETEATOM||api==W_GLOBALDELETEATOM) {
        unsigned i=atom-0xc000;
        if(i>=24||!n->atoms[i].refs) return atom;
        n->atoms[i].refs--;return 0;
    }
    if(api==W_GETATOMNAME||api==W_GLOBALGETATOMNAME||api==W_GETCLIPBOARDFORMATNAME) {
        unsigned i=word(p,a+6)-0xc000;
        if(i>=24||!n->atoms[i].refs) return 0;
        return copy_out(p,farval(p,a+2),n->atoms[i].name,atom);
    }
    if(!word(p,a+2)) return atom<0xc000?atom:0;
    char name[48];
    if(string(p,a,name,sizeof name)<1) return 0;
    return atom_id(n,name,api==W_FINDATOM||api==W_GLOBALFINDATOM);
}
static unsigned prop_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned key=a+2*(api==W_SETPROP),id=word(p,key+4);
    char name[48]={0};
    unsigned atom=word(p,key+2)?0:word(p,key);
    if(!valid_window(n,id)||(!atom&&string(p,key,name,sizeof name)<=0)) return 0;
    int slot=-1;
    for(int i=0;i<12;i++) {
        if(!n->props[i].id) slot=i;
        else if(n->props[i].id==id&&n->props[i].atom==atom&&!compare(n->props[i].name,name)) {
            if(api==W_REMOVEPROP) n->props[i].id=0;
            if(api!=W_SETPROP) return n->props[i].value;
            slot=i;break;
        }
    }
    if(slot<0||api!=W_SETPROP) return 0;
    n->props[slot].id=id;n->props[slot].atom=atom;n->props[slot].value=word(p,a);
    for(int j=0;(n->props[slot].name[j]=name[j])!=0;j++) {}
    return 1;
}

/* Both the caller-cleaned entry and Pascal va_list entry walk bounded
   guest words. Stage the output so a fault cannot leave a partial string. */
static unsigned win_format(PC *p,unsigned dest,unsigned fmt,unsigned args,unsigned avail) {
    char output[1024],part[36];
    unsigned used=0;
    for(unsigned i=0;i<1024;i++) {
        unsigned c=p->ram[next_char(p,fmt,i,0)];
        if(p->stop) return 0;
        if(!c) {output[used]=0;return copy_out(p,dest,output,used+1);}
        if(used>=1023) return 0;
        if(c!='%') {output[used++]=c;continue;}
        c=p->ram[next_char(p,fmt,++i,0)];
        if(c=='%') {output[used++]='%';continue;}
        unsigned width=0,zero=c=='0';
        while(c>='0'&&c<='9') {
            width=width*10+c-'0';if(width>1023) return 0;
            c=p->ram[next_char(p,fmt,++i,0)];
        }
        int wide=c=='l';
        if(wide) c=p->ram[next_char(p,fmt,++i,0)];
        unsigned step=wide||c=='s'?4:2;
        if(step>avail||(uint16_t)args>65536-step) return 0;
        unsigned offset=mapped(p,args,step,0);
        if(!offset) return 0;
        unsigned x=step==4?farval(p,offset):word(p,offset);
        args+=step;avail-=step;
        if(c=='s') {
            for(;;) {
                unsigned b=next_char(p,x,0,0);
                if(!b) return 0;
                if(!p->ram[b]) break;
                if(used>=1023||(uint16_t)x==65535) return 0;
                output[used++]=p->ram[b];x++;
            }
            continue;
        }
        if(c=='c') {output[used++]=x;continue;}
        unsigned radix=c=='x'||c=='X'?16:10,len=0;
        if(radix==10&&c!='u'&&c!='d'&&c!='i') return 0;
        int neg=(c=='d'||c=='i')&&(wide?(int32_t)x<0:(int16_t)x<0);
        if(neg) x=wide?0u-x:(uint16_t)(0u-x);
        do {
            part[len++]=(c=='x'?"0123456789abcdef":"0123456789ABCDEF")[x%radix];x/=radix;
        } while(x);
        if(used+width>1023||used+len+neg>1023) return 0;
        if(neg&&zero) output[used++]='-';
        while(width>len+neg) {output[used++]=zero?'0':' ';width--;}
        if(neg&&!zero) output[used++]='-';
        while(len) output[used++]=part[--len];
    }
    return 0;
}
