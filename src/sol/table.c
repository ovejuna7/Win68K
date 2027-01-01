/* Solitaire for Win68K. Graphics use the build-time resource pack. The Macintosh table uses a clean offscreen backing store. */
#include "module.h"
#include "game.h"
extern const uint8_t cards[][96][9];
enum { PLAY, GAME_MENU, HELP_MENU, DECK, OPTIONS, RULES, ABOUT, VICTORY };
enum { UP_KEY=1, DOWN_KEY=2, LEFT=3, RIGHT=4, ENTER=13, F2=18, ESC=27 };
static Game g;
static Options draft;
static SolFrame *io;
static uint8_t backing[21888];
static Surface board={backing,512,342,64,1};
static const Box all={0,0,512,342};
static int mode,line,refresh,choice,src=-1,index0,drag,dx,dy,startX,startY,oldhit=-1;
static int cursor=-1,pick=-1,pickAt,playing,dirtyBar,wonFrame,repaintPile;
static unsigned lastClick,lastTick,elapsed,winTick;
static Box previous;
static int min(int a,int b) { return a<b?a:b; }
static int max(int a,int b) { return a>b?a:b; }
static int absval(int a) { return a<0?-a:a; }
static int clamp(int a,int lo,int hi) { return min(hi,max(lo,a)); }
static int xcol(int i) { return 1+73*i; }
static int px(int i) {
    if(i>=TABLE) return xcol(i-TABLE);
    if(i>=BASE) return xcol(i+1);
    if(i==WASTE) return xcol(1)+14*max(0,min(g.opt.draw,g.b.pile[i].n)-1);
    return xcol(0);
}
static int py(int i,int at) {
    return i<TABLE?TOP:card_y(g.b.pile+i,at,g.opt.status);
}
static int limit(void) { return g.opt.status?BAR:341; }
static void rect(int x,int y,int w,int h,int col) { fill(&board,all,(Box){x,y,w,h},col); }
static void box(int x,int y,int w,int h,int col) {
    rect(x,y,w,h,INK); rect(x+1,y+1,w-2,h-2,col);
}
static void pixel(int x,int y,int black) {
    if((unsigned)x>=512||(unsigned)y>=342) return;
    uint8_t *p=backing+y*64+x/8;
    if(black) *p|=128>>(x&7); else *p&=~(128>>(x&7));
}
static const uint8_t *glyph(int c,int small) {
    if(c<32||c>=127) c='?';
    return io->resources+16+33*(96*small+c-32);
}
static int width(const char *s,int small) {
    int n=0;
    while(*s) n+=*glyph(*s++,small);
    return n;
}
static void text(int x,int y,const char *s,int black,int small) {
    for(;*s;s++) {
        const uint8_t *p=glyph(*s,small);
        for(int j=0;j<(small?13:16);j++) {
            unsigned n=p[1+2*j]*256+p[2+2*j];
            for(int k=0;k<*p;k++) if(n&(32768u>>k)) pixel(x+k,y+j,black);
        }
        x+=*p;
    }
}
static void center(int x,int y,const char *s,int black) { text(x-width(s,0)/2,y,s,black,0); }
static char *number(char *s,int n) {
    if(n<0) { *s++='-'; n=-n; }
    if(n>=10) s=number(s,n/10);
    *s++='0'+n%10; *s=0; return s;
}
static void border(int x,int y,int w,int h) {
    rect(x,y,w,1,INK); rect(x,y+h-1,w,1,INK);
    rect(x,y,1,h,INK); rect(x+w-1,y,1,h,INK);
}
/* A card is just under nine bytes wide. Preserve the surrounding bits and
   the three background pixels at each rounded corner, even during a drag. */
static void card(uint8_t *bits,int x,int y,int id,int rows,int invert) {
    int sh=x&7;
    uint8_t *dst=bits+y*64+x/8;
    for(int j=0;j<rows;j++,dst+=64) {
        const uint8_t *p=cards[id][j];
        int pad=(j==0||j==95)?2:(j==1||j==94)?1:0;
        int left=pad+sh,right=sh+71-pad;
        unsigned carry=0;
        for(int k=0;k<(right+7)/8;k++) {
            unsigned a=k<9?p[k]:0;
            if(invert) a^=255;
            unsigned out=carry|(a>>sh);
            carry=a<<(8-sh);
            unsigned mask=255;
            if(k*8<left) mask>>=left-k*8;
            if((k+1)*8>right) mask&=255u<<((k+1)*8-right);
            dst[k]=(uint8_t)((dst[k]&~mask)|(out&mask));
        }
    }
}
/* Narrow exposed strips get a horizontal corner index. A full card always
   uses the 71x96 artwork. */
static void index_mark(int x,int y,int c,int h) {
    static const uint16_t rank5[]={0,025755,071747,071717,055711,074717,074757,
        071111,075757,075717,075557,011152,025572,055655};
    static const uint32_t pip[]={0x66f96,0x69f96,0x9ff60,0x6ff96};
    int r=rank(c)+1;
    if(h>=14) {
        /* Shift the source rank up into view and duplicate the suit beside it. */
        rect(x+1,y+1,28,h-1,PAPER);
        for(int j=0;j<12;j++) for(int k=0;k<13;k++) {
            if(cards[c][4+j][k/8]&(128>>(k&7))) pixel(x+k,y+1+j,1);
            if(cards[c][17+j][k/8]&(128>>(k&7))) pixel(x+14+k,y+1+j,1);
        }
    } else {
        rect(x+1,y+1,30,h-1,PAPER);
        if(h>=9) {
            char s[3]="A";
            if(r==10) { s[0]='1';s[1]='0'; }
            else s[0]=" A23456789TJQK"[r];
            label(&board,all,x+3,y+1,s,INK,1);
        } else {
            for(int j=0;j<5;j++) for(int k=0;k<3;k++)
                if(rank5[r]&(1u<<(14-3*j-k))) rect(x+3+2*k,y+1+j,2,1,INK);
            if(r==10) rect(x+2,y+1,1,5,INK);
        }
        for(int j=0;j<5;j++) for(int k=0;k<4;k++)
            if(pip[suit(c)]&(1u<<(19-4*j-k))) pixel(x+17+k,y+1+j,1);
    }
    if(red(c)) rect(x+26,y+1,2,h-2,INK);
}
static void blank(int x,int y) {
    for(int i=1;i<CW;i+=2) { pixel(x+i,y,1); pixel(x+i,y+CH-1,1); }
    for(int i=1;i<CH;i+=2) { pixel(x,y+i,1); pixel(x+CW-1,y+i,1); }
}
static void pile(int i) {
    const Pile *p=g.b.pile+i;
    int count=drag&&src==i&&!g.opt.outline?index0:p->n;
    int x=px(i),y=i<TABLE?TOP:ROW;
    if(i==STOCK) {
        int stop=g.opt.mode==VEGAS&&g.b.passes>=g.opt.draw-1;
        card(backing,x,y,p->n?52+g.opt.back:stop?66:65,CH,0);
    } else if(i==WASTE) {
        int n=min(count,g.opt.draw);
        for(int j=0;j<n;j++) card(backing,xcol(1)+14*j,TOP,p->c[count-n+j],CH,
                j==n-1&&pick==i);
    } else if(i<TABLE) {
        card(backing,x,y,count?p->c[count-1]:64,CH,pick==i);
    } else if(!count) blank(x,y);
    else for(int j=0;j<count;j++) {
        int yy=py(i,j),h=j+1<count?py(i,j+1)-yy:CH;
        int c=j<p->down?52+g.opt.back:p->c[j];
        card(backing,x,yy,c,h,pick==i&&j==pickAt);
        if(h<CH&&j>=p->down) index_mark(x,yy,c,h);
    }
    if(cursor==i) {
        int cy=count?py(i,count-1):y;
        for(int j=2;j<69;j+=3) {pixel(x+j,cy+2,1); pixel(x+j,cy+93,1);}
        rect(x+18,cy-2,35,2,INK);
    }
}
static void status(void) {
    if(!g.opt.status) return;
    rect(1,BAR,510,19,PAPER); rect(1,BAR,510,1,INK);
    char buf[32];
    if(g.opt.mode!=NO_SCORE) {
        text(310,325,"Score:",1,1);
        char *p=buf;
        if(g.opt.mode==VEGAS) *p++='$';
        number(p,g.b.score);
        text(348,325,buf,1,1);
    }
    if(g.opt.timed) {
        text(423,325,"Time:",1,1);
        number(buf,(int)g.seconds); text(456,325,buf,1,1);
    }
    if(g.won) text(8,325,"You won!",1,1);
    else if(g.opt.mode==VEGAS&&g.b.passes>=g.opt.draw-1) text(8,325,"Last pass",1,1);
}
static void title(int x,int y,int w,const char *s) {
    rect(x,y,w,16,INK); rect(x,y,17,16,WHITE);
    box(x+2,y+6,13,4,WHITE); rect(x+3,y+10,13,1,INK);
    center(x+w/2,y,s,0);
}
static void push(int x,int y,const char *s,int def) {
    if(def) border(x-1,y-1,78,25);
    box(x,y,76,23,PAPER); rect(x+2,y+21,73,1,INK); rect(x+74,y+2,1,20,INK);
    center(x+38,y+3,s,1);
}
static void dialog(int x,int y,int w,int h,const char *name) {
    rect(x+4,y+4,w,h,INK); box(x,y,w,h,WHITE);border(x+3,y+3,w-6,h-6);
    title(x+4,y+4,w-8,name);rect(x+4,y+20,w-8,1,INK);
}
static void check(int x,int y,const char *labeltext,int on,int radio) {
    box(x,y,11,11,WHITE);
    if(radio) {
        pixel(x,y,0);pixel(x+10,y,0);pixel(x,y+10,0);pixel(x+10,y+10,0);
        if(on) rect(x+3,y+3,5,5,INK);
    } else if(on) {
        for(int k=2;k<9;k++) {pixel(x+k,y+k,1);pixel(x+k,y+10-k,1);}
    }
    text(x+16,y-1,labeltext,1,1);
}
static void overlay(void) {
    if(mode==GAME_MENU||mode==HELP_MENU) {
        static const char *const game[]={"Deal","","Undo","Deck...","Options...","","Exit"};
        static const char *const help[]={"Contents","","About Solitaire..."};
        int m=mode==HELP_MENU,x=m?345:2,w=m?164:148,n=m?3:7;
        rect(x+3,39,w,n*18+4,INK);box(x,36,w,n*18+4,PAPER);
        for(int i=0;i<n;i++) {
            int y=38+18*i;
            const char *s=m?help[i]:game[i];
            if(!*s) {rect(x+4,y+8,w-8,1,INK);continue;}
            if(i==line) rect(x+1,y,w-2,18,INK);
            text(x+14,y,s,i!=line,0);
            if(!m&&(i==0||i==2)) text(x+w-38,y,i==0?"F2":"U",i!=line,0);
        }
    } else if(mode==DECK) {
        dialog(13,32,486,272,"Select Card Back");
        for(int i=0;i<12;i++) {
            int x=25+i%6*78,y=64+(i/6)*103;
            card(backing,x,y,52+i,CH,0);
            if(i==choice) {border(x-3,y-3,77,102);border(x-2,y-2,75,100);}
        }
        push(168,272,"OK",1);push(267,272,"Cancel",0);
    } else if(mode==OPTIONS) {
        dialog(90,55,332,230,"Options");
        border(109,93,138,57);rect(117,86,35,14,WHITE);text(120,86,"Draw",1,1);
        check(121,107,"Draw One",draft.draw==1,1);
        check(121,127,"Draw Three",draft.draw==3,1);
        border(264,93,139,77);rect(273,86,46,14,WHITE);text(276,86,"Scoring",1,1);
        check(275,107,"Standard",draft.mode==STANDARD,1);
        check(275,127,"Vegas",draft.mode==VEGAS,1);
        check(275,147,"None",draft.mode==NO_SCORE,1);
        check(115,163,"Timed game",draft.timed,0);
        check(115,184,"Status bar",draft.status,0);
        check(115,205,"Outline dragging",draft.outline,0);
        check(275,184,"Keep score",draft.keep,0);
        push(168,245,"OK",1);push(267,245,"Cancel",0);
    } else if(mode==ABOUT||mode==RULES||mode==VICTORY) {
        dialog(70,75,372,192,mode==ABOUT?"About Solitaire":"Solitaire");
        if(mode==RULES) {
            text(87,109,"Build each suit up from Ace to King in the four piles.",1,1);
            text(87,130,"Build down in alternating colors. Only Kings fill spaces.",1,1);
            text(87,151,"Drag a run, click to turn a card, or double-click to send",1,1);
            text(87,172,"a card home. Outlined pips are hearts and diamonds.",1,1);
            text(87,193,"Space draws. U undoes. F2 deals. Esc leaves the table.",1,1);
        } else if(mode==ABOUT) {
            center(256,120,"Solitaire",1);
            center(256,146,"Win68K  /  Macintosh SE/30",1);
            text(111,180,"Monochrome deck for the Macintosh SE/30.",1,1);
        } else {
            center(256,126,"Congratulations! You win!",1);
            center(256,164,"Deal another game?",1);
            push(168,216,"Yes",1);push(267,216,"No",0);return;
        }
        push(218,223,"OK",1);
    }
}
static void paint(void) {
    box(0,0,512,342,WHITE);
    title(1,1,510,"Solitaire");
    for(int i=0;i<2;i++) {
        int x=477+i*17;
        rect(x+1,1,16,16,PAPER);
        for(int j=0;j<4;j++) rect(x+8-j,i?7+j:10-j,1+j*2,1,INK);
    }
    rect(1,17,510,1,INK);rect(1,36,510,1,INK);
    if(mode==GAME_MENU) rect(2,18,57,18,INK);
    if(mode==HELP_MENU) rect(456,18,54,18,INK);
    text(10,19,"Game",mode!=GAME_MENU,0);
    text(466,19,"Help",mode!=HELP_MENU,0);
    rect(10,33,9,1,mode==GAME_MENU?WHITE:INK);
    rect(466,33,9,1,mode==HELP_MENU?WHITE:INK);
    for(int i=0;i<PILES;i++) pile(i);
    status();overlay();
}

static void reset_pick(void) {
    src=pick=oldhit=-1; drag=0; refresh=1;
}
static void start(unsigned seed) {
    reset_pick(); mode=PLAY; playing=1; elapsed=0; cursor=-1;
    deal(&g,seed);
}
static void leave(int resume) {
    playing=resume; mode=PLAY; reset_pick(); io->exit=1;io->resume=resume;
}
static void menu(int m) {
    reset_pick(); mode=m; line=0;
    draft=g.opt; choice=draft.back;
}
static void accept(void) {
    if(mode==DECK) g.opt.back=choice;
    else if(mode==OPTIONS) {
        int again=draft.mode!=g.opt.mode||draft.draw!=g.opt.draw||draft.timed!=g.opt.timed;
        if(draft.mode!=g.opt.mode) g.b.score=0;
        g.opt=draft;
        if(again) start(io->ticks);
    } else if(mode==VICTORY) start(io->ticks);
    menu(PLAY);
}
static void command(int key) {
    reset_pick(); mode=PLAY;
    switch(key) {
    case 'G': menu(GAME_MENU); break;
    case 'H': menu(HELP_MENU); break;
    case 'C': menu(DECK); break;
    case 'O': menu(OPTIONS); break;
    case 'N': case F2: start(io->ticks); break;
    case 'R': start(g.seed); break;
    case 'U': undo(&g); break;
    case 'D': case ' ': stock(&g); break;
    case 'X': leave(0); break;
    }
}
static int menu_item(void) {
    int x=io->x,y=io->y-38,m=mode==HELP_MENU;
    if(y<0||y>=18*(m?3:7)||x<(m?345:2)||x>=(m?509:150)) return -1;
    return y/18;
}
static void activate(void) {
    if(line<0) menu(PLAY);
    else if(mode==HELP_MENU) menu(line==0?RULES:line==2?ABOUT:PLAY);
    else command("N UCO X"[line]==' '?0:"N UCO X"[line]);
}
static int inside(int x,int y,int w,int h) {
    return io->x>=x&&io->x<x+w&&io->y>=y&&io->y<y+h;
}
static void dialog_input(int k,int click) {
    refresh=1;
    if(k==ESC) {
        if(mode==VICTORY) leave(0); else menu(PLAY);
        return;
    }
    if(k==ENTER) {accept();return;}
    if(mode==RULES||mode==ABOUT) { if(click||k) menu(PLAY);return; }
    int y=mode==DECK?272:mode==OPTIONS?245:216;
    if(click&&inside(168,y,76,23)) {accept();return;}
    if(click&&(inside(267,y,76,23)||(mode==DECK?inside(17,36,17,16):
               mode==OPTIONS?inside(94,59,17,16):inside(74,79,17,16)))) {
        if(mode==VICTORY) leave(0); else menu(PLAY);
        return;
    }
    if(mode==DECK) {
        if(k==LEFT||k==RIGHT||k==UP_KEY||k==DOWN_KEY)
            choice=(choice+12+(k==LEFT?-1:k==RIGHT?1:6))%12;
        if(click) for(int i=0;i<12;i++)
            if(inside(25+i%6*78,64+i/6*103,71,96)) choice=i;
    } else if(mode==OPTIONS) {
        if(k=='1'||(click&&inside(115,101,130,20))) draft.draw=1;
        if(k=='3'||(click&&inside(115,121,130,20))) draft.draw=3;
        if(k=='T'||(click&&inside(110,158,137,20))) draft.timed^=1;
        if(k=='B'||(click&&inside(110,179,137,20))) draft.status^=1;
        if(k=='O'||(click&&inside(110,200,137,20))) draft.outline^=1;
        if(k=='K'||(click&&inside(270,179,130,20))) draft.keep^=1;
        for(int i=0;i<3;i++)
            if(k=="SVN"[i]||(click&&inside(270,101+i*20,130,20))) draft.mode=i;
    }
}
static int hit(int *at,int dropping) {
    for(int i=0;i<PILES;i++) {
        const Pile *p=g.b.pile+i;
        int last=max(0,p->n-1),y=i<TABLE?TOP:ROW;
        if(!inside(px(i),y,CW,dropping&&i>=TABLE?limit()-y:py(i,last)+CH-y)) continue;
        if(i>=TABLE) while(last&&io->y<py(i,last)) last--;
        *at=last;return i;
    }
    return -1;
}
static void select_card(int i,int at,int mouse) {
    if(!mouse) refresh=1;
    if(i<0) {reset_pick();return;}
    if(i==STOCK) {command('D');return;}
    Pile *p=g.b.pile+i;
    if(pick>=0&&pick!=i&&transfer_cards(&g,pick,pickAt,i)) {reset_pick();return;}
    if(!p->n||at<p->down) {
        if(at==p->n-1) expose(&g,i);
        reset_pick();return;
    }
    if(mouse&&oldhit==i&&io->ticks-lastClick<=30&&at==p->n-1&&send_home(&g,i)) {
        reset_pick();return;
    }
    if(!mouse) {
        if(pick==i) pick=-1;
        else {pick=i;pickAt=at;}
        return;
    }
    oldhit=i;
    src=i;index0=at;startX=io->x;startY=io->y;
    dx=startX-px(i);dy=startY-py(i,at);
}
static void input(void) {
    int k=io->key,click=io->clicked&&io->pressed,at=0;
    if(mode>=DECK) {
        if(click||k) dialog_input(k,click);
        return;
    }
    if(mode!=PLAY) {
        if(click) {line=menu_item();activate();}
        else if(k==ENTER) activate();
        else if(k==UP_KEY||k==DOWN_KEY) {
            int n=mode==GAME_MENU?7:3;
            do line=(line+n+(k==UP_KEY?-1:1))%n; while(line==1||line==5);
            refresh=1;
        } else if(k==LEFT||k==RIGHT) menu(mode==GAME_MENU?HELP_MENU:GAME_MENU);
        else if(k) command(k=='D'?'N':k=='E'?'C':k);
        else if(io->moved&&menu_item()!=line) {line=menu_item();refresh=1;}
        return;
    }
    if(k==ESC) {
        if(src>=0||pick>=0) reset_pick(); else leave(0);
    } else if(k&&src<0) {
        if(k==LEFT||k==RIGHT||k==9||k==DOWN_KEY||k==UP_KEY) {
            if(cursor<0) cursor=0;
            else if(k==DOWN_KEY&&cursor<TABLE) cursor=TABLE+cursor+(cursor>=BASE);
            else if(k==UP_KEY&&cursor>=TABLE) cursor=cursor-TABLE-(cursor>=TABLE+2);
            else cursor=(cursor+PILES+(k==LEFT||k==UP_KEY?-1:1))%PILES;
            refresh=1;
        } else if(k==ENTER) {
            if(cursor<0) cursor=0;
            select_card(cursor,max(0,g.b.pile[cursor].n-1),0);
        } else if(k=='A'&&cursor>=0) {send_home(&g,cursor);reset_pick();}
        else command(k);
    } else if(click) {
        if(cursor>=0) refresh=1;
        cursor=-1;
        if(io->y<18) {
            if(io->x<20) leave(0);
            else if(io->x>=477&&io->x<494) leave(1);
        } else if(io->y<37) menu(io->x<60?GAME_MENU:io->x>=456?HELP_MENU:PLAY);
        else {
            int i=hit(&at,pick>=0);
            select_card(i,at,1);
        }
    } else if(src>=0&&!io->pressed) {
        if(drag) {
            int i=hit(&at,1);
            transfer_cards(&g,src,index0,i);reset_pick();
        } else {
            lastClick=io->ticks;
            if(pick>=0&&pick!=src) refresh=1;
            repaintPile=src;
            pick=pick==src&&pickAt==index0?-1:src;pickAt=index0;src=-1;
        }
    } else if(src>=0&&!drag&&(absval(io->x-startX)>3||absval(io->y-startY)>3)) {
        drag=1;pick=-1;refresh=1;previous=(Box){0};
    }
}
/* Compose the moving cards over the static table without touching video RAM.
   The display driver compares only the old and new bounds on each mouse step. */
static void restore(Box b) {
    int x=b.x/8,end=(b.x+b.w+7)/8;
    for(int j=b.y;j<b.y+b.h;j++) {
        int offset=j*64;
        for(int k=x;k<end;k++) io->screen->pixels[offset+k]=backing[offset+k];
    }
}
static void floating(void) {
    const Pile *p=g.b.pile+src;
    int begin=py(src,index0),h=CH+py(src,p->n-1)-begin;
    int x=clamp(io->x-dx,1,511-CW),y=clamp(io->y-dy,38,limit()-h);
    Box next={x,y,CW,h};
    if(g.opt.outline) {io->outline=next;return;}
    if(!refresh) {
        restore(previous);
        io->dirty=(Box){min(previous.x,x),min(previous.y,y),CW+absval(previous.x-x),h+absval(previous.y-y)};
    }
    for(int j=index0;j<p->n;j++)
        card(io->screen->pixels,x,y+py(src,j)-begin,p->c[j],j+1<p->n?py(src,j+1)-py(src,j):CH,0);
    previous=next;
}
static void celebrate(void) {
    static int x,y,v;
    /* The winning double-click still has a button-up event pending. */
    if((io->clicked&&io->pressed)||io->key||wonFrame>52*54) {menu(VICTORY);return;}
    if(io->ticks-winTick<2) return;
    winTick=io->ticks;
    int n=(wonFrame-1)/54,t=(wonFrame-1)%54;
    if(!t) { x=px(BASE+n%4);y=TOP;v=1; }
    else { x-=5+n%5;y+=v++; }
    if(y>limit()-CH) {y=limit()-CH;v=-(v*4/5);}
    if(x>=1&&y>=38) {
        card(backing,x,y,g.b.pile[BASE+n%4].c[12-n/4],CH,0);
        io->dirty=(Box){x,y,CW,CH};restore(io->dirty);
    }
    wonFrame++;
}
__attribute__((section(".entry"))) void sol_main(SolFrame *frame) {
    io=frame;
    refresh=dirtyBar=repaintPile=0;
    if(io->enter) {
        if(!g.opt.draw) g.opt=(Options){3,STANDARD,1,1,0,0,10};
        if(!playing) start(io->ticks);
        lastTick=io->ticks; refresh=1;
    } else if(g.won&&mode==PLAY) celebrate();
    else {
        if(mode==PLAY&&g.opt.timed&&g.b.moves&&!g.won) {
            elapsed+=io->ticks-lastTick;
            if(elapsed>=60) {
                advance(&g,elapsed/60); elapsed%=60;
                dirtyBar=g.opt.status;
            }
        }
        input();
        if(g.won&&mode==PLAY) {wonFrame=1;winTick=io->ticks;reset_pick();}
    }
    lastTick=io->ticks;
    if(io->exit) {io=0;return;}
    if(refresh) {
        paint(); io->dirty=all;restore(all);
    } else if(repaintPile) {
        int i=repaintPile;
        int y=i<TABLE?TOP:ROW;
        pile(i);
        if(dirtyBar) status();
        io->dirty=dirtyBar?all:(Box){i==WASTE?xcol(1):px(i),y,i==WASTE?CW+28:CW,i<TABLE?CH:limit()-ROW};
        restore(io->dirty);
    } else if(dirtyBar) {
        status();io->dirty=(Box){1,BAR,510,19};restore(io->dirty);
    }
    if(drag&&(refresh||io->moved||g.opt.outline)) floating();
    /* A drag step and a timer tick can touch disjoint rectangles. */
    if(drag&&dirtyBar&&io->moved) io->dirty=all;
    if(refresh||io->enter||dirtyBar) {
        volatile unsigned *t=io->trace;
        t[0]=g.b.pile[0].n;t[1]=g.b.pile[1].n;t[2]=complete(&g);
        t[3]=g.b.moves;t[4]=g.b.score;t[5]=mode;t[6]=drag;t[7]=g.opt.draw;
        t[8]=g.opt.back;t[9]=g.seconds;t[10]=g.won;t[11]=g.seed;
        for(int i=0;i<7;i++) {
            Pile *p=g.b.pile+TABLE+i;
            t[12+i]=top(p)+1;t[19+i]=p->n*256+p->down;
        }
    }
    io=0;
}
