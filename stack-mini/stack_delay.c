/* SPDX-License-Identifier: GPL-3.0-or-later
 * 44.1 kHz adaptations of drum echo, Oil Can and Pitch Delay.
 * The three share one floating point line with the PocketStack delays.
 * Age validity replaces clearing 64 KiB while playing.
 */
#include "mini.h"
#define RATIO ((float)FS/96000.f)
enum { DRUM_DELAY=7,OIL=8,PITCH=9 };
typedef struct {
    unsigned index,age,p,q;
    float mix,feed,time,wet,gain,dc,b[4],last[4],heads[4],phase,speed;
} Echo44;
static Echo44 state;
static inline float lerp(float a,float b,float t){return a+t*(b-a);}
static inline float lp(float g){return g/(g+(1.f-g)*RATIO);}
static inline float pole(float hz){return hz/(hz+30558.f*RATIO);}
static inline float readtap(const __fp16 *ring,unsigned pos,unsigned age,float t){
    unsigned n=(unsigned)t;
    if(n>age)return 0;
    float a=ring[(pos-n)&32767u];
    float b=age==n?0.f:ring[(pos-n-1)&32767u];
    return lerp(a,b,t-n);
}
static inline float two(float phase){
    float a=1.f-4.f*__builtin_fabsf(-.5f+phase);
    return a*(2.f-__builtin_fabsf(a));
}
static inline float filtered(Echo44 *s,unsigned i,float x,float g){
    float v=g*(x+s->last[i])+(1.f-2.f*g)*s->b[i];
    s->last[i]=x;s->b[i]=v;
    return v;
}
static inline unsigned tick(Echo44 *s){
    if(s->age<32768)s->age++;
    return s->index++&32767u;
}
static void drum_delay(Echo44 *s,__fp16 *mem,float *x,const float *p){
    unsigned mask=(unsigned)p[1]|((unsigned)p[2]<<2);
    unsigned n=0;
    for(unsigned j=0;j<4;j++)n+=(mask>>j)&1;
    if(n==0)n=1;
    float ratio=1.f/n,norm=__builtin_sqrtf(n),target[4];
    for(unsigned j=0;j<4;j++)target[j]=(mask>>j)&1?ratio:0.f;
    float time=(FS/4000.f)*(p[0]<1?1:p[0]);
    float tone=lp(.096f+.004f*p[4]);
    for(unsigned i=0;i<64;i++){
        unsigned age=s->age,pos=tick(s);
        float g=age?.006519f:1.f;
        s->mix=lerp(s->mix,p[5]*.01f,g);
        s->gain=lerp(s->gain,norm,g);
        s->feed=lerp(s->feed,.0094f*p[3],age?.004349f:1.f);
        float dry=x[i],v=dry+s->feed*s->wet;
        v=v/(1.f+.32f*__builtin_fabsf(v));
        s->dc=lerp(s->dc,v,.01042f);
        s->last[0]=lerp(s->last[0],v-s->dc,tone);
        mem[pos]=s->last[0];
        float e=time-s->time,w=__builtin_fabsf(e);
        if(!age||w<.008f)s->time=time;
        else s->time+=w<24.f*RATIO?(e>0?.008f:-.008f):(.00024f/RATIO)*e;
        float y=0;
        for(unsigned j=0;j<4;j++){
            s->heads[j]=lerp(s->heads[j],target[j],g);
            y+=s->heads[j]*readtap(mem,pos,age,(j+1)*s->time);
        }
        s->wet=y;
        float a=s->mix<.5f?1.f:2.f*(1.f-s->mix),b=s->mix<.5f?2.f*s->mix:1.f;
        x[i]=a*dry+b*s->gain*y;
    }
}
static void oil(Echo44 *s,__fp16 *mem,float *x,const float *p){
    float high=pole(.65f*p[5]+58.f),g=pole(69.f*p[4]+2400.f),h=pole(64.5f*p[4]+1550.f);
    float time=p[0]*(FS/1000.f),fluid=.0001f*p[3]*p[3],heat=.0018f*p[5]*p[5];
    for(unsigned i=0;i<64;i++){
        unsigned age=s->age,pos=tick(s);
        float k=age?.002176f:1.f,dry=x[i];
        s->mix=lerp(s->mix,p[1]*.01f,k);
        s->feed=lerp(s->feed,p[2]*.0078f,k);
        mem[pos]=dry+s->feed*s->wet;
        s->time=lerp(s->time,time,age?.00087054f:1.f);
        s->gain=lerp(s->gain,fluid,k);
        s->p=(s->p+(unsigned)(.5f+9060.f/RATIO))&1073741823u;
        s->q=(s->q+(unsigned)(.5f+42167.f/RATIO))&1073741823u;
        float w=268.f*two(s->p/1073741824.f)+43.f*two(s->q/1073741824.f);
        float v=readtap(mem,pos,age,s->time+RATIO*s->gain*w);
        v-=filtered(s,0,v,high);
        v=filtered(s,1,v,g);v=filtered(s,2,v,h);
        s->wet=v/__builtin_sqrtf(1.f+heat*v*v);
        x[i]=lerp(dry,s->wet,s->mix);
    }
}
static void pitch(Echo44 *s,__fp16 *mem,float *x,const float *p){
    float mix=p[5]*.01f,tone=lp(.0045f*p[4]+.075f);
    float target=(4800.f+240.f*p[0])*RATIO;
    unsigned mode=(unsigned)p[1];
    float speed=(mode>1?1.f/3.f:.5f)*((mode&1)?-1.f:1.f);
    float slew=1.f/(1.f+(FS/1000.f)*p[2]);
    float window=4000.f*RATIO;
    for(unsigned i=0;i<64;i++){
        unsigned age=s->age,pos=tick(s);
        s->time=lerp(s->time,target,age?.0011316f:1.f);
        float t=s->time,t2=2.f*t;
        float tap=readtap(mem,pos,age,t2);
        s->feed=lerp(s->feed,.0055f*p[3]*tap,tone);
        float dry=x[i];
        mem[pos]=dry+s->feed;
        s->speed=lerp(s->speed,speed,age?slew:1.f);
        s->phase+=s->speed/window;
        if(s->phase<0.f)s->phase+=1.f;
        if(s->phase>=1.f)s->phase-=1.f;
        float shift=window*(s->phase-.5f);
        float other=shift+(s->phase<.5f?.5f:-.5f)*window;
        float blend=__builtin_fabsf(2.f*s->phase-1.f);
        float a=lerp(readtap(mem,pos,age,t-shift),readtap(mem,pos,age,t-other),blend);
        float b=lerp(readtap(mem,pos,age,t2+shift),readtap(mem,pos,age,t2+other),blend);
        s->wet=lerp(s->wet,a+.74f*b,tone);
        x[i]=lerp(dry,s->wet,mix);
    }
}
int mini_delay_valid(const Controls *p){
    const float *d=p->d;
    if(p->delay>PITCH)return 0;
    for(unsigned k=0;k<6;k++){
        float lo=0,hi=100;
        if(p->delay==DRUM_DELAY){if(!k)hi=675;else if(k<3)hi=3;}
        if(p->delay==OIL&&!k){lo=20;hi=600;}
        if(p->delay==PITCH&&k==1)hi=3;
        if(!(d[k]>=lo&&d[k]<=hi))return 0;
        if(((p->delay==DRUM_DELAY&&(k==1||k==2))||(p->delay==PITCH&&k==1))&&d[k]!=(int)d[k])return 0;
    }
    return 1;
}
void mini_delay(__fp16 *mem,float *x,const Controls *p,unsigned fresh){
    if(fresh)state=(Echo44){0};
    if(p->delay==DRUM_DELAY)drum_delay(&state,mem,x,p->d);
    if(p->delay==OIL)oil(&state,mem,x,p->d);
    if(p->delay==PITCH)pitch(&state,mem,x,p->d);
}
