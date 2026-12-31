#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>
#include "game.h"

static void check(const Game *g) {
    int found[52]={0};
    for(int i=0;i<PILES;i++) {
        const Pile *p=&g->b.pile[i];
        assert(p->n<=52 && p->down<=p->n);
        for(int j=0;j<p->n;j++) {
            int c=p->c[j];
            assert(c<52 && !found[c]++);
            if(i>=TABLE && j>p->down) {
                assert(rank(c)+1==rank(p->c[j-1]));
                assert(red(c)!=red(p->c[j-1]));
            }
        }
    }
    for(int i=0;i<52;i++) assert(found[i]==1);
}
static void deals(void) {
    Game g={0};
    g.opt.draw=3; g.opt.timed=1;
    for(unsigned seed=1;seed<=128;seed++) {
        deal(&g,seed);
        check(&g);
        assert(g.b.pile[0].n==24);
        for(int i=0;i<7;i++) assert(g.b.pile[TABLE+i].down==i);
        Board first=g.b;
        for(int step=0;step<100;step++) {
            int changed=0;
            for(int i=WASTE;i<PILES&&!changed;i++) {
                Pile *p=g.b.pile+i;
                changed=expose(&g,i)||send_home(&g,i);
                for(int j=TABLE;!changed&&j<PILES;j++)
                    for(int k=p->down;!changed&&k<p->n;k++)
                        changed=transfer_cards(&g,i,k,j);
            }
            if(!changed&&!stock(&g)) break;
            check(&g);
        }
        deal(&g,seed);assert(!memcmp(&first,&g.b,sizeof first));
    }
}
/* Play a known solvable draw-three deal through the same public actions
   used by the mouse. Never read a face-down card or rearrange the deck. */
static int play_step(Game *g) {
    for(int i=TABLE;i<=PILES;i++) {
        int src=i==PILES?WASTE:i;
        if(expose(g,src)||send_home(g,src)) return 1;
    }
    for(int i=TABLE;i<=PILES;i++) {
        int src=i==PILES?WASTE:i;
        const Pile *p=g->b.pile+src;
        int at=src==WASTE?p->n-1:p->down;
        for(int j=TABLE;j<PILES;j++) {
            if(!g->b.pile[j].n&&src!=WASTE&&!at) continue;
            if(transfer_cards(g,src,at,j)) return 1;
        }
    }
    return stock(g);
}
static void full_game(void) {
    Game g={0};
    g.opt.draw=3;g.opt.timed=1;deal(&g,13);
    while(!g.won&&g.b.moves<200) {
        assert(play_step(&g));
        advance(&g,1);
        check(&g);
    }
    assert(g.won&&complete(&g)==52&&g.b.moves==146);
}
static void recycle(void) {
    Game g={0};g.opt.draw=3;g.opt.timed=1;
    deal(&g,73);
    Board first=g.b;
    g.b.score=100;
    for(int i=1;i<=4;i++) {
        for(int n=0;n<8;n++) assert(stock(&g));
        assert(!g.b.pile[0].n && g.b.pile[1].n==24);
        assert(stock(&g));check(&g);
        assert(!memcmp(first.pile[0].c,g.b.pile[0].c,24));
        assert(g.b.score==(i==4?80:100));
    }
    advance(&g,10);assert(g.b.score==78);
    assert(undo(&g)&&g.b.score==98&&!undo(&g));
    g.opt.mode=VEGAS;
    for(int n=1;n<=3;n+=2) {
        g.opt.draw=n;deal(&g,42);assert(g.b.score==-52);
        for(int pass=0;pass<n;pass++) {
            while(g.b.pile[STOCK].n) assert(stock(&g));
            assert(stock(&g)==(pass+1<n));
        }
        check(&g);
    }
    g.opt.keep=1;deal(&g,1);assert(g.b.score==-104);
}
static void moves(void) {
    Game g={0};Pile *p=g.b.pile;
    p[TABLE]=(Pile){3,1,{12,24,10}};
    p[TABLE+1]=(Pile){1,0,{51}};
    assert(!legal(&g,TABLE,0,TABLE+1));
    p[TABLE].c[2]=11;
    assert(!legal(&g,TABLE,1,TABLE+1));
    p[TABLE].c[2]=10;
    assert(!legal(&g,-1,1,TABLE+1)&&!legal(&g,TABLE,-1,TABLE+1));
    assert(!stock(&g)&&!g.b.moves);
    assert(!legal(&g,TABLE,2,TABLE+1));
    assert(!legal(&g,TABLE,1,TABLE+2));
    assert(transfer_cards(&g,TABLE,1,TABLE+1));
    assert(p[TABLE+1].n==3 && top(p+TABLE+1)==10);
    assert(expose(&g,TABLE)&&g.b.score==5);
    assert(transfer_cards(&g,TABLE,0,TABLE+2));
    assert(undo(&g)&&p[TABLE].n==1);
    for(int n=0;n<4;n++) {
        p[BASE+n].n=13;
        for(int j=0;j<13;j++) p[BASE+n].c[j]=(uint8_t)(13*n+j);
    }
    p[BASE].n=12;p[TABLE+1].n=0;
    g.opt.timed=1;g.seconds=100;
    check(&g);
    assert(send_home(&g,TABLE)&&g.won&&complete(&g)==52&&g.b.score==7015);
    check(&g); assert(undo(&g)&&!g.won); check(&g);
}
int main(void) {
    deals();recycle();moves();full_game();
    for(int status=0;status<=1;status++) for(int d=0;d<=6;d++) for(int n=1;n<=13;n++) {
        Pile p={0};p.n=(uint8_t)(d+n);p.down=(uint8_t)d;
        assert(card_y(&p,p.n-1,status)+CH<(status?BAR:341));
        for(int j=1;j<p.n;j++)
            assert(card_y(&p,j,status)-card_y(&p,j-1,status)>=(j>d?6:1));
    }
    return 0;
}
