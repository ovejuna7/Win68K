/* Finite binary64 helpers. On the SE/30 GCC supplies integer-only softfp
   operations. No guest pointers, selectors, or processor state here. */
#ifndef WIN68K_NUMERIC_H
#define WIN68K_NUMERIC_H
#include <stdint.h>
typedef union {double value;uint64_t bits;} RealBits;
static inline double magnitude(double x) {return x<0?-x:x;}
static inline double integer_round(double x,unsigned mode) {
    if(!(magnitude(x)<4503599627370496.0)) return x;
    int64_t i=(int64_t)x;
    double r=x-(double)i;
    switch(mode&3) {
    case 1:return (double)(i-(r<0));
    case 2:return (double)(i+(r>0));
    case 3:return (double)i;
    }
    if(magnitude(r)>0.5||(magnitude(r)==0.5&&(i&1))) i+=r<0?-1:1;
    return (double)i;
}
static inline double binary_scale(double x,int power) {
    if(power>2048) power=2048;
    if(power< -2048) power=-2048;
    while(power>1023) {x*=0x1p1023;power-=1023;}
    while(power< -1022) {x*=0x1p-1022;power+=1022;}
    RealBits factor={.bits=(uint64_t)(power+1023)<<52};
    return x*factor.value;
}
static inline double square_root(double x) {
    if(x==0) return x;
    RealBits r={.value=x};
    r.bits=(r.bits>>1)+UINT64_C(0x1ff8000000000000);
    double y=r.value;
    for(int i=0;i<7;i++) y=0.5*(y+x/y);
    return y;
}
static inline double log_two(double x) {
    int e=0;
    while(x>1.4142135623730951&&e<1024) {x*=0.5;e++;}
    while(x<0.7071067811865475&&e> -1075) {x*=2;e--;}
    double u=(x-1)/(x+1),term=u,sum=u;
    for(int i=3;i<25;i+=2) {term*=u*u;sum+=term/i;}
    return e+sum*2.8853900817779268;
}
static inline double exp_two_minus_one(double x) {
    double t=x*0.6931471805599453,term=t,sum=t;
    for(int i=2;i<=18;i++) {term*=t/i;sum+=term;}
    return sum;
}
static inline double circular(double x,unsigned cosine) {
    /* Reduce to +/- pi/4 before the series, keeping a separate low
       component of pi/2 to limit cancellation at quadrant boundaries. */
    int quadrant=(int)integer_round(x*0.63661977236758134,0);
    x=(x-quadrant*1.5707963267341256)-quadrant*6.077100506506192e-11;
    unsigned phase=(quadrant+cosine)&3;
    double term=x,s=x,c=1;
    for(int i=2;i<=22;i+=2) {
        c+=(term*=-x/i);
        s+=(term*=x/(i+1));
    }
    double value=phase&1?c:s;
    return phase&2?-value:value;
}
static inline double angle(double y,double x) {
    double a=magnitude(y),b=magnitude(x);
    int inverse=a>b;
    double z=inverse?b/a:b?a/b:0,base=0;
    if(z>0.41421356237309505) {z=(z-1)/(z+1);base=0.7853981633974483;}
    double term=z,sum=z;
    for(int i=3;i<=41;i+=2) {term*=-z*z;sum+=term/i;}
    sum+=base;
    if(inverse) sum=1.5707963267948966-sum;
    if(x<0) sum=3.141592653589793-sum;
    return y<0?-sum:sum;
}
#endif
