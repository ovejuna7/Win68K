#include "../core/se30_layout.h"
/* Standard keyboard and immediate execution, with a compact scientific panel.
   No FPU required. The SE/30 build uses GCC software double arithmetic. */
#include "ui.h"
static struct {
    double value,left,right,memory;
    char digits[28],op,repeat;
    int entering,error,wide,operand;
} cal;
static const char *const edit[]={"Copy\tCtrl+C","Paste\tCtrl+V",0};
static const char *const view[]={"Scientific","Standard",0};
static const char *const help[]={"Contents","","About Calculator...",0};
static const Menu bar[]={{"Edit",3,152,edit},{"View",53,132,view},{"Help",258,174,help},{0}};
static const char *const labels[]={
    "MC","7","8","9","/","sqrt","MR","4","5","6","*","%",
    "MS","1","2","3","-","1/x","M+","0","+/-",".","+","=",
    "Back","CE","C","pi","x^2","x^3","n!","sin","cos","tan","mod"};
static const char keys[]="q789/rw456*%s123-iM0~.+=\bECp23!abcm";
Box calc_box;
static Box body(void) { return calc_box; }
static Box keybox(int i) {
    int x=body().x+13+(cal.wide?148:0);
    if(i<24) return BOX(x+i%6*49,calc_box.y+122+i/6*36,43,30);
    if(i<27) return BOX(x+64+(i-24)*76,calc_box.y+84,70,28);
    return BOX(calc_box.x+14+(i-27)%2*65,calc_box.y+122+(i-27)/2*36,57,30);
}
static double magnitude(double d) {return d<0?-d:d;}
static void format(double v,char *s) {
    if(v<0) {*s++='-';v=-v;}
    if(!v) {append(s,"0.");return;}
    int exp=0;
    while(v>=10) {v/=10;exp++;}
    while(v<1) {v*=10;exp--;}
    v+=0.000000000005;
    if(v>=10) {v/=10;exp++;}
    int sci=exp>=12||exp< -5,point=sci?0:exp;
    if(point<0) {
        *s++='0';*s++='.';
        for(int i=-1;i>point;i--) *s++='0';
    }
    for(int i=0;i<12;i++) {
        int n=(int)v;*s++='0'+n;v=(v-n)*10;
        if(i==point) *s++='.';
    }
    while(s[-1]=='0') s--;
    if(sci) {
        *s++='e';*s++=exp<0?'-':'+';
        decimal(s,exp<0?-exp:exp);
    } else *s=0;
}
static void result(double v) {
    if(!(magnitude(v)<1e100)) {cal.error=1;return;}
    cal.value=v;cal.entering=0;cal.operand=1;format(v,cal.digits);
}
static void parse(void) {
    double v=0,scale=1;
    int dot=0;
    for(const char *p=cal.digits;*p;p++) {
        if(*p=='.') dot=1;
        else if(*p>='0'&&*p<='9') {
            v=v*10+*p-'0';if(dot) scale*=10;
        }
    }
    cal.value=(cal.digits[0]=='-'?-v:v)/scale;
}
static void binary(char op,double a,double b) {
    if(op=='+') result(a+b);
    if(op=='-') result(a-b);
    if(op=='*') result(a*b);
    if(op=='/'||op=='m') {
        if(!b) cal.error=2;
        else if(op=='/') result(a/b);
        else if(magnitude(a/b)>2147483647.) cal.error=1;
        else result(a-(int)(a/b)*b);
    }
}
static double sine(double v) {
    if(magnitude(v)>1e9) {cal.error=1;return 0;}
    v-=360*(int)(v/360);
    if(v>180) v-=360;
    if(v< -180) v+=360;
    double x=v*0.017453292519943295,h=x,sum=x;
    for(int i=2;i<=26;i+=2) {h*=-x*x/(i*(i+1));sum+=h;}
    return magnitude(sum)<1e-14?0:sum;
}
static void press(int k) {
    if(k=='C') {
        cal.value=cal.left=cal.right=0;cal.error=cal.op=cal.repeat=0;
        result(0);return;
    }
    if(k=='E') {cal.error=0;result(0);cal.entering=1;cal.digits[1]=0;return;}
    if(cal.error) return;
    double a=cal.value;
    if((k>='0'&&k<='9')||k=='.'||k==8) {
        if(k==8&&!cal.entering) return;
        if(!cal.entering) {cal.digits[0]=0;cal.entering=1;cal.repeat=0;}
        int n=pm_len(cal.digits);
        if(k==8) {
            if(n) cal.digits[--n]=0;
            if(!n||(n==1&&cal.digits[0]=='-')) append(cal.digits,"0");
        } else {
            if(k=='.') {
                for(int i=0;i<n;i++) if(cal.digits[i]=='.') return;
                if(!n) cal.digits[n++]='0';
            } else if(n==1&&cal.digits[0]=='0') n=0;
            if(n>=12) return;
            cal.digits[n++]=k;cal.digits[n]=0;
        }
        parse();cal.operand=1;return;
    }
    if(k=='+'||k=='-'||k=='*'||k=='/'||k=='m') {
        if(cal.op&&cal.operand) binary(cal.op,cal.left,a);
        cal.op=k;cal.left=cal.value;cal.entering=cal.repeat=cal.operand=0;return;
    }
    if(k=='='||k==13) {
        if(cal.op) {
            cal.repeat=cal.op;cal.right=a;cal.op=0;
            binary(cal.repeat,cal.left,a);
        } else if(cal.repeat) binary(cal.repeat,a,cal.right);
        cal.entering=0;return;
    }
    if(k=='q') {cal.memory=0;return;}
    if(k=='s'||k=='M') {
        double m=k=='s'?a:cal.memory+a;
        if(magnitude(m)>=1e100) cal.error=1;else cal.memory=m;
        cal.entering=0;return;
    }
    if(k=='w') result(cal.memory);
    else if(k=='~') result(-a);
    else if(k=='%') result((cal.op?cal.left:1)*a/100);
    else if(k=='i') binary('/',1,a);
    else if(k=='r') {
        if(a<0) {cal.error=1;return;}
        double v=a>1?a:1;
        if(a) for(int i=0;i<550;i++) {double t=(v+a/v)*.5;if(t==v) break;v=t;}
        result(a?v:0);
    } else if(k=='p') result(3.141592653589793);
    else if(k==200) result(a*a);
    else if(k==201) result(a*a*a);
    else if(k=='!') {
        if(a<0||a>69||a!=(int)a) cal.error=1;
        else {double f=1;for(int i=2;i<=a;i++) f*=i;result(f);}
    } else if(k=='a') result(sine(a));
    else if(k=='b') result(sine(a+90));
    else if(k=='c') binary('/',sine(a),sine(a+90));
    else return;
    cal.repeat=0;
}
void calc_start(void) {
    ui_reset();app.mode=CALCULATOR;press('C');
    calc_box=BOX(cal.wide?25:task_has(WIN16)?12:99,task_has(WIN16)?44:32,cal.wide?462:314,278);
}
static const char *display_value(void) {
    return cal.error==2?"Cannot divide by zero.":cal.error?"Invalid input or overflow.":cal.digits;
}
void calc_event(int k,int x,int y) {
    Box b=body();
    if(modal) {modal=0;return;}
    int cmd=menus(bar,b,k,x,y);
    if(!cmd) return;
    if(cmd==101||k==(CTRL|'C')) {append(clipboard,display_value());return;}
    if(cmd==102||k==(CTRL|'V')) {
        for(int i=0;clipboard[i]&&i<128;i++) {
            int ch=clipboard[i];
            if((ch>='0'&&ch<='9')||ch=='.'||ch=='+'||ch=='-'||ch=='*'||ch=='/'||ch=='=') press(ch);
            if(!i&&ch=='-') {press('C');press('0');press('-');}
        }
        if(clipboard[0]=='-') press('=');
        return;
    }
    if(cmd==201||cmd==202) {cal.wide=cmd==201;
        calc_box.w=cal.wide?462:314;
        calc_box.x=cal.wide?25:99;
        return;}
    if(cmd>300) {modal=cmd;return;}
    if(k==K_ESC||inside(BOX(b.x,b.y,20,18),x,y)) {task_close(CALCULATOR);return;}
    if(x>=0) {
        for(int i=0;i<(cal.wide?35:27);i++) if(inside(keybox(i),x,y))
            press(i==28?200:i==29?201:keys[i]);
    } else press(k=='R'?'r':k=='I'?'i':k=='Q'?'q':k=='W'?'w':k=='S'?'s':k);
}
void calc_paint(void) {
    Box b=body();
    ui_rect(b.x+3,b.y+3,b.w,b.h,INK);
    window(b,"Calculator",bar,CALCULATOR);
    int right=b.x+b.w-14;
    ui_frame(BOX(b.x+13,b.y+46,b.w-27,30),WHITE);
    const char *s=display_value();
    ui_text(right-7-ui_width(s,0),b.y+53,s,INK,0);
    int x=keybox(0).x;
    ui_frame(BOX(x+4,b.y+87,35,22),WHITE);
    if(cal.memory) center(x+22,b.y+90,"M",INK,0);
    if(cal.wide) ui_text(b.x+17,b.y+92,"Degrees",INK,1);
    for(int i=0;i<(cal.wide?35:27);i++) {
        Box r=keybox(i);
        ui_frame(r,WHITE);ui_rect(r.x+2,r.y+r.h-2,r.w-3,1,INK);
        ui_rect(r.x+r.w-2,r.y+2,1,r.h-3,INK);
        int pic=i==24?0:i==5?1:i==17?2:i==28?3:i==27?4:-1;
        if(pic>=0) sprite(r.x+r.w/2-8,r.y+8,KEYS+24*pic,2,0,16,12,INK);
        else center(r.x+r.w/2,r.y+6,labels[i],INK,0);
    }
    dropdown(bar,b,popup==2?(cal.wide?1:2):0);
    if(modal) message("Calculator",modal==301?"Enter = result, R = root, I = reciprocal, C = clear.":"Calculator   /   Win68K for Macintosh",CALC_ICON);
    volatile unsigned *t=(volatile unsigned *)SE30_TRACE;
    t[62]=(uintptr_t)display_value();t[63]=cal.wide;
}
