/* Bounded create-new operation. Publish both names in one root sector, last.
   Remount after any failure so speculative allocations never survive in RAM. */
enum { COPY_LIMIT=65536 };
static uint8_t spool[COPY_LIMIT];
static int name83(uint8_t *out,const char *s) {
    int i=0,ext=0;
    for(int j=0;j<11;j++) out[j]=' ';
    for(;*s;s++) {
        int c=upper(*s);
        if(c=='.' && i>0 && !ext && s[1]) { i=8; ext=1; continue; }
        if((i==8&&!ext)||i==11||!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-')) return 0;
        out[i++]=c;
    }
    return i!=0;
}
static int same(const uint8_t *a,const uint8_t *b,int n) {
    while(n--) if(*a++!=*b++) return 0;
    return 1;
}
static int store_data(Volume *v,uint8_t *record,unsigned start,unsigned size) {
    unsigned prev=0,written=0;
    little(record+24,0x5d21);
    little(record+28,size); little(record+30,size>>16);
    for(unsigned k=2;written<size;k++) {
        if(!valid(v,k)) return 0;
        if(link_at(v,k,0,0)) continue;
        if(!prev) little(record+26,k);
        else link_at(v,prev,1,k);
        link_at(v,k,1,65535); prev=k;
        for(unsigned i=0;i<v->unit&&written<size;i++) {
            uint8_t block[512]={0};
            unsigned amount=size-written<512?size-written:512;
            bytes(block,spool+start+written,amount);
            if(!sector(v,data_at(v,k)+i,block,1)) return 0;
            written+=amount;
        }
    }
    return 1;
}
static int flush_fat(Volume *v) {
    uint8_t b[512];
    for(unsigned i=0;i<v->blocks;i++) {
        uint8_t *data=v->fat+512*i;
        if(!sector(v,v->table+i,b,0)) return 0;
        if(!same(data,b,512) && (!sector(v,v->table+i,data,1) ||
            !sector(v,v->table+i+v->blocks,data,1))) return 0;
    }
    return 1;
}
static const char *create(Volume *v,const Entry *item,const char *name,int apple,int replace) {
    uint8_t records[64]={0},b[512];
    unsigned slot=0,where=0,old=0;
    if(!name83(records,name)) return "USE AN 8.3 NAME";
    records[11]=32;
    if(apple) {
        bytes(records+32,records,8); bytes(records+40,(const uint8_t *)"ADF",3);
        if(same(records,records+32,11)) return "RESERVED NAME";
        records[43]=34;
    }
    int end=0;
    for(unsigned i=0;i<v->rootlen&&!end;i++) {
        if(!sector(v,v->root+i,b,0)) return "READ ERROR";
        for(unsigned j=0;j<512;j+=32) {
            uint8_t *p=b+j;
            if(!*p || *p==229) {
                if(!where&&(!apple||(j<480&&(!p[32]||p[32]==229)))) { where=v->root+i; slot=j; }
                if(!*p && where) { end=1; break; }
            } else if(same(records,p,11)||(apple&&same(records+32,p,11))) {
                if(!replace||apple) return "FILE EXISTS";
                if((p[11]&31)||!same(records+8,(const uint8_t *)"TXT",3)) return "SAVE AS A NEW TXT FILE";
                old=le(p+26);where=v->root+i;slot=j;end=1;break;
            }
        }
    }
    if(!where) return "ROOT FULL";
    for(unsigned i=0;i<v->blocks;i++)
        if(!sector(v,v->table+v->blocks+i,b,0)||!same(b,v->fat+512*i,512)) return "FAT MISMATCH";
    if(!store_data(v,records,0,item->size) ||
       (apple&&!store_data(v,records+32,item->size,item->resource+82))) return "FULL OR WRITE ERROR";
    if(!flush_fat(v)) return "FAT WRITE ERROR";
    if(!sector(v,where,b,0)) return "READ ERROR";
    bytes(b+slot,records,apple?64:32);
    if(!sector(v,where,b,1)) return "DIRECTORY WRITE ERROR";
    /* Only retire the previous chain after publication. An interrupted
       save can leak space, but never reuses the live data as scratch. */
    if(old) {
        for(unsigned left=v->clusters;left&&valid(v,old);left--) {
            unsigned next=link_at(v,old,0,0);
            link_at(v,old,1,0);old=next;
        }
        if(!flush_fat(v)) return "FAT WRITE ERROR";
    }
    return apple?"COPIED WITH APPLEDOUBLE":"COPIED";
}
const char *copy_file(Volume *src,const Entry *item,Volume *dst,const char *name) {
    File f;
    if(item->folder) return "SELECT A FILE";
    int apple=src->format==1;
    if(item->size>COPY_LIMIT || (apple&&(item->size>COPY_LIMIT-82 ||
        item->resource>COPY_LIMIT-item->size-82))) return "64K COPY LIMIT";
    if(!open_file(&f,src,item,0)||read_file(&f,spool,item->size)!=(int)item->size) return "READ ERROR";
    close_file(&f);
    if(apple) {
        uint8_t *p=spool+item->size;
        for(int i=0;i<82;i++) p[i]=0;
        network(p,0x00051607); network(p+4,0x00020000); p[25]=2;
        network(p+26,9); network(p+30,50); network(p+34,32);
        network(p+38,2); network(p+42,82); network(p+46,item->resource);
        bytes(p+50,item->finder,32);
        if(!open_file(&f,src,item,1)||read_file(&f,p+82,item->resource)!=(int)item->resource) return "FORK ERROR";
        close_file(&f);
    }
    if(!mount(dst,dst->drive)||!dst->writable) return "DISK NOT WRITABLE";
    const char *status=create(dst,item,name,apple,0);
    if(!mount(dst,dst->drive)) return "REMOUNT FAILED";
    return status;
}
static const char *save_file83(Volume *v,const char *name,const uint8_t *data,unsigned size,int replace,int bitmap) {
    if(size>COPY_LIMIT) return "FILE TOO LARGE";
    if(!mount(v,v->drive)||!v->writable) return "DISK NOT WRITABLE";
    uint8_t key[11];
    if(!name83(key,name)) return "USE AN 8.3 NAME";
    if(bitmap) {
        if(!ram_mode()||replace||v->drive!=EXCHANGE||!same(key+8,(const uint8_t *)"BMP",3))
            return "USE AN 8.3 BMP NAME";
    } else if(!same(key+8,(const uint8_t *)"TXT",3)) return "USE AN 8.3 TXT NAME";
    Entry item={.size=size};
    bytes(spool,data,size);
    const char *s=create(v,&item,name,0,replace);
    if(!mount(v,v->drive)) return "REMOUNT FAILED";
    return compare(s,"COPIED")?s:0;
}
const char *save_text(Volume *v,const char *name,const uint8_t *data,unsigned size,int replace) {
    return save_file83(v,name,data,size,replace,0);
}
const char *save_bitmap(Volume *v,const char *name,const uint8_t *data,unsigned size) {
    return save_file83(v,name,data,size,0,1);
}
