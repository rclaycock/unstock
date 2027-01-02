/* SPDX-License-Identifier: GPL-3.0-or-later */
#define FLICK_FS 44100
#include "flick_core.h"
#define COUNT 4
#define HISTORY 0
#define COOKIE 0x464C4B31u
typedef struct { Header h; Flick chan[2]; float phase; } State;
static int valid(const State *s){return unit(s->phase)&&s->phase<1.f;}
static void render(State *s,float *history,float *bus,float fade,float old_first){
    const float *p=s->h.p;
    float step=(.5f+11.5f*p[0])*(16.f/44100.f);
    float a=1.25f*p[1]*flick_sin(s->phase);
    float dm=(1.25f*p[1]*flick_sin(s->phase+step)-a)*.0625f;
    float gain=2.f*p[3],mix=fade*p[2];
    unsigned ch,i;
    (void)history;(void)old_first;
    for(ch=0;ch<2;ch++){
        float mod=a;
        for(i=0;i<16;i++){
            float dry=clean(bus[16*ch+i]);
            float wet=flick_sample(&s->chan[ch],dry,mod);
            float y=blend(dry,gain*wet,mix);
            bus[16*ch+i]=y<8.f&&y> -8.f?y:dry;
            mod+=dm;
        }
    }
    s->phase+=step;
    if(s->phase>=1.f)s->phase-=1.f;
}
