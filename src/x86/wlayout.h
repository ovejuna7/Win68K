/* Bounded text layout for the fixed 8x16 logical system font. The shared
   retained runs are repainted by both shell and console window renderers. */
static int text_run(NE *n,int x,int y,const char *s,unsigned len) {
    if(n->runs>=12||len>=sizeof n->text) return 0;
    unsigned i=n->runs++;
    n->run[i].x=x;n->run[i].y=y;
    for(unsigned j=0;j<len;j++) n->run[i].text[j]=s[j];
    n->run[i].text[len]=0;n->dirty=1;
    return 1;
}
static unsigned layout_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    int draw=api==W_DRAWTEXT,measure=api==W_GETTABBEDTEXTEXTENT;
    unsigned at=a+(measure?0:2);
    int count=(int16_t)word(p,at+(draw?4:6));
    unsigned ref=farval(p,at+(draw?6:8));
    unsigned dc=word(p,a+(measure?12:draw?12:18));
    if(!lookup_dc(n,dc)||(!measure&&dc!=DC)||count>512||count< -1) return 0;
    unsigned length=0;
    if(count<0) {
        while(length<512) {
            unsigned src=next_char(p,ref,length,0);
            if(!src) return 0;
            if(!p->ram[src]) break;
            length++;
        }
        if(length==512) return 0;
    } else length=count;
    unsigned src=mapped(p,ref,length,0);
    if(!src||!length) return 0;
    unsigned flags=draw?word(p,a):0,tabs=draw?0:word(p,at+4);
    if(tabs>32) return 0;
    unsigned stops=tabs?mapped(p,farval(p,at),tabs*2,0):0;
    if(tabs&&!stops) return 0;
    int calc=draw&&(flags&1024),single=flags&32;
    WRect r=draw?read_rect(p,a+2):(WRect){0,0,32767,32767};
    if(!draw&&!measure) {r.x=(int16_t)word(p,a+16);r.y=(int16_t)word(p,a+14);}
    if(p->stop) return 0;
    int y=r.y,line=0,max_width=0;
    if(single&&(flags&4)) y+=(r.b-r.y-16)/2;
    else if(single&&(flags&8)) y=r.b-16;
    unsigned old=n->runs;
    for(unsigned i=0;i<length;) {
        char row[80];
        int chars=0,space=-1;
        unsigned after=i;
        while(i<length) {
            int c=p->ram[src+i++];
            if(draw&&!single&&(c==10||c==13)) {
                if(c==13&&i<length&&p->ram[src+i]==10) i++;
                break;
            }
            if(draw&&c=='&'&&!(flags&2048)&&i<length) c=p->ram[src+i++];
            if(c==9&&(!draw||(flags&64))) {
                int target=0,origin=draw||measure?0:(int16_t)word(p,a)-r.x;
                if(tabs>1) for(unsigned j=0;j<tabs;j++) {
                    int stop=origin+(int16_t)word(p,stops+j*2);
                    if(stop>chars*8) {target=stop;break;}
                }
                if(!target) {
                    int step=tabs==1?(int16_t)word(p,stops):64;
                    if(step<=0) goto fail;
                    target=origin+((chars*8-origin)/step+1)*step;
                }
                if(target>79*8) goto fail;
                while(chars*8<target) row[chars++]=' ';
                continue;
            }
            if(draw&&(flags&16)&&!single&&chars&&(chars+1)*8>r.r-r.x) {
                if(c!=' ') {
                    if(space>=0) {i=after;chars=space;}
                    else if(i>0) i--;
                }
                break;
            }
            if(chars>=79) goto fail;
            if(c==' ') {space=chars;after=i;}
            row[chars++]=c;
        }
        int width=chars*8,x=r.x;
        if(width>max_width) max_width=width;
        if(flags&1) x+=(r.r-r.x-width)/2;
        else if(flags&2) x=r.r-width;
        if(!calc&&!measure&&(!draw||y<r.b||(flags&256))) {
            if(!text_run(n,x,y,row,chars)) goto fail;
        }
        y+=16;line++;
    }
    if(calc) write_rect(p,a+2,(WRect){r.x,r.y,r.x+max_width,r.y+line*16});
    return draw?(unsigned)(line*16):pack(max_width,16);
fail:
    n->runs=old;return 0;
}

static unsigned class_value(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned width=api==W_GETCLASSWORD||api==W_SETCLASSWORD?2:4;
    int set=api==W_SETCLASSWORD||api==W_SETCLASSLONG;
    unsigned index=a+(set?width:0);
    int pos=(int16_t)word(p,index);
    if(word(p,index+2)!=WINDOW||!n->class_name[0]) return 0;
    if(pos<0) {
        if(pos< -26||pos+(int)width>0) return 0;
        if(set&&(pos== -18||pos== -20||pos== -24||pos== -22)) return 0;
    } else if(pos+width>n->cls[6]||pos+width>64) return 0;
    uint8_t *s=n->cls+(26+pos);
    unsigned old=0;
    for(unsigned i=0;i<width;i++) {
        old|=(unsigned)s[i]<<(8*i);
        if(set) s[i]=p->ram[a+i];
    }
    return old;
}

/* Handle ownership is local to this module. Stock resources are shared
   constants. Private copies must be destroyed individually. */
static unsigned image_handle(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned h=word(p,a);
    int icon=api==W_DESTROYICON||api==W_COPYICON||api==W_LOADICON;
    int load=api==CURSOR||api==W_LOADICON;
    int copy=api==W_COPYICON||api==W_COPYCURSOR;
    unsigned resource=0;
    if(load) {
        if(!word(p,a+4)) return h;
        resource=find_res(p,icon?14:12,farval(p,a));
        if(!resource) return 0;
    } else {
        if(copy&&h>=0x7f00&&h<0x8000) resource=h;
        else {
            unsigned i=h-0x900;
            if(i>=16||!n->image[i].resource||n->image[i].icon!=icon) return 0;
            if(!copy) {
                if(!icon&&(unsigned)n->cursor==h) return 0;
                n->image[i].resource=0;return 1;
            }
            resource=n->image[i].resource;
        }
    }
    for(unsigned i=0;i<16;i++) if(!n->image[i].resource) {
        n->image[i].resource=resource;n->image[i].icon=icon;return 0x900+i;
    }
    return 0;
}
