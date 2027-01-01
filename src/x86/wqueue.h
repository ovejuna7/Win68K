static unsigned load_menu(PC *p,unsigned name,int indirect) {
    NE *n=&p->ne;
    unsigned a,end,parent=0,last_parent=0;
    if(indirect) {
        a=mapped(p,name,4,0);if(!a) return 0;
        end=a+readable_span(p,name);
    } else {
        unsigned r=find_res(p,4,name);
        if(!r) return 0;
        a=n->res[r-1].base;end=a+n->res[r-1].size;
    }
    if(end-a<4||word(p,a)) return 0;
    a+=4+word(p,a+2);n->menu_count=0;
    while(a<end&&end-a>=2&&n->menu_count<NE_MENU) {
        unsigned i=n->menu_count++,flags=word(p,a);a+=2;
        n->item[i].flags=flags&~128u; /* MF_END belongs to the template only. */
        n->item[i].parent=parent;
        if(!(flags&16)) {
            if(a+2>end) return 0;
            n->item[i].id=word(p,a);a+=2;
        } else n->item[i].id=65535;
        unsigned j=0;
        while(a<end&&p->ram[a]) {
            unsigned c=p->ram[a++];
            if(c!='&'&&j<31) n->item[i].label[j++]=c;
        }
        if(a>=end) return 0;
        n->item[i].label[j]=0;a++;
        if(flags&16) {if(parent) return 0;parent=i+1;last_parent=flags&128;}
        else if(flags&128) {
            if(!parent||last_parent) return 0x300;
            parent=0;
        }
    }
    return 0;
}
static unsigned event_type(unsigned msg) {
    return msg>=256&&msg<=265?1:msg==512?2:msg>=513&&msg<=521?4:msg==275?16:msg==15?32:8;
}
/* Keep an in-flight input reserved while its callback pumps other messages.
   The mark moves with the event even if an earlier entry is removed. */
enum { POSTED=1, KEY_PENDING, KEY_PASSED, JOURNAL_PENDING, JOURNALED };
static int post(PC *p,unsigned hwnd,unsigned msg,unsigned wp,unsigned low,unsigned high) {
    NE *n=&p->ne;
    if(msg==512&&n->used) {
        unsigned last=n->used-1;
        if(n->event[last]==msg&&n->param[last][0]==hwnd&&n->param[last][1]==wp) {
            n->param[last][2]=low;n->param[last][3]=high;n->stamp[last]=n->time;
            return 1;
        }
    }
    if(n->used>=(n->queue_limit?n->queue_limit:NE_EVENTS)) return 0;
    for(unsigned j=0;j<n->used;j++)
        if((msg==WM_PAINT||msg==275)&&n->event[j]==msg&&n->param[j][0]==hwnd) return 1;
    unsigned i=n->used++;
    n->new_events|=event_type(msg);n->stamp[i]=n->time;
    n->priority_post[i]=0;n->event[i]=msg;n->param[i][0]=hwnd;n->param[i][1]=wp;
    n->param[i][2]=low;n->param[i][3]=high;p->waiting=0;
    return 1;
}
static void enqueue(PC *p,unsigned msg) {
    post(p,WINDOW,msg,msg==WM_COMMAND?p->ne.id:0,msg==WM_COMMAND?BUTTON:0,0);
}
static void remove_event(NE *n,unsigned i) {
    n->used--;
    for(;i<n->used;i++) {
        n->priority_post[i]=n->priority_post[i+1];n->stamp[i]=n->stamp[i+1];n->event[i]=n->event[i+1];
        for(int j=0;j<4;j++) n->param[i][j]=n->param[i+1][j];
    }
}
static unsigned find_event(NE *n,unsigned hwnd,unsigned min,unsigned max) {
    /* Keep FIFO order within each class, with PostMessage before
       hardware input, then synthesized paints and finally timers. */
    unsigned best=n->used,priority=4;
    for(unsigned j=0;j<n->used;j++) {
        if(hwnd&&hwnd!=n->param[j][0]) continue;
        if((min||max)&&(n->event[j]<min||n->event[j]>max)) continue;
        /* A queued USER size notification represents a synchronous
           layout callback. A subsequent posted command needs that layout. */
        if(n->priority_post[j]==KEY_PENDING||n->priority_post[j]==JOURNAL_PENDING) continue;
        if(n->priority_post[j]==POSTED||n->event[j]==5) return j;
        unsigned rank=n->event[j]==275?3:n->event[j]==WM_PAINT?2:1;
        if(rank<priority) {best=j;priority=rank;}
    }
    return best;
}
static void media_tick(PC *,unsigned);
void ne_clock(PC *p,unsigned ms) {
    NE *n=&p->ne;
    n->time=ms;
    if(n->journal.message&&!n->journal.active&&!n->modal&&(int32_t)(ms-n->journal.due)>=0)
        p->waiting=0;
    if(p->wave.playing) media_tick(p,ms);
    if(n->beep&&(int32_t)(ms-n->beep)>=0) n->beep=0;
    if(!n->modal&&n->interval&&(int32_t)(ms-n->deadline)>=0) {
        /* Coalesce missed ticks without accumulating scheduling drift. */
        if(post(p,WINDOW,275,n->timer,(uint16_t)n->timer_proc,n->timer_proc>>16))
            n->deadline+=((ms-n->deadline)/n->interval+1)*n->interval;
    }
}
