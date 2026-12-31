#include "../core/riff.h"

static void media_long(PC *p,unsigned b,unsigned value) {
    putw16(p,b,value);putw16(p,b+2,value>>16);
}
/* One read-only MMIO stream per task, using a dedicated file object.
   No guest pointers retained across calls. */
static unsigned media_io(PC *p,unsigned api,unsigned a) {
    File *f=&p->media;
    unsigned flags=word(p,a);
    if(api==W_MMIOOPEN) {
        char path[128];
        if(f->vol||farval(p,a+4)||farval(p,a)&~0x10070u||
           string(p,a+8,path,sizeof path)<1||pc_open(p,f,path)) return 0;
        return 0x701;
    }
    unsigned handle=word(p,a+ne_imports[api].bytes-2);
    if(!f->vol||handle!=0x701)
        return api==W_MMIOREAD||api==W_MMIOWRITE||api==W_MMIOSEEK?~0u:5;
    if(api==W_MMIOCLOSE) {
        if(flags) return 11;
        close_file(f);return 0;
    }
    if(api==W_MMIOREAD) {
        unsigned len=farval(p,a);
        if(!len) return 0;
        unsigned dest=mapped(p,farval(p,a+4),len,1);
        return dest?(unsigned)read_file(f,p->ram+dest,len):~0u;
    }
    if(api==W_MMIOSEEK) {
        int32_t delta=(int32_t)farval(p,a+2);
        unsigned base=flags==1?f->pos:flags==2?f->item.size:0;
        if(flags>2||(delta<0?0u-(unsigned)delta>base:(unsigned)delta>f->item.size-base)) return ~0u;
        return seek_file(f,base+delta)?f->pos:~0u;
    }
    if(api==W_MMIODESCEND) {
        unsigned dest=mapped(p,farval(p,a+6),20,1),limit=f->item.size;
        if(!dest||(flags&&flags!=16&&flags!=32&&flags!=64)) return 11;
        if(farval(p,a+2)) {
            unsigned parent=mapped(p,farval(p,a+2),20,0);
            if(!parent) return 11;
            unsigned pos=farval(p,parent+12),size=farval(p,parent+4);
            if(pos>limit||size>limit-pos||pos>f->pos) return 11;
            limit=pos+size;
        }
        RiffChunk chunk={farval(p,dest),0,farval(p,dest+8),0};
        unsigned before=f->pos;
        if(!riff_find(f,&chunk,limit,flags)) {seek_file(f,before);return 265;}
        media_long(p,dest,chunk.id);media_long(p,dest+4,chunk.size);
        media_long(p,dest+8,chunk.type);media_long(p,dest+12,chunk.offset);
        media_long(p,dest+16,0);return 0;
    }
    if(api==W_MMIOASCEND) {
        unsigned info=mapped(p,farval(p,a+2),20,0),end;
        if(!info||flags||!riff_end(farval(p,info+12),farval(p,info+4),f->item.size,&end)) return 11;
        return seek_file(f,end)?0:263;
    }
    return api==W_MMIOWRITE?~0u:8;
}
enum { WAVE_DEVICE=0x702, WAVE_BUSY=33, WAVE_UNPREPARED=34 };
static int wave_event(PC *p,unsigned msg,unsigned value) {
    WaveOutput *w=&p->wave;
    return !w->callback||post(p,w->callback,msg,WAVE_DEVICE,value,value>>16);
}
static void wave_complete(PC *p) {
    WaveOutput *w=&p->wave;
    if(!w->playing) return;
    if(w->stop) w->stop();
    if(w->playing==3) {w->playing=0;return;}
    if(w->playing==2) {
        w->playing=0;
        if(p->mci.notify) post(p,p->mci.notify,0x3b9,w->pos>=w->length?1:4,1,0);
        p->mci.notify=0;return;
    }
    w->playing=0;
    unsigned b=mapped(p,w->header,32,1);
    if(b) media_long(p,b+16,(farval(p,b+16)&~16u)|1);
    wave_event(p,0x3bd,w->header);
}
static void media_tick(PC *p,unsigned ms) {
    WaveOutput *w=&p->wave;
    if(!w->playing) return;
    unsigned elapsed=ms-w->epoch;
    w->pos=elapsed>10000?w->length:elapsed*w->rate/1000;
    if(w->playing==2) p->mci.pos=w->source+(w->pos<w->length?w->pos:w->length);
    if(w->pos>=w->length) {w->pos=w->length;wave_complete(p);}
}
static int wave_format(const uint8_t *b) {
    unsigned rate=riff_u32(b+4);
    return riff_u32(b)==0x10001&&rate==riff_u32(b+8)&&
           (rate==3200||rate==4000||rate==8000||rate==11025||rate==22050)&&riff_u32(b+12)==0x80001;
}
static unsigned wave_output(PC *p,unsigned api,unsigned a) {
    WaveOutput *w=&p->wave;
    if(api==W_WAVEOUTOPEN) {
        unsigned flags=farval(p,a),dev=word(p,a+16),callback=farval(p,a+8);
        if(dev&&dev!=65535) return 2;
        unsigned fmt=mapped(p,farval(p,a+12),16,0);
        if(!fmt||!wave_format(p->ram+fmt)) return 32;
        if(flags&~0x10003u) return 11;
        if(flags&1) return 0;
        unsigned ptr=mapped(p,farval(p,a+18),2,1);
        if(!ptr||((flags&65536)&&!valid_window(&p->ne,callback))) return 11;
        if(w->opened||w->playing) return 4;
        w->callback=flags&65536?callback:0;
        if(!wave_event(p,0x3bb,0)) {w->callback=0;return 7;}
        w->opened=1;w->rate=farval(p,fmt+4);w->pos=0;
        putw16(p,ptr,WAVE_DEVICE);return 0;
    }
    if(!w->opened||word(p,a+ne_imports[api].bytes-2)!=WAVE_DEVICE) return 5;
    if(api==W_WAVEOUTRESET) {wave_complete(p);w->pos=0;return 0;}
    if(api==W_WAVEOUTCLOSE) {
        if(w->playing) return WAVE_BUSY;
        wave_event(p,0x3bc,0);
        w->opened=w->callback=w->header=0;return 0;
    }
    unsigned h=farval(p,a+2),size=word(p,a);
    if(api==W_WAVEOUTGETPOSITION) {
        unsigned b=mapped(p,h,6,1);
        if(size<6||!b) return 11;
        unsigned type=word(p,b);
        if(type!=2&&type!=4) type=1;
        putw16(p,b,type);media_long(p,b+2,type==1?w->pos*1000/w->rate:w->pos);
        return 0;
    }
    unsigned b=mapped(p,h,32,1);
    if(size<32||!b) return 11;
    unsigned flags=farval(p,b+16);
    if(api==W_WAVEOUTUNPREPAREHEADER) {
        if(w->playing&&w->header==h) return WAVE_BUSY;
        media_long(p,b+16,flags&~2u);
        if(w->header==h) w->header=0;
        return 0;
    }
    if(w->playing) return WAVE_BUSY;
    unsigned len=farval(p,b+4),src=mapped(p,farval(p,b),len,0);
    if(!src||!len||len>32768||(flags&12)) return 11;
    if(api==W_WAVEOUTPREPAREHEADER) {
        if(w->header&&w->header!=h) return WAVE_BUSY;
        w->header=h;media_long(p,b+16,flags|2);return 0;
    }
    if(w->header!=h||!(flags&2)) return WAVE_UNPREPARED;
    if(w->play&&!w->play(p->ram+src,len,w->rate)) return 4;
    w->epoch=w->now?w->now():p->ne.time;w->pos=0;w->length=len;w->playing=1;
    media_long(p,b+16,(flags|16)&~1u);return 0;
}
/* The handle is task-local. Open validates the entire RIFF extent.
   At play time the selected band is read into unused workspace and
   synchronously copied by the output device before this gate returns. */
enum { MCI_WAVE=1, MCI_INVALID_DEVICE=257, MCI_UNSUPPORTED=274 };
static int wave_file(File *file,MCIAudio *wave) {
    RiffChunk root={.type=WAVE_ID},fmt={.id=FMT_ID},data={.id=DATA_ID};
    uint8_t header[16];
    if(!riff_find(file,&root,file->item.size,32)||
       !riff_find(file,&fmt,root.offset+root.size,16)||fmt.size<16||
       read_file(file,header,16)!=16||!wave_format(header)||
       !seek_file(file,root.offset+4)||!riff_find(file,&data,root.offset+root.size,16)||
       !data.size||data.size>32768) return 0;
    wave->rate=riff_u32(header+4);wave->bytes=data.size;wave->start=data.offset;
    return 1;
}
/* Memory resources need a checked extent before scanning padded chunks. */
static int wave_memory(const uint8_t *raw,unsigned size,MCIAudio *wave) {
    if(size<12||riff_u32(raw+8)!=WAVE_ID) return 0;
    for(unsigned i=12;i<size;) {
        if(size-i<8) return 0;
        unsigned id=riff_u32(raw+i),len=riff_u32(raw+i+4),end;
        i+=8;
        if(!riff_end(i,len,size,&end)) return 0;
        if(id==FMT_ID) {
            if(wave->rate||len<16||!wave_format(raw+i)) return 0;
            wave->rate=riff_u32(raw+i+4);
        }
        if(id==DATA_ID) {
            if(wave->bytes||!len||len>32768) return 0;
            wave->start=i;wave->bytes=len;
        }
        i=end;
    }
    return wave->rate&&wave->bytes;
}
static unsigned play_sound(PC *p,unsigned a) {
    WaveOutput *w=&p->wave;
    unsigned flags=word(p,a),src=farval(p,a+2);
    if(!src) {
        if(w->playing==3) wave_complete(p);
        return 1;
    }
    /* Asynchronous PCM only. No silent synchronous completion or alias fallback. */
    if(!(flags&1)||(flags&~23u)||w->opened||p->mci.open||
       (w->playing&&(w->playing!=3||(flags&16)))||(p->peer&&p->peer->wave.playing)) return 0;
    MCIAudio sound={0};
    unsigned pos;
    if(flags&4) {
        pos=mapped(p,src,12,0);
        if(!pos||farval(p,pos)!=RIFF_ID) return 0;
        unsigned len=farval(p,pos+4);
        if(len>65528||!mapped(p,src,len+8,0)||!wave_memory(p->ram+pos,len+8,&sound)) return 0;
        pos+=sound.start;
    } else {
        File file;
        if(checked_string(p,a+2,sound.path,sizeof sound.path)<1||pc_open(p,&file,sound.path)) return 0;
        int ok=wave_file(&file,&sound);
        pos=ok?hole(p,0,sound.bytes,0):0;
        ok=pos&&seek_file(&file,sound.start)&&read_file(&file,p->ram+pos,sound.bytes)==(int)sound.bytes;
        close_file(&file);
        if(!ok) return 0;
    }
    if(w->playing) wave_complete(p);
    if(w->play&&!w->play(p->ram+pos,sound.bytes,sound.rate)) return 0;
    w->length=sound.bytes;w->rate=sound.rate;w->pos=0;
    w->epoch=w->now?w->now():p->ne.time;w->playing=3;
    return 1;
}
static unsigned mci_wave(PC *p,unsigned a) {
    WaveOutput *w=&p->wave;
    MCIAudio *m=&p->mci;
    unsigned dev=word(p,a+10),cmd=word(p,a+8),flags=farval(p,a+4);
    unsigned size=cmd==0x803||cmd==0x810?20:cmd==0x814||cmd==0x80b||cmd==0x80a||cmd==0x806?12:8;
    unsigned b=mapped(p,farval(p,a),size,1);
    if(cmd==0x803) {
        if(!b||m->open||w->opened||flags&~0x3703u) return MCI_UNSUPPORTED;
        char name[64];
        if(flags&0x2000) {
            if(flags&0x1000) {if(word(p,b+8)!=522) return MCI_INVALID_DEVICE;}
            else if(string(p,b+8,name,sizeof name)<1||compare(name,"WaveAudio")) return MCI_INVALID_DEVICE;
        }
        MCIAudio next={.open=1};
        if((flags&1024)&&string(p,b+16,next.alias,sizeof next.alias)<1) return 305;
        if(flags&0x200) {
            File file;
            if(string(p,b+12,next.path,sizeof next.path)<1||pc_open(p,&file,next.path)) return 275;
            int ok=wave_file(&file,&next);
            close_file(&file);
            if(!ok) return 296;
        }
        *m=next;putw16(p,b+4,MCI_WAVE);return 0;
    }
    if(!m->open||dev!=MCI_WAVE) return MCI_INVALID_DEVICE;
    if(cmd==0x804||cmd==0x808) {
        if(w->playing==2) wave_complete(p);
        if(cmd==0x804) *m=(MCIAudio){0};
        return 0;
    }
    if(!b) return 297;
    if(cmd==0x80b||cmd==0x814) {
        unsigned item=farval(p,b+8),value=0;
        if(!(flags&256)||!item) return MCI_UNSUPPORTED;
        if(cmd==0x80b) {
            if(item>9) return MCI_UNSUPPORTED;
            value=item==4?522:item==2||item==5||item==8;
        } else {
            if(item>8) return MCI_UNSUPPORTED;
            if(item<=2) {
                value=item==1?m->bytes:m->pos;
                if(!m->units&&m->rate) value=value*1000/m->rate;
            } else if(item==4) value=w->playing==2?526:525;
            else if(item==6) value=m->units;
            else value=item==5?!!m->bytes:1;
        }
        media_long(p,b+4,value);return 0;
    }
    if(cmd==0x810&&flags==2048) {
        unsigned len=farval(p,b+8);
        return len>=10&&copy_out(p,farval(p,b+4),"WaveAudio",len)==9?0:268;
    }
    if(cmd==0x80a&&(flags&256)) {
        unsigned len=farval(p,b+8);
        return len>13&&copy_out(p,farval(p,b+4),"Win68K PCM",len)?0:268;
    }
    if(cmd==0x80d&&(flags&1024)) {
        unsigned units=farval(p,b+4);
        if(units&&units!=8&&units!=9) return 293;
        m->units=units;return 0;
    }
    if((cmd==0x806||cmd==0x807)&&m->bytes) {
        unsigned from=cmd==0x807?0:m->pos,to=m->bytes;
        if((flags&4)||(cmd==0x807&&(flags&8))) {
            from=farval(p,b+4);
            if(from>65535) return 282;
            if(!m->units) from=from*m->rate/1000;
        }
        if(cmd==0x807) {
            if(flags&512) from=m->bytes;
            if(from>to) return 282;
            if(w->playing==2) wave_complete(p);
            m->pos=from;return 0;
        }
        if(flags&8) {
            to=farval(p,b+8);
            if(to>65535) return 282;
            if(!m->units) to=to*m->rate/1000;
        }
        if(from>=to||to>m->bytes||w->playing||w->opened||(flags&2)) return MCI_UNSUPPORTED;
        unsigned len=to-from,pos=hole(p,0,len,0);
        if(!pos) return 264;
        File file;
        if(pc_open(p,&file,m->path)) return 275;
        int ok=seek_file(&file,m->start+from)&&read_file(&file,p->ram+pos,len)==(int)len;
        close_file(&file);
        if(!ok||(w->play&&!w->play(p->ram+pos,len,m->rate))) return 262;
        m->notify=(flags&1)&&valid_window(&p->ne,word(p,b))?word(p,b):0;
        m->pos=from;w->source=from;w->pos=0;w->length=len;w->rate=m->rate;
        w->epoch=w->now?w->now():p->ne.time;w->playing=2;return 0;
    }
    return MCI_UNSUPPORTED;
}
/* One output device. Input, MIDI and auxiliary mixers are absent. */
/* Checked Win16 command adapter for a named waveform device. */
static unsigned mci_string(PC *p,unsigned a) {
    char cmd[128],*words[3];
    if(string(p,a+8,cmd,sizeof cmd)<1) return MCI_UNSUPPORTED;
    char *c=cmd;
    for(int j=0;j<3;j++) {
        while(*c==' ') c++;
        if(!*c) return MCI_UNSUPPORTED;
        words[j]=c;
        while(*c&&*c!=' ') c++;
        if(*c) *c++=0;
    }
    if(*c||compare(words[0],"status")||compare(words[2],"mode")) return MCI_UNSUPPORTED;
    if(!p->mci.open||compare(words[1],p->mci.alias)) return MCI_INVALID_DEVICE;
    unsigned len=word(p,a+2);
    const char *mode=p->wave.playing==2?"playing":"stopped";
    return len>=8&&copy_out(p,farval(p,a+4),mode,len)==7?0:268;
}
static unsigned multimedia(PC *p,unsigned api,unsigned a) {
    if(api>=W_WAVEOUTOPEN&&api<=W_WAVEOUTGETPOSITION) return wave_output(p,api,a);
    if(api>=W_MMIOOPEN) return media_io(p,api,a);
    switch(api) {
    case W_WAVEOUTGETNUMDEVS:return 1;
    case W_MIDIOUTGETNUMDEVS:case W_MIDIINGETNUMDEVS:case W_AUXGETNUMDEVS:
    case W_WAVEINGETNUMDEVS:case W_MCIGETERRORSTRING:
        return 0;
    case W_SNDPLAYSOUND:return play_sound(p,a);
    case W_WAVEINOPEN:return 2;
    case W_MCISENDCOMMAND:return mci_wave(p,a);
    case W_MCISENDSTRING:return mci_string(p,a);
    default:return 8;
    }
}
