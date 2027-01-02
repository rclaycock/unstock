// SPDX-License-Identifier: GPL-3.0-only
// Controller-only, monophonic, 44.1 kHz. The source is the clean DI before
// the transport's boost, amp, drive and effects. No audio-thread allocation.
#pragma once
#include <stdint.h>
enum { TRING523=832, WIN523=256, MAXLAG523=288, STEP523=18 };
typedef struct {
    int16_t pcm[TRING523];
    unsigned write, fill, base, lag, sequence;
    float dc, pole1, pole2, pole3, prev, prev2, best, period;
    int note,cents,pending,ticks,miss,last;
} Pitch523;
_Static_assert(TRING523>WIN523+MAXLAG523+16*(MAXLAG523/STEP523+1),"correlation window lifetime");

static void track523(Pitch523 *p, float hz, int ref){
    if(!(hz>=38.5f && hz<=1385.f)){
        p->pending=p->ticks=0;
        if(p->miss<5)++p->miss;
        if(p->miss>=5)p->note=p->cents=0;
        return;
    }
    p->miss=0;
    float f=(float)ref;
    int note=69;
    while(hz<f*.971531941f){f*=.943874313f;--note;}
    while(hz>f*1.029302237f){f*=1.059463094f;++note;}
    float x=hz/f-1.f;
    float v=1731.23405f*x*(1.f+x*(-.5f+x*.333333333f));
    int c=(int)(v+(v>=0?.5f:-.5f));
    if(note!=p->pending){p->pending=note;p->ticks=0;p->last=c;}
    if(p->ticks<3)++p->ticks;
    if(p->ticks>=2){
        int d=c-p->last;
        if(d>-5&&d<5)c=(c+p->last+(c+p->last<0?-1:1))/2;
        p->note=note;p->cents=c;
    }
    p->last=(int)(v+(v>=0?.5f:-.5f));
}
// Signed normalised autocorrelation. Keep the ends of both windows fixed for
// a whole scan, even while new samples arrive. No modulo in the MAC loop.
static inline float correlate523(const Pitch523 *p,unsigned lag,unsigned step){
    unsigned i=p->base,j=(i>=lag?i:i+TRING523)-lag;
    float aa=0.f,bb=0.f,ab=0.f;
    for(unsigned k=0;k<WIN523;k+=step){
        float a=p->pcm[i],b=p->pcm[j];
        aa+=a*a;bb+=b*b;ab+=a*b;
        i+=step;if(i>=TRING523)i-=TRING523;
        j+=step;if(j>=TRING523)j-=TRING523;
    }
    return aa<(WIN523*38.f*38.f)/step?0.f:(2.f*ab)/(aa+bb);
}
static float sim523(const Pitch523 *p,unsigned lag){return correlate523(p,lag,1);}
static float offset523(float a,float b,float c){
    float den=2.f*b-a-c;
    if(den<=.000001f)return 0.f;
    float t=.5f*(c-a)/den;
    return t<-.5f?-.5f:t>.5f?.5f:t;
}
static void finish523(Pitch523 *p,int ref){
    float period=p->period;
    // A long baseline reduces sub-sample bias at the top of the fretboard.
    // Keep the short-lag estimate when the envelope is changing too quickly.
    for(int span=period<32.f?99:268;period>=7.5f && period<139.f && span<=268;span+=169){
        unsigned m=(unsigned)(span/period),n=(unsigned)(m*period+.5f);
        float a=sim523(p,n-1),b=sim523(p,n),c=sim523(p,n+1);
        for(int i=0;i<2;i++){
            if(a>b){--n;c=b;b=a;a=sim523(p,n-1);}
            else if(c>b){++n;a=b;b=c;c=sim523(p,n+1);}
            else break;
        }
        if(b>.68f&&b>=a&&b>=c)period=(n+offset523(a,b,c))/m;
    }
    track523(p,period>0.f?11025.f/period:0.f,ref);
}
static void feed523(Pitch523 *p,const int16_t *src,uint32_t seq,int ref){
    if(p->fill && seq!=p->sequence){
        p->write=p->fill=p->lag=0;p->note=p->cents=p->pending=p->ticks=0;
        p->dc=p->pole1=p->pole2=p->pole3=0.f;
    }
    p->sequence=seq+1;
    for(unsigned k=0;k<16;k++){
        float sum=0.f;
        for(unsigned j=0;j<4;j++){
            float s=*src++;
            p->dc+=.0028f*(s-p->dc);
            p->pole1+=.205f*(s-p->dc-p->pole1);
            p->pole2+=.205f*(p->pole1-p->pole2);
            p->pole3+=.205f*(p->pole2-p->pole3);
            sum+=p->pole3;
        }
        float z=sum*.25f;
        p->pcm[p->write]=(int16_t)(z>32767.f?32767.f:z< -32767.f?-32767.f:z);
        if(++p->write==TRING523)p->write=0;
    }
    if(p->fill<WIN523+MAXLAG523+1){p->fill+=16;return;}
    if(!p->lag){
        p->base=(p->write>=WIN523?p->write:p->write+TRING523)-WIN523;
        p->prev=p->prev2=p->period=0.f;p->best=.72f;p->lag=3;
    }
    for(unsigned k=0;k<STEP523;k++){
        float q=correlate523(p,p->lag,2),a=p->prev2,b=p->prev;
        if(p->lag>=8 && b>a && b>=q && b>.6f){
            float dt=offset523(a,b,q),score=b+.25f*(q-a)*dt;
            if(score>p->best+(p->period>0.f?.060f:0.f)){
                p->period=p->lag-1+dt;p->best=score;
            }
        }
        p->prev2=b;p->prev=q;
        if(++p->lag>MAXLAG523+1){
            finish523(p,ref);p->lag=0;return;
        }
    }
}
