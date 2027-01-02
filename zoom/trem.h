/* SPDX-License-Identifier: GPL-3.0-or-later
 * Flick smooth, harmonic and rounded-square tremolo on the Zoom.
 * Preserve the original HT path when Width=0 and L/R=50. */
#define FLICK_FS 44100
#include "flick_core.h"
#define COUNT 7
#define HISTORY 0
#define COOKIE 0x464c5401u
typedef struct {Header h;Flick channel[2];float phase;} State;
static int valid(const State *s){return unit(s->phase) && s->phase<1.f;}
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(rounded)
#pragma FUNC_ALWAYS_INLINE(amp)
#endif
/* atan(25 sin p)/atan(25) on [-1,1]. Range reduction confines the
   odd minimax approximation to [0,1]. Evaluated at block edges. */
static inline float rounded(float x){
    float a=(x<0.f?-x:x)*25.f;
    float r=a>1.f?recip(a):a,z=r*r;
    float u=r*(.999866f+z*(-.3302995f+z*(.180141f+z*(-.085133f+z*.0208351f))));
    if(a>1.f)u=1.570796327f-u;
    u*=.653246f;
    if(u>1.f)u=1.f;
    return x<0.f?-u:u;
}
static inline float amp(float sine,float d,float shape){
    float v=shape>0.f?rounded(sine):sine;
    return 1.f-.5f*d*(1.f-v);
}
/* The entrypoint checks that state and stereo bus do not overlap. */
static void render(State *restrict s,float *history,float *restrict bus,float fade,float old_first){
    const float *p=s->h.p;
    float step=(.5f+11.5f*p[0])*(16.f/44100.f);
    float spread=.125f*p[5],shape=2.f*p[4]-1.f;
    float harmonic=1.f-(shape<0.f?-shape:shape),depth=1.25f*p[1];
    unsigned ch,i;
    (void)history;(void)old_first;
    for(ch=0;ch<2;ch++){
        float phase=s->phase+(ch?spread:-spread);
        if(phase<0.f)phase+=1.f;
        float v=flick_sin(phase),w=flick_sin(phase+step);
        float a=depth*v,dm=(depth*w-a)*.0625f;
        float g=amp(v,p[1],shape),dg=(amp(w,p[1],shape)-g)*.0625f;
        float side=ch?2.f*p[6]:2.f*(1.f-p[6]);
        float mix=fade*p[2]*(side>1.f?1.f:side),gain=2.f*p[3];
        /* The C674x can pipeline the filter and mix separately. Keep the
           filter running even on a dry side so mode and L/R changes retain
           their original history. Reuse one 16-frame buffer for both sides. */
        Flick *channel=&s->channel[ch];
        float filtered[16];
        for(i=0;i<16;i++){
            filtered[i]=flick_sample(channel,clean(bus[16*ch+i]),a);
            a+=dm;
        }
        if(mix==0.f){
            for(i=0;i<16;i++)bus[16*ch+i]=clean(bus[16*ch+i]);
            continue;
        }
        for(i=0;i<16;i++){
            float dry=clean(bus[16*ch+i]);
            float wet=gain*blend(g*dry,filtered[i],harmonic);
            float y=mix==1.f?wet:dry+mix*(wet-dry);
            bus[16*ch+i]=(y<8.f && y> -8.f)?y:dry;
            g+=dg;
        }
    }
    s->phase+=step;
    if(s->phase>=1.f)s->phase-=1.f;
}
