/* Win68K patience rules. The transition boundary is one user action.
   Board changes can be reverted once. The clock is outside that snapshot. */
#include "game.h"

static int foundation(int i) { return i>=BASE && i<TABLE; }
static int source_ok(int i) { return i>=WASTE && i<PILES; }

static void adjust(Board *board,int delta) {
    int total=board->score+delta;
    board->score=total>0?total:0;
}

static void begin_move(Game *game,int points,int dollars) {
    Board *board=&game->b;
    game->prev=*board;
    game->undo=1;
    ++board->moves;
    switch(game->opt.mode) {
    case STANDARD: adjust(board,points); break;
    case VEGAS: board->score+=dollars; break;
    }
}

int undo(Game *game) {
    if(!game->undo) return 0;
    game->won=0;
    game->undo=0;
    game->b=game->prev;
    return 1;
}

void advance(Game *game,unsigned elapsed) {
    if(game->won || !game->b.moves || !game->opt.timed) return;
    unsigned old=game->seconds;
    game->seconds+=elapsed;
    if(game->opt.mode!=STANDARD) return;
    int cost=2*((int)(old/10)-(int)(game->seconds/10));
    adjust(&game->b,cost);
    if(game->undo) adjust(&game->prev,cost);
}

/* Keep the project's deterministic xorshift32 / Fisher-Yates sequence
   so existing recorded deals and the independent Lua solver still agree. */
void deal(Game *game,unsigned seed) {
    int bank=game->opt.keep?game->b.score:0;
    game->seed=seed?seed:1;
    game->seconds=0;
    game->won=0;
    game->undo=0;
    game->b=(Board){.score=game->opt.mode==VEGAS?bank-52:0};
    unsigned state=game->seed;
    uint8_t order[FACE];
    for(int i=0;i<FACE;++i) order[i]=(uint8_t)i;
    for(unsigned left=FACE;left>1;--left) {
        state^=state<<13;
        state^=state>>17;
        state^=state<<5;
        unsigned swap=state%left;
        uint8_t last=order[left-1];
        order[left-1]=order[swap];
        order[swap]=last;
    }
    Pile *columns=&game->b.pile[TABLE];
    int remaining=FACE;
    for(int level=0;level<7;++level) {
        for(int col=level;col<7;++col) {
            columns[col].c[level]=order[--remaining];
            columns[col].n=(uint8_t)(level+1);
            columns[col].down=(uint8_t)level;
        }
    }
    Pile *draw=&game->b.pile[STOCK];
    while(draw->n<remaining) {
        draw->c[draw->n]=order[draw->n];
        ++draw->n;
    }
}

int stock(Game *game) {
    int batch=game->opt.draw;
    if(batch!=1 && batch!=3) return 0;
    Pile *deck=&game->b.pile[STOCK],*shown=&game->b.pile[WASTE];
    if(!deck->n) {
        if(!shown->n || (game->opt.mode==VEGAS && game->b.passes+1>=batch)) return 0;
        begin_move(game,batch==1?-100:game->b.passes>=3?-20:0,0);
        ++game->b.passes;
        deck->n=shown->n;
        for(int i=0;i<deck->n;++i) deck->c[i]=shown->c[deck->n-1-i];
        shown->n=0;
    } else {
        begin_move(game,0,0);
        do {
            --deck->n;
            shown->c[shown->n]=deck->c[deck->n];
            ++shown->n;
        } while(--batch && deck->n);
    }
    return 1;
}

int expose(Game *game,int i) {
    if(i<TABLE || i>=PILES) return 0;
    Pile *column=&game->b.pile[i];
    if(!column->down || column->down!=column->n) return 0;
    begin_move(game,5,0);
    --column->down;
    return 1;
}

static int stacks(int base,int next) {
    return red(base)!=red(next) && rank(base)==1+rank(next);
}

int legal(const Game *game,int from,int cut,int to) {
    if(!source_ok(from) || to<BASE || to>=PILES || from==to) return 0;
    const Pile *a=&game->b.pile[from], *b=&game->b.pile[to];
    if(cut<a->down || cut>=a->n || a->n-cut+b->n>FACE) return 0;
    int single=cut+1==a->n;
    if(!single && from<TABLE) return 0;
    int card=a->c[cut];
    if(foundation(to)) {
        if(!single || foundation(from) || rank(card)!=b->n) return 0;
        return !b->n || suit(top(b))==suit(card);
    }
    for(int i=cut+1;i<a->n;++i)
        if(!stacks(a->c[i-1],a->c[i])) return 0;
    if(b->n==0) return rank(card)==12;
    return b->down<b->n && stacks(top(b),card);
}

int complete(const Game *game) {
    const Pile *homes=&game->b.pile[BASE];
    return homes[0].n+homes[1].n+homes[2].n+homes[3].n;
}

int transfer_cards(Game *game,int from,int cut,int to) {
    if(!legal(game,from,cut,to)) return 0;
    Pile *a=&game->b.pile[from], *b=&game->b.pile[to];
    int home=foundation(to), back=foundation(from);
    int points=home?10:back?-15:from==WASTE?5:0;
    begin_move(game,points,5*(home-back));
    int count=a->n-cut;
    for(int i=0;i<count;++i) b->c[b->n+i]=a->c[cut+i];
    b->n=(uint8_t)(b->n+count);
    a->n=(uint8_t)cut;
    if(home && complete(game)==FACE) {
        game->won=1;
        if(game->opt.timed && game->opt.mode==STANDARD && game->seconds>=30)
            adjust(&game->b,35*(int)(20000u/game->seconds));
    }
    return 1;
}

int send_home(Game *game,int from) {
    if(!source_ok(from)) return 0;
    int index=game->b.pile[from].n-1;
    for(int target=BASE;target<TABLE;++target)
        if(transfer_cards(game,from,index,target)) return 1;
    return 0;
}

int card_y(const Pile *pile,int index,int status) {
    int budget=(status?BAR:341)-1-CH-ROW;
    int open=(int)pile->n-pile->down-1;
    int pitch=3*pile->down+6*open<=budget?3:1;
    if(index<=pile->down || open<=0) return ROW+pitch*index;
    int start=pitch*pile->down;
    int span=budget-start;
    if(span>15*open) span=15*open;
    return ROW+start+span*(index-pile->down)/open;
}
