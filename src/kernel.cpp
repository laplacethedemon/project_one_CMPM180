/* kernel.cpp -- the program, densely written.
 *
 * This is the input to tools/shape.py, which re-flows these tokens into the
 * letterforms of src/main.cpp without altering a single one of them. Read
 * doc/readable.cpp instead if you want to understand what it does.
 *
 * No string literal here contains a space: a space inside a literal would
 * punch a visible hole in the letterforms downstream. Pen-up in the font data
 * is '|' (124) and the space between words is '_' (95).
 */

#include <SDL2/SDL.h>
#include <GL/gl.h>
#include <cmath>
#include "veneer.h"

S CC fn[] = {
"000415354440|0242","000535443303|3342413000","451504011040",
"00053544413000","45050040|0333","450500|0333","451504011030414222",
"0005|4045|0343","0040|2025|0545","4541301001","0005|4502|1340",
"050040","0005234540","00054045","103041443515040110","000535443303",
"103041443515040110|3140","000535443303|2340","4515040342413000",
"0545|2520","050110304145","052045","0510233045","0045|0540",
"052345|2320","05450040","103041443515040110|0144","042520|0040",
"041535440040","0545234241301001","30350242","4505033342413000",
"45150401103041423303","054510","13041535443313|1302011030414233",
"10304144351504031242"};

S CC gy(char c){return c>='A'&&c<='Z'?fn[c-'A']:c>='0'&&c<='9'?fn[26+c-'0']:
c=='?'?"0415354422|2120":c=='!'?"2522|2120":c=='.'?"1020":c=='-'?"1232":
c==39?"2514":"";}

S void bm(F ax,F ay,F bx,F by,F th,F dp,F r,F g,F b){
F dx=bx-ax,dy=by-ay,l=W(dx*dx+dy*dy);
if(l<1e-6f){dx=1;dy=0;l=1;}
dx/=l;dy/=l;
ax-=dx*th*.5f;ay-=dy*th*.5f;bx+=dx*th*.5f;by+=dy*th*.5f;
F px=-dy*th*.5f,py=dx*th*.5f;
F x[4]={ax+px,bx+px,bx-px,ax-px},y[4]={ay+py,by+py,by-py,ay-py};
B;K(r,g,b);
for(I i=0;i<4;i++)V(x[i],y[i],0);
K(r*.28f,g*.28f,b*.28f);
for(I i=3;i>=0;i--)V(x[i],y[i],-dp);
for(I i=0;i<4;i++){I j=i+1&3;F s=i&1?.45f:.72f;K(r*s,g*s,b*s);
V(x[i],y[i],0);V(x[j],y[j],0);V(x[j],y[j],-dp);V(x[i],y[i],-dp);}
E;}

S F ch(char c,F th,F dp,F r,F g,F b){
CC p=gy(c);F w=0;
while(*p){
if(*p==124){p++;continue;}
F ax=p[0]-48,ay=p[1]-48;
if(ax>w)w=ax;
p+=2;
while(*p&&*p!=124){F bx=p[0]-48,by=p[1]-48;if(bx>w)w=bx;
bm(ax,ay,bx,by,th,dp,r,g,b);ax=bx;ay=by;p+=2;}}
return c==95?3.f:w+2;}

S F ms(CC s){
F w=0;
for(;*s;s++){F v=0;I ph=0;
for(CC q=gy(*s);*q;q++){if(*q==124){ph=0;continue;}
if(!ph&&*q-48>v)v=*q-48;ph^=1;}
w+=*s==95?3.f:v+2;}
return w;}

S void tx(CC s,F th,F dp,F r,F g,F b){
P;X(-ms(s)*.5f,0,0);
for(;*s;s++)X(ch(*s,th,dp,r,g,b),0,0);
Q;}

S F hs(I i,I k){U n=(U)(i*HA)^(U)(k*HB);n=n<<13^n;n=n*(n*n*HC+HD)+HE;
return (n&HM)/TW;}

S CC pm[] = {
"JUST_ONE_MORE","THE_FEED_HAS_NO_FLOOR","THE_THUMB_REMEMBERS",
"WHAT_THE_MIND_FORGOT","THEY_SELL_YOUR_HOURS","BY_THE_MILLISECOND",
"A_STREAK_IS_A_LEASH","WITH_A_FRIENDLY_NAME","THE_RED_DOT_KNOWS",
"WHERE_YOU_SLEEP","YOU_ARE_NOT_SCROLLING","YOU_ARE_BEING_SCROLLED",
"THE_FLOOR_WAS_NEVER_BUILT","NO_END_NO_END_NO_END","JUST_ONE_MORE"};

S CC nz[] = {
"MAYBE_LATER","SKIP_FOR_NOW","ONLY_2_LEFT","ARE_YOU_STILL_THERE?",
"5_MINUTES","PULL_TO_REFRESH","NO_THANKS_I_HATE_SAVING","ACCEPT_ALL",
"REMIND_ME_LATER","STREAK_LOST","SOMEONE_VIEWED_YOU","DON'T_MISS_OUT",
"LIMITED_TIME","UNLOCK_NOW","TURN_ON_NOTIFICATIONS","YOU'VE_BEEN_AWAY",
"JUST_ONE_MORE"};

S I pn=(I)(sizeof(pm)/sizeof(*pm)),nn=(I)(sizeof(nz)/sizeof(*nz));

I main(I,char**){
SI(IV);SA(DS,24);SA(DB,1);
WN*wd=CW("ADDICTION",WC,WC,1280,720,WO|WR);
CX(wd);SV(1);
EN(DT);EN(FG);
F bg[4]={.02f,.02f,.045f,1};
FI(FM,X2);FV(FC,bg);FF(FD,.0135f);
CL(bg[0],bg[1],bg[2],1);
F cz=0;I go=1;U lt=GT();
while(go){
EV e;
while(PE(&e)){
if(e.type==QT)go=0;
if(e.type==KD&&(e.key.keysym.sym==ES||e.key.keysym.sym==KQ))go=0;}
U nw=GT();F dt=(nw-lt)/1000.f;if(dt>.1f)dt=.1f;lt=nw;F t=nw/1000.f;
F sp=11.f+5.5f*M(t*.31f)+2.f*M(t*1.7f);
cz-=sp*dt;
I w,h;GD(wd,&w,&h);VP(0,0,w,h);CR(CB);
F as=h>0?(F)w/h:1.f,nr=.25f,tp=nr*.577f;
MM(PJ);LI();FR(-tp*as,tp*as,-tp,tp,nr,220.f);
MM(MV);LI();G(2.5f*M(t*.23f),0,0,1);X(0,0,-cz);
I nb=(I)O(-cz/7.f);
for(I i=-1;i<36;i++){
I sl=nb+i;if(sl<0)continue;
F z=-(F)sl*7.f,an=hs(sl,1)*TAU,rd=9.f+hs(sl,2)*7.f,pu=.55f+.45f*M(t*3.f+sl);
P;X(N(an)*rd,M(an)*rd,z);G((hs(sl,3)-.5f)*50.f,0,1,0);Y(.1f,.1f,.1f);
tx(nz[sl%nn],.55f,1.1f,.75f*pu,.1f*pu,.16f*pu);Q;}
I pb=(I)O(-cz/26.f);
for(I i=-1;i<9;i++){
I sl=pb+i;if(sl<0)continue;
F z=-(F)sl*26.f,sy=.6f*M(t*.7f+sl*1.3f);
P;X(0,sy,z);Y(.16f,.16f,.16f);tx(pm[sl%pn],.6f,1.4f,.85f,.9f,.98f);Q;}
SW(wd);}
SQ();return 0;}
