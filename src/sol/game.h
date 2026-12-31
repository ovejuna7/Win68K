#ifndef SOL_GAME_H
#define SOL_GAME_H
#include <stdint.h>
enum { STOCK, WASTE, BASE, TABLE=6, PILES=13, FACE=52, CW=71, CH=96,
       TOP=41, ROW=142, BAR=322 };
enum { STANDARD, VEGAS, NO_SCORE };
typedef struct { uint8_t n,down,c[52]; } Pile;
typedef struct { Pile pile[PILES]; int score,passes,moves; } Board;
typedef struct { int draw,mode,timed,status,outline,keep,back; } Options;
typedef struct { Board b,prev; Options opt; unsigned seed,seconds; int undo,won; } Game;
static inline int rank(int c) { return c%13; }
static inline int suit(int c) { return c/13; }
static inline int red(int c) { return suit(c)==1||suit(c)==2; }
static inline int top(const Pile *p) { return p->n?p->c[p->n-1]:-1; }
void deal(Game *,unsigned);
int stock(Game *);
int expose(Game *,int);
int legal(const Game *,int,int,int);
int transfer_cards(Game *,int,int,int);
int send_home(Game *,int);
int undo(Game *);
void advance(Game *,unsigned);
int card_y(const Pile *,int,int);
int complete(const Game *);
#endif
