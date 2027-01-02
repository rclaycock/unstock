/* SPDX-License-Identifier: GPL-3.0-or-later
 * Brown 61. Adapted from TONEX Stack 6, src/dsp/valve_trem.inc and
 * levels6.inc, for the MS-50G+ 44.1 kHz stereo bus.
 * Rate Depth Level Shape Bias Bands Drive Width L/R. Fully wet on each
 * selected side. The dry side stays at unity independently of Level. */
#include "brown61_tables.h"
#define COUNT 9
#define HISTORY 0
#define COOKIE 0x42613631u
typedef struct {
    float plate,bass,band,bright,common,dc,low_in,high_in,last;
} BrownPath;
typedef struct {Header h; BrownPath channel[2]; float phase;} State;
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(valid)
#endif
static int valid(const State *s){return unit(s->phase) && s->phase<1.f;}
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(br_clamp)
#pragma FUNC_ALWAYS_INLINE(br_lookup)
#pragma FUNC_ALWAYS_INLINE(br_plate)
#pragma FUNC_ALWAYS_INLINE(br_rc)
#pragma FUNC_ALWAYS_INLINE(br_level)
#pragma FUNC_ALWAYS_INLINE(br_control)
#endif
static inline float br_clamp(float v,float lo,float hi){
    v=v>=lo?v:lo;
    return v>hi?hi:v;
}
static inline float br_lookup(const float *table,float pos){
    int i=(int)pos;
    return table[i]+(pos-(float)i)*(table[i+1]-table[i]);
}
static inline float br_plate(float grid){
    return br_lookup(br_loaded_current,br_clamp((grid+2.f)*64.f,0.f,511.999f));
}
static inline float br_rc(float *memory,float x,float g){
    float u=(x-*memory)*g;
    float value=*memory+u;
    *memory=value+u;
    return value;
}
/* Static gain trim. The level correction follows the controls, never
 * measured signal energy, so it cannot undo the tremolo envelope. */
static inline float br_level(float depth,float bias,float shape){
    static const float scale[6]={1.2984f,1.3734f,1.4362f,1.4635f,1.4433f,1.4433f};
    float norm=br_lookup(scale,depth*4.f);
    float b=2.f*bias-1.f;
    float g=norm*(1.f+depth*(b<0.f?-.022f*b:-.075f*b*(2.f-b)));
    /* At the sine endpoint the measured shape offset is zero. */
    if(shape<1.f){
        static const float db[5][5][2]={
            {{0,0},{.07f,-.03f},{.33f,-.12f},{.79f,-.32f},{1.36f,-.61f}},
            {{0,0},{.06f,-.02f},{.29f,-.12f},{.68f,-.30f},{1.17f,-.56f}},
            {{0,0},{0,-.02f},{-.01f,-.09f},{.19f,-.17f},{.67f,-.26f}},
            {{0,0},{-.06f,-.02f},{-.26f,-.07f},{-.29f,-.14f},{.14f,-.17f}},
            {{0,0},{-.12f,-.01f},{-.60f,-.04f},{-.99f,-.16f},{-.74f,-.22f}}
        };
        static const float lo[]={0,.5f,.62f,.75f},inv[]={2.f,100.f/12.f,100.f/13.f,4.f};
        int i=bias<.5f?0:bias<.62f?1:bias<.75f?2:3;
        int j=depth>=1.f?3:(int)(depth*4.f);
        float t=(bias-lo[i])*inv[i],d=4.f*depth-j,delta[2];
        for(int k=0;k<2;k++){
            float a=db[i][j][k],c=db[i+1][j][k];
            a+=d*(db[i][j+1][k]-a);
            c+=d*(db[i+1][j+1][k]-c);
            delta[k]=a+t*(c-a);
        }
        float f=shape*2.f;
        float drift=f<1.f?delta[0]+f*f*(delta[1]-delta[0]):delta[1]*(2.f-f);
        g*=1.f+drift*(-.11512925f+.00662737f*drift);
    }
    return g;
}
typedef struct {float width,round,sine,edge,swing,depth,mid;} BrownWave;
typedef struct {float low,high,mod;} BrownGrid;
/* Target opposing incremental gains through the inverse triode slope.
 * Above Bias 50 blend towards the asymmetric phase shift oscillator. */
static inline BrownGrid br_control(float phase,BrownWave wave){
    if(phase<0.f)phase+=1.f;
    if(phase>=1.f)phase-=1.f;
    float t=phase<.25f?phase:phase<.75f?.5f-phase:phase-1.f;
    float x=br_clamp(t*wave.width,-1.f,1.f);
    float v=x+wave.round*x*(1.f-x*x);
    x=6.28318530718f*t;
    float z=x*x;
    float y=x*(1.f+z*(-.1666666667f+z*(.00833333333f+z*(-.000198412698f+
              z*(.00000275573192f-z*.0000000250521084f)))));
    float s=wave.sine==1.f?y:v+(y-v)*wave.sine;
    float delta=.5f*wave.depth*s*(1.f+wave.swing*(1.f-s*s));
    float lo=br_lookup(br_inverse_slope,br_clamp(wave.mid+delta,0.f,1.f)*256.f);
    float hi=br_lookup(br_inverse_slope,br_clamp(wave.mid-delta,0.f,1.f)*256.f);
    float raw=br_lookup(br_split_lfo,phase*256.f);
    float osc=wave.sine==1.f?raw:.8f*v+wave.sine*(raw-.8f*v);
    BrownGrid grid={(1.f-wave.edge)*(lo-.925f),(1.f-wave.edge)*(hi-.925f),
                    wave.depth*1.58f*wave.edge*osc};
    return grid;
}
static void render(State *restrict s,float *history,float *restrict bus,float fade,float old_first){
    const float *p=s->h.p;
    float step=(.5f+11.5f*p[0])*(1.f/44100.f), spread=.125f*p[7];
    float shape=p[3],bias=p[4],depth=p[1],balance=p[5]-.5f;
    float drive=.46f+6.2f*p[6]*p[6];
    float lo=drive*(3.22f-3.f*balance),hi=drive*(1.30f+1.35f*balance);
    float t=br_clamp(2.f*shape,0.f,1.f);
    /* 3 ms fastest ramp at any Rate, triangle at 50 and sine at 100. */
    BrownWave wave={4.f*recip(t*t+(1.f-t*t)*(264.6f*step)),.5f*(1.f-t),
        br_clamp(2.f*shape-1.f,0.f,1.f),br_clamp(2.f*bias-1.f,0.f,1.f),
        .46f*(bias<.5f?bias:.5f),depth,br_grid_rest+depth*(.5f-br_grid_rest)};
    /* Match Stack Trem Level 34 at Brown Level 50 on the guitar reference. */
    float level=.74f*p[2]*br_level(depth,bias,shape);
    float trim=(2.f*level*1.97f*recip(drive))*(1.f+.22f*depth*(1.f-wave.edge));
    (void)history;(void)old_first;
    for(int c=0;c<2;c++){
        float phase=s->phase+(c?spread:-spread);
        float side=c?2.f*p[8]:2.f*(1.f-p[8]);
        float mix=fade*(side>1.f?1.f:side);
        float *x=bus+16*c;
        BrownPath *path=&s->channel[c];
        BrownGrid a=br_control(phase,wave);
        for(int j=0;j<16;j+=8){
            BrownGrid b=br_control(phase+(float)(j+8)*step,wave);
            float mod=a.mod, v1=a.low, v2=a.high;
            float dm=(b.mod-mod)*.125f,d1=(b.low-v1)*.125f,d2=(b.high-v2)*.125f;
            float centre=.925f-path->common;
            float pump=br_plate(centre+mod)+br_plate(centre-.98f*mod)-2.f*br_plate(.925f);
            float charge=0.f;
            for(int i=j;i<j+8;i++){
                float dry=clean(x[i]);
                float src=br_rc(&path->plate,dry,br_plate_lp);
                float low=src-br_rc(&path->bass,src,br_bass_hp);
                low=br_rc(&path->band,low,br_bass_lp)*br_bass_scale*lo;
                float high=(src-br_rc(&path->bright,src,br_treble_hp))*hi;
                float vg1=centre+mod+v1,vg2=centre-.98f*mod+v2;
                v1+=d1;v2+=d2;mod+=dm;
                float zero=br_plate(vg1)+br_plate(vg2);
                float half=br_plate(vg1+.5f*(path->low_in+low))+
                           br_plate(vg2+.5f*(path->high_in+high))-zero;
                float present=br_plate(vg1+low)+br_plate(vg2+high)-zero;
                float audio=.25f*(path->last+present)+.5f*half;
                path->low_in=low;path->high_in=high;path->last=present;
                charge+=audio;
                path->dc+=br_dc*(audio-path->dc);
                float out=blend(dry,trim*(audio-path->dc),mix);
                x[i]=(out<8.f && out> -8.f)?out:dry;
            }
            path->common+=br_cathode*(4.7f*(pump+.125f*charge)-path->common);
            path->common=br_clamp(path->common,-.62f,1.35f);
            a=b;
        }
    }
    s->phase+=16.f*step;
    if(s->phase>=1.f)s->phase-=1.f;
}
