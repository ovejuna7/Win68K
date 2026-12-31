/* Object metadata lives in the Windows side of the DOS I/O scratch
   union. No pointer to guest storage is retained in an object. */
static unsigned queue_call(PC *p,unsigned api,unsigned a,unsigned bytes) {
    unsigned id=word(p,a+bytes-2),v=word(p,a);
    if(api==W_CREATEPQ) {
        if(!id||id>128) return 65535;
        for(int i=0;i<4;i++) if(!p->queue[i].capacity) {
            p->queue[i].capacity=id;return 0x500+i;
        }
        return 65535;
    }
    if(id<0x500||id>=0x504) return 65535;
    WPQ *q=&p->queue[id-0x500];
    if(!q->capacity) return 65535;
    switch(api) {
    case W_DELETEPQ:q->used=q->capacity=0;return 1;
    case W_SIZEPQ:
        if(q->capacity+v>128) return 65535;
        q->capacity+=v;return q->capacity;
    case W_INSERTPQ:{
        if(q->used==q->capacity) return 65535;
        unsigned j=q->used++;
        while(j&&q->key[j-1]>v) {q->key[j]=q->key[j-1];q->tag[j]=q->tag[j-1];j--;}
        q->tag[j]=word(p,a+2);q->key[j]=v;return 1;
    }
    default:
        if(!q->used) return 65535;
        v=q->tag[0];
        if(api==W_EXTRACTPQ) {
            q->used--;
            for(unsigned j=0;j<q->used;j++) {q->tag[j]=q->tag[j+1];q->key[j]=q->key[j+1];}
        }
        return v;
    }
}
static unsigned point_out(PC *p,unsigned a,int x,int y) {
    unsigned b=ptr(p,a,4,1);
    if(!b) return 0;
    putw16(p,b,x);putw16(p,b+2,y);return 1;
}
static unsigned object_call(PC *p,unsigned api,unsigned a,unsigned bytes) {
    NE *n=&p->ne;
    unsigned h=word(p,a+bytes-2),v=word(p,a),b=0;
    WObject *o=object(n,h);
    WDC *d=lookup_dc(n,h);
    if(api>=W_CREATEPQ&&api<=W_DELETEPQ) return queue_call(p,api,a,bytes);
    switch(api) {
    case W_ISGDIOBJECT:return obj_type(n,h)!=0;
    case W_UNREALIZEOBJECT:return obj_type(n,h)==BRUSH;
    case W_CREATEPENINDIRECT:case W_CREATEBRUSHINDIRECT:case W_CREATEFONTINDIRECT:
    case W_CREATEBITMAPINDIRECT:{
        unsigned type=api==W_CREATEPENINDIRECT?PEN:api==W_CREATEBRUSHINDIRECT?BRUSH:api==W_CREATEFONTINDIRECT?FONT:BITMAP;
        unsigned size=type==PEN?10:type==BRUSH?8:type==FONT?50:14;
        b=ptr(p,a,size,0);if(!b) return 0;
        WObject temp={.type=type};
        if(type==BITMAP) {
            if(word(p,b+8)!=257) return 0;
            temp.box=(Box){0,0,word(p,b+2),word(p,b+4)};
        } else if(type==PEN||type==BRUSH) {
            temp.color=farval(p,b+(type==PEN?6:2));
            if(type==BRUSH&&word(p,b)==2) {
                if(word(p,b+6)>5) return 0;
                temp.hatch=word(p,b+6)+1;
            }
        }
        unsigned id=create_object(n,temp);
        if(!id) return 0;
        WObject *obj=object(n,id);
        if(type==BITMAP&&farval(p,b+10)) {
            unsigned bits=ptr(p,b+10,obj->bytes,0);
            if(!bits) {*obj=(WObject){0};return 0;}
            ddb_copy(bitmap_data(n,obj->base),p->ram+bits,obj->bytes);
        }
        memcpy(p->attributes[id-0x200],p->ram+b,size);
        return id;
    }
    case W_GETOBJECT:{
        if(h>=0x600&&h<0x603&&p->entries[h-0x600]) {
            if(!farval(p,a)) return 2;
            if(word(p,a+4)<2||!(b=ptr(p,a,2,1))) return 0;
            putw16(p,b,p->entries[h-0x600]);return 2;
        }
        if(!o||!o->type) return 0;
        unsigned size=o->type==BITMAP?14:o->type==PEN?10:o->type==BRUSH?8:o->type==FONT?50:0;
        if(!size||word(p,a+4)<size) return 0;
        b=ptr(p,a,size,1);if(!b) return 0;
        memset(p->ram+b,0,size);
        if(o->type==BITMAP) {
            putw16(p,b+2,o->box.w);putw16(p,b+4,o->box.h);
            putw16(p,b+6,2*((o->box.w+15)/16));putw16(p,b+8,257);
        } else if(o->type==FONT) memcpy(p->ram+b,p->attributes[h-0x200],size);
        else {
            unsigned pos=b+(o->type==PEN?6:2);
            putw16(p,pos,o->color);putw16(p,pos+2,o->color>>16);
            if(o->type==BRUSH&&o->hatch) {putw16(p,b,2);putw16(p,b+6,o->hatch-1);}
            if(o->type==PEN) putw16(p,b+2,1);
        }
        return size;
    }
    case W_GETBITMAPBITS:case W_SETBITMAPBITS:{
        if(!o||o->type!=BITMAP) return 0;
        unsigned size=farval(p,a+4);
        if(size>o->bytes) size=o->bytes;
        b=ptr(p,a,size,api==W_GETBITMAPBITS);if(!b) return 0;
        if(api==W_GETBITMAPBITS) ddb_copy(p->ram+b,bitmap_data(n,o->base),size);
        else ddb_copy(bitmap_data(n,o->base),p->ram+b,size);
        return size;
    }
    case W_GETBITMAPDIMENSION:case W_GETBITMAPDIMENSIONEX:case W_SETBITMAPDIMENSION:case W_SETBITMAPDIMENSIONEX:{
        if(!o||o->type!=BITMAP) return 0;
        int ex=api==W_GETBITMAPDIMENSIONEX||api==W_SETBITMAPDIMENSIONEX;
        unsigned prev=o->color;
        if(ex&&farval(p,a)&&!point_out(p,a,prev,prev>>16)) return 0;
        if(api==W_SETBITMAPDIMENSION||api==W_SETBITMAPDIMENSIONEX)
            o->color=pack(word(p,a+bytes-4),word(p,a+bytes-6));
        return ex?1:prev;
    }
    case W_CREATEPATTERNBRUSH:{
        if(!o||o->type!=BITMAP||o->box.w<8||o->box.h<8) return 0;
        unsigned id=create_object(n,(WObject){.type=BRUSH,.hatch=7});
        if(!id) return 0;
        for(int j=0;j<8;j++) n->patterns[id-0x200][j]=bitmap_data(n,o->base)[j*((o->box.w+15)/16)*2];
        return id;
    }
    case W_COMBINERGN:{
        WObject *x=object(n,word(p,a+4)),*y=object(n,word(p,a+2));
        if(!o||o->type!=REGION||!x||x->type!=REGION) return 0;
        if(v==5) o->box=x->box;
        else if(v==1&&y&&y->type==REGION) {
            Box u=x->box,t=y->box;
            WRect z=overlap((WRect){u.x,u.y,u.x+u.w,u.y+u.h},(WRect){t.x,t.y,t.x+t.w,t.y+t.h});
            o->box=(Box){z.x,z.y,z.r-z.x,z.b-z.y};
        } else return 0;
        return o->box.w>0&&o->box.h>0?2:1;
    }
    default:break;
    }
    if(!d) return 0;
    switch(api) {
    case W_CREATEDISCARDABLEBITMAP:
        return create_object(n,(WObject){.type=BITMAP,.box={0,0,word(p,a+2),v}});
    case W_GETNEARESTCOLOR:return dark(farval(p,a))?0:0xffffff;
    case W_GETDCORG:return d==n->dc?pack(n->window.x+4,n->window.y+20+(n->menu?16:0)):0;
    case W_GETBRUSHORGEX:return point_out(p,a,d->bx,d->by);
    case W_GETASPECTRATIOFILTER:return pack(1,1);
    case W_GETASPECTRATIOFILTEREX:return point_out(p,a,1,1);
    case W_GETTEXTFACE:{
        char name[33]="System";
        if(object(n,d->font)) {
            memcpy(name,p->attributes[d->font-0x200]+18,32);name[32]=0;
        }
        return copy_out(p,farval(p,a),name,word(p,a+4));
    }
    case W_GETCHARWIDTH:{
        unsigned from=word(p,a+6),to=word(p,a+4);
        if(to<from||to>255) return 0;
        b=ptr(p,a,2*(to+1-from),1);if(!b) return 0;
        for(unsigned j=from;j<=to;j++) putw16(p,b+(j-from)*2,8);
        return 1;
    }
    case W_GETCLIPRGN:
        /* GDI.173 takes a single HDC. Return a reusable snapshot local to
           this task. A subsequent call refreshes it without consuming a slot. */
        if(!n->clip_snapshot) n->clip_snapshot=create_object(n,(WObject){.type=REGION});
        o=object(n,n->clip_snapshot);
        if(!o) return 0;
        o->box=d->clip;
        return n->clip_snapshot;
    case W_FRAMERGN:{
        o=object(n,word(p,a+6));
        unsigned brush=word(p,a+4);
        int x=(int16_t)word(p,a+2),y=(int16_t)v;
        if(!o||o->type!=REGION||obj_type(n,brush)!=BRUSH||x<=0||y<=0) return 0;
        Box r=o->box;
        unsigned old=d->brush;
        d->brush=brush;
        int ok;
        if(2*x>=r.w||2*y>=r.h) ok=blit(n,d,r,0,(Box){0},0xf0);
        else {
            Box sides[]={{r.x,r.y,r.w,y},{r.x,r.y+r.h-y,r.w,y},
                         {r.x,r.y+y,x,r.h-2*y},{r.x+r.w-x,r.y+y,x,r.h-2*y}};
            ok=1;
            for(unsigned i=0;i<4;i++) ok&=blit(n,d,sides[i],0,(Box){0},0xf0);
        }
        d->brush=old;
        return ok;
    }
    case W_SELECTCLIPRGN:case W_FILLRGN:case W_INVERTRGN:case W_PAINTRGN:{
        if(api==W_SELECTCLIPRGN&&!v) {d->clip=device(n,d);return 2;}
        o=object(n,word(p,a+bytes-4));
        if(!o||o->type!=REGION) return 0;
        if(api==W_SELECTCLIPRGN) {d->clip=o->box;return o->box.w&&o->box.h?2:1;}
        unsigned brush=d->brush;
        if(api==W_FILLRGN) d->brush=v;
        unsigned ok=blit(n,d,o->box,0,(Box){0},api==W_INVERTRGN?0x55:0xf0);
        d->brush=brush;return ok;
    }
    case W_SETWINDOWEXTEX:case W_SETVIEWPORTEXTEX:case W_SCALEWINDOWEXT:case W_SCALEVIEWPORTEXT:
    case W_SCALEWINDOWEXTEX:case W_SCALEVIEWPORTEXTEX:{
        int win=api==W_SETWINDOWEXTEX||api==W_SCALEWINDOWEXT||api==W_SCALEWINDOWEXTEX;
        int ex=api!=W_SCALEWINDOWEXT&&api!=W_SCALEVIEWPORTEXT;
        int16_t *x=win?&d->ww:&d->vw,*y=win?&d->wh:&d->vh;
        int u=(int16_t)word(p,a+bytes-4),t=(int16_t)word(p,a+bytes-6);
        if(api!=W_SETWINDOWEXTEX&&api!=W_SETVIEWPORTEXTEX) {
            int den=(int16_t)word(p,a+bytes-10);
            if(!t||!den) return 0;
            u=*x*u/t;t=*y*(int16_t)word(p,a+bytes-8)/den;
        }
        if(!u||!t||u!=(int16_t)u||t!=(int16_t)t) return 0;
        if(ex&&farval(p,a)&&!point_out(p,a,*x,*y)) return 0;
        unsigned prev=pack(*x,*y);*x=u;*y=t;return ex?1:prev;
    }
    default:fault(p,BAD_API,ne_imports[api].ordinal);return 0;
    }
}
/* Logical palettes remain independent of the one-bit presenter. */
static unsigned palette_call(PC *p,unsigned api,unsigned a,unsigned bytes) {
    NE *n=&p->ne;
    unsigned h=word(p,a+bytes-2),v=word(p,a);
    if(api==W_CREATEPALETTE) {
        unsigned b=ptr(p,a,4,0);if(!b||word(p,b)!=0x300) return 0;
        unsigned count=word(p,b+2);
        if(!count||count>256||!ptr(p,a,4+count*4,0)) return 0;
        for(unsigned i=0;i<3;i++) if(!p->entries[i]) {
            p->entries[i]=count;move_bytes(p->palette_data[i],p->ram+b+4,4*count);
            return 0x600+i;
        }
        return 0;
    }
    if(api==W_SELECTPALETTE||api==W_REALIZEPALETTE) {
        WDC *d=lookup_dc(n,h);
        if(!d) return 0;
        if(api==W_REALIZEPALETTE) return d->palette>=0x600?p->entries[d->palette-0x600]:0;
        unsigned id=word(p,a+2);
        if(id!=0x10f&&(id<0x600||id>=0x603||!p->entries[id-0x600])) return 0;
        unsigned old=d->palette;d->palette=id;
        return old?old:0x10f;
    }
    unsigned slot=h-0x600;
    if(slot>=3||!p->entries[slot]) return 0;
    uint8_t *data=p->palette_data[slot];
    if(api==W_DELETEOBJECT) {
        for(unsigned i=0;i<NE_DCS;i++) if(((n->dc_live>>i&1)&&n->dc[i].palette==h)||
            ((n->dc_saved>>i&1)&&n->saved[i].palette==h)) return 0;
        p->entries[slot]=0;return 1;
    }
    if(api==W_RESIZEPALETTE) {
        if(!v||v>256) return 0;
        unsigned before=p->entries[slot];if(v>before) memset(data+4*before,0,4*(v-before));
        p->entries[slot]=v;return 1;
    }
    if(api==W_GETNEARESTPALETTEINDEX) {
        unsigned best=~0u,index=0;
        for(unsigned i=0;i<p->entries[slot];i++) {
            unsigned score=0;
            for(int j=0;j<3;j++) {
                int delta=p->ram[a+j]-data[4*i+j];score+=delta*delta;
            }
            if(score<best) {best=score;index=i;}
        }
        return index;
    }
    unsigned start=word(p,a+6),count=word(p,a+4);
    if(start>=p->entries[slot]) return 0;
    if(count+start>p->entries[slot]) count=p->entries[slot]-start;
    if(!farval(p,a)&&api==W_GETPALETTEENTRIES) return p->entries[slot];
    unsigned b=ptr(p,a,4*count,api==W_GETPALETTEENTRIES);if(!b) return 0;
    if(api==W_GETPALETTEENTRIES) move_bytes(p->ram+b,data+4*start,count*4);
    else move_bytes(data+4*start,p->ram+b,count*4);
    return count;
}
static unsigned polygon_call(PC *p,unsigned api,unsigned a,unsigned bytes) {
    NE *n=&p->ne;WDC *d=lookup_dc(n,word(p,a+bytes-2));if(!d) return 0;
    unsigned count=word(p,a),groups=api==W_POLYPOLYGON?count:1;
    if(!groups||groups>32) return 0;
    unsigned sizes=api==W_POLYPOLYGON?ptr(p,a+2,groups*2,0):0;
    if(p->stop) return 0;
    unsigned total=0;
    for(unsigned i=0;i<groups;i++) {
        unsigned k=sizes?word(p,sizes+2*i):count;
        if(k<3||k>128||total+k>512) return 0;
        total+=k;
    }
    unsigned b=ptr(p,a+bytes-6,4*total,0);
    if(!b) return 0;
    for(unsigned g=0;g<groups;g++) {
        unsigned k=sizes?word(p,sizes+2*g):count;
        int x[129],y[129],hits[128],top=1024,bottom=0;
        int dx=d->vx-d->wx,dy=d->vy-d->wy;
        for(unsigned j=0;j<k;j++,b+=4) {
            x[j]=(int16_t)word(p,b)+dx;y[j]=(int16_t)word(p,b+2)+dy;
            if(x[j]<-4096||x[j]>4096||y[j]<-4096||y[j]>4096) return 0;
            top=smaller(top,y[j]);bottom=larger(bottom,y[j]);
        }
        x[k]=x[0];y[k]=y[0];
        if(d->brush!=0x105) for(int row=larger(0,top);row<smaller(bottom,device(n,d).h);row++) {
            int used=0;
            for(unsigned j=0;j<k;j++) if((y[j]>row)!=(y[j+1]>row)) {
                int hit=x[j]+(row-y[j])*(x[j+1]-x[j])/(y[j+1]-y[j]);
                int i=used++;
                while(i&&hits[i-1]>hit) {hits[i]=hits[i-1];i--;}
                hits[i]=hit;
            }
            for(int i=1;i<used;i+=2)
                for(int col=larger(0,hits[i-1]);col<smaller(hits[i],device(n,d).w);col++)
                    pixel(n,d,col,row,pattern(n,d->brush,col,row));
        }
        for(unsigned j=0;j<k;j++) draw_line(n,d,x[j]-dx,y[j]-dy,x[j+1]-dx,y[j+1]-dy);
    }
    return 1;
}

/* BI_RGB 1-bpp DIBs. Windows pads scanlines to DWORDs, the selected
   memory bitmap pads to WORDs. All output is in guest byte order. */
static int dib_header(PC *p,unsigned base,unsigned w,unsigned h) {
    return base&&farval(p,base)==40&&farval(p,base+4)==w&&farval(p,base+8)==h&&
        w&&h&&w<=1024&&h<=1024&&word(p,base+12)==1&&word(p,base+14)==1&&!farval(p,base+16);
}
static void dib_rows(PC *p,WObject *o,unsigned invert,unsigned bits,unsigned first,unsigned count,int get) {
    unsigned w=o->box.w,stride=((w+31)/32)*4,row=((w+15)/16)*2;
    invert=invert?255:0;
    for(unsigned j=0;j<count;j++) {
        uint8_t *data=p->ram+bits+j*stride;
        uint8_t *pixels=bitmap_data(&p->ne,o->base)+(o->box.h-1-first-j)*row;
        if(get) memset(data,0,stride);
        for(unsigned i=0;i<(w+7)/8;i++) {
            if(get) data[i]=pixels[i]^invert;
            else pixels[i]=data[i]^invert;
        }
    }
}
/* Convert a checked, bottom-up indexed DIB band to the current device. */
static void indexed_band(NE *n,WDC *dc,Box dst,const uint8_t *bits,unsigned stride,
                         unsigned depth,const uint8_t *palette,unsigned entry_bytes,unsigned x,unsigned y) {
    Box clip=intersect(intersect(dst,dc->clip),device(n,dc));
    unsigned mask=(1u<<depth)-1;
    for(int row=0;row<clip.h;row++) {
        const uint8_t *src=bits+(y-(clip.y-dst.y+row))*stride;
        for(int col=0;col<clip.w;col++) {
            unsigned bit=(x+clip.x-dst.x+col)*depth;
            unsigned index=(src[bit/8]>>(8-depth-(bit&7)))&mask;
            const uint8_t *rgb=palette+index*entry_bytes;
            pixel(n,dc,clip.x+col,clip.y+row,rgb[0]+2*rgb[1]+rgb[2]<512);
        }
    }
}
static unsigned dib_device(PC *p,unsigned a) {
    NE *n=&p->ne;
    WDC *d=lookup_dc(n,word(p,a+26));
    unsigned info=farval(p,a+2),head=mapped(p,info,40,0);
    if(!d||d==n->dc+1||word(p,a)||!head||farval(p,head)!=40||
       word(p,head+12)!=1||farval(p,head+16)) return 0;
    unsigned w=farval(p,head+4),h=farval(p,head+8),depth=word(p,head+14);
    if(!w||!h||w>32767||h>32767||(depth!=1&&depth!=4&&depth!=8)) return 0;
    unsigned colors=1u<<depth,stride=(w*depth+31)/32*4;
    if(!mapped(p,info,40+4*colors,0)||(farval(p,head+32)&&farval(p,head+32)!=colors)) return 0;
    unsigned count=word(p,a+10),first=word(p,a+12),y=word(p,a+14),x=word(p,a+16);
    unsigned height=word(p,a+18),width=word(p,a+20);
    if(!count||first+count>h||x+width>w||y+height>h||!width||!height) return 0;
    unsigned bits=mapped(p,farval(p,a+6),count*stride,0);
    if(!bits) return 0;
    unsigned bottom=larger(first,y),top=smaller(first+count,y+height);
    if(bottom>=top) return 0;
    Box out={(int16_t)word(p,a+24)+d->vx-d->wx,(int16_t)word(p,a+22)+d->vy-d->wy+(int)(y+height-top),
             width,top-bottom};
    indexed_band(n,d,out,p->ram+bits,stride,depth,p->ram+head+40,4,x,top-first-1);
    return top-bottom;
}
static unsigned dib_call(PC *p,unsigned api,unsigned a) {
    NE *n=&p->ne;
    unsigned header=0,info=0,bits=0,size=0;
    if(api==W_GETDIBITS||api==W_SETDIBITS) {
        WObject *o=object(n,word(p,a+14));
        unsigned count=word(p,a+10),first=word(p,a+12);
        int get=api==W_GETDIBITS;
        unsigned indexed=word(p,a);
        WDC *dc=lookup_dc(n,word(p,a+16));
        if(!o||o->type!=BITMAP||indexed>1||(indexed&&get)||!dc) return 0;
        unsigned w=o->box.w,h=o->box.h,stride=((w+31)/32)*4;
        if(first>=h||!count) return 0;
        if(count>h-first) count=h-first;
        info=mapped(p,farval(p,a+2),40,get);
        if(!info||farval(p,info)!=40) return 0;
        if(get&&!word(p,info+14)&&!farval(p,a+6)) {
            memset(p->ram+info+4,0,36);
            putw16(p,info+4,w);putw16(p,info+8,h);
            putw16(p,info+12,1);putw16(p,info+14,1);putw16(p,info+20,stride*h);
            return h;
        }
        if(!mapped(p,farval(p,a+2),indexed?44:48,get)||!dib_header(p,info,w,h)) return 0;
        if(get) {
            memset(p->ram+info+40,0,8);memset(p->ram+info+44,255,3);
            if(!farval(p,a+6)) return h;
        }
        bits=mapped(p,farval(p,a+6),stride*count,get);
        if(!bits) return 0;
        int invert=dark(farval(p,info+40));
        if(indexed) {
            unsigned pal=dc->palette-0x600,indices[2]={word(p,info+40),word(p,info+42)};
            if(pal>=3||indices[0]>=p->entries[pal]||indices[1]>=p->entries[pal]) return 0;
            int shade[2];
            for(int i=0;i<2;i++) {
                uint8_t *rgb=p->palette_data[pal]+4*indices[i];
                shade[i]=dark(rgb[0]|rgb[1]<<8|rgb[2]<<16);
            }
            if(shade[0]==shade[1]) {
                for(unsigned j=0;j<count;j++)
                    memset(bitmap_data(n,o->base)+(h-first-j-1)*((w+15)/16*2),shade[0]?255:0,(w+7)/8);
                return count;
            }
            invert=shade[0];
        }
        dib_rows(p,o,invert,bits,first,count,get);
        return count;
    }
    int init=1;
    if(api==W_LOADBITMAP) {
        if(!word(p,a+4)) {
            /* Original 16x16 MSB-first system arrows, up/down/right/left. */
            unsigned id=farval(p,a),dir;
            if(id>=32762&&id<=32765) dir=32765-id;
            else if(id>=32750&&id<=32753) dir=32753-id;
            else return 0;
            unsigned handle=create_object(n,(WObject){.type=BITMAP,.box={0,0,16,16}});
            if(!handle) return 0;
            uint8_t *bits=bitmap_data(n,object(n,handle)->base);
            for(unsigned row=0;row<6;row++) for(unsigned i=7-row;i<=8+row;i++) {
                unsigned axis=(dir==0||dir==3)?row+5:10-row;
                unsigned x=dir<2?i:axis,y=dir<2?axis:i;
                bits[2*y+(x>>3)]|=128>>(x&7);
            }
            return handle;
        }
        unsigned r=find_res(p,2,farval(p,a));
        if(!r||n->res[r-1].size<48) return 0;
        info=header=ne_materialize(p,r-1);size=n->res[r-1].size;
        if(!header) return 0;
        /* BITMAPCOREHEADER uses 16-bit dimensions and RGB triples. */
        if(farval(p,header)==12) {
            unsigned width=word(p,header+4),height=word(p,header+6),depth=word(p,header+10);
            if(word(p,header+8)!=1||!width||!height||width>1024||height>1024||
               (depth!=1&&depth!=4&&depth!=8)) return 0;
            unsigned data=12+3*(1u<<depth),stride=((width*depth+31)/32)*4;
            if(data+stride*height>size) return 0;
            Box box={0,0,width,height};
            unsigned id=create_object(n,(WObject){.type=BITMAP,.box=box});
            if(!id) return 0;
            WDC dc=default_dc();dc.bitmap=id;dc.clip=box;
            indexed_band(n,&dc,box,p->ram+header+data,stride,depth,p->ram+header+12,3,0,height-1);
            return id;
        }
    } else if(api==W_CREATEDIBPATTERNBRUSH) {
        if(word(p,a)) return 0;
        info=header=ne_map(p,word(p,a+2),0,48,0);
    } else {
        if(word(p,a)||!lookup_dc(n,word(p,a+18))) return 0;
        header=mapped(p,farval(p,a+14),40,0);
        init=!!(farval(p,a+10)&4);
        if(init) info=mapped(p,farval(p,a+2),48,0);
    }
    if(!header) return 0;
    unsigned w=farval(p,header+4),h=farval(p,header+8);
    unsigned depth=word(p,header+14);
    if((depth==4||depth==8)&&init&&(api==W_CREATEDIBITMAP||api==W_LOADBITMAP)) {
        unsigned colors=1u<<depth,table=40+colors*4;
        if(!info||!w||!h||w>1024||h>1024||farval(p,header)!=40||
           word(p,header+12)!=1||farval(p,header+16)||farval(p,info)!=40||
           farval(p,info+4)!=w||farval(p,info+8)!=h||word(p,info+12)!=1||
           word(p,info+14)!=depth||farval(p,info+16)||
           (farval(p,info+32)&&farval(p,info+32)!=colors)) return 0;
        unsigned stride=((w*depth+31)/32)*4;
        if(api==W_LOADBITMAP) {
            if(size<table+stride*h) return 0;
            bits=header+table;
        } else {
            if(!mapped(p,farval(p,a+2),table,0)) return 0;
            bits=mapped(p,farval(p,a+6),stride*h,0);
            if(!bits) return 0;
        }
        Box box={0,0,w,h};
        unsigned id=create_object(n,(WObject){.type=BITMAP,.box=box});
        if(!id) return 0;
        WDC dc=default_dc();dc.bitmap=id;dc.clip=box;
        indexed_band(n,&dc,box,p->ram+bits,stride,depth,p->ram+info+40,4,0,h-1);
        return id;
    }
    if(!dib_header(p,header,w,h)) return 0;
    unsigned span=((w+31)/32)*4*h;
    if(init) {
        if(!dib_header(p,info,w,h)) return 0;
        if(api==W_CREATEDIBITMAP) bits=mapped(p,farval(p,a+6),span,0);
        else if(size>=48+span||(api==W_CREATEDIBPATTERNBRUSH&&ne_map(p,word(p,a+2),0,48+span,0))) bits=info+48;
        if(!bits) return 0;
    }
    if(api==W_CREATEDIBPATTERNBRUSH) {
        if(w<8||h<8) return 0;
        unsigned id=create_object(n,(WObject){.type=BRUSH,.hatch=7});
        if(id) for(unsigned i=0;i<8;i++) n->patterns[id-0x200][i]=
            p->ram[bits+(h-1-i)*(span/h)]^(dark(farval(p,info+40))?255:0);
        return id;
    }
    unsigned id=create_object(n,(WObject){.type=BITMAP,.box={0,0,w,h}});
    if(id&&init) dib_rows(p,object(n,id),dark(farval(p,info+40)),bits,0,h,0);
    return id;
}
