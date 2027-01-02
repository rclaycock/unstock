/* SPDX-License-Identifier: GPL-3.0-or-later
 * Brown '61. PM44 mono port of Flick Six 60003. One common cathode,
 * two opposing bands, two samples per valve per input frame.
 * The matched analogue RC coefficients use g = 1/(1 + 2*fs*tau).
 */
#include "brown61_tables.h"
enum { V_SHAPE, V_BIAS, V_BANDS, V_VALVE };
#define BROWN_RC(g) ((g)/((g)+(1.f-(g))*CLOCK_RATIO))
static const float bass_hp=BROWN_RC(3.6104789966e-03f);
static const float bass_lp=BROWN_RC(1.3428507430e-02f);
static const float treble_hp=BROWN_RC(7.6923076923e-02f);
static const float plate_lp=BROWN_RC(2.9002320186e-01f);
static const float bass_scale=3.4786193188e-01f;
static inline float clean(float x){return (x > -8.f && x < 8.f) ? x : 0.f;}
static inline float blend(float a,float b,float f){return f==0 ? a : f==1 ? b : a+f*(b-a);}
/* SPDX-License-Identifier: GPL-3.0-or-later
 * Static wet gains measured with three equal-power guitar passages at
 * 13 / 20 / 41 Rate. Five depth anchors each. No input level detector,
 * compression or gain riding. Keep the physical dry lane at exactly unity. */
/* Mean wet level relative to Shape 100 across the sustained note, chords
 * and picked DI. Each row is a Bias, each column a Depth. No audio detector.
 * The correction fades out at Depth 0. The existing gain smoother follows it. */
static float contour_gain(unsigned shape, unsigned bias, unsigned depth){
    if(shape==100 || !depth)return 1.f;
    static const float db[5][5][2]={
        {{0,0},{.07f,-.03f},{.33f,-.12f},{.79f,-.32f},{1.36f,-.61f}},
        {{0,0},{.06f,-.02f},{.29f,-.12f},{.68f,-.30f},{1.17f,-.56f}},
        {{0,0},{0,-.02f},{-.01f,-.09f},{.19f,-.17f},{.67f,-.26f}},
        {{0,0},{-.06f,-.02f},{-.26f,-.07f},{-.29f,-.14f},{.14f,-.17f}},
        {{0,0},{-.12f,-.01f},{-.60f,-.04f},{-.99f,-.16f},{-.74f,-.22f}}
    };
    const unsigned i=bias<50?0:bias<62?1:bias<75?2:3;
    const unsigned j=depth>=100?3:depth/25;
    static const float lo[]={0,50,62,75},inv[]={.02f,1.f/12.f,1.f/13.f,.04f};
    float b=(bias-lo[i])*inv[i], d=(depth-25*j)*.04f;
    float delta[2];
    for(unsigned k=0;k<2;k++){
        float a=blend(db[i][j][k],db[i][j+1][k],d);
        float c=blend(db[i+1][j][k],db[i+1][j+1][k],d);
        delta[k]=blend(a,c,b);
    }
    float t=shape*.02f;
    float drift=shape<50?blend(delta[0],delta[1],t*t):delta[1]*(2.f-t);
    return 1.f+drift*(-.11512925f+.00662737f*drift);
}
static inline float t_clamp(float v,float lo,float hi){
    return v<lo?lo:v>hi?hi:v;
}
static inline float t_lookup(const float *lut,float index){
    unsigned i=(unsigned)index;
    return lut[i]+(index-i)*(lut[i+1]-lut[i]);
}
static inline float t_lfo(const float *lut,float x){
    if(x>=1.f)x-=1.f;
    if(x<0.f)x+=1.f;
    /* Very small negative offsets can round back up to 1. */
    return t_lookup(lut,x>=1.f?0.f:x*256.f);
}
static inline float t_plate(float grid){
    return t_lookup(loaded_current,t_clamp((grid+2.f)*64.f,0.f,511.999f));
}
static inline float t_rc(float *memory,float x,float g){
    float u=(x-*memory)*g;
    float value=*memory+u;
    *memory=value+u;
    return value;
}

/* A sinusoidal voltage can spend a long time in valve cutoff. Target a
 * sinusoidal change in incremental gain instead, then find the two grid
 * voltages on the original load line. The signal still drives the actual
 * nonlinear table. Neither the guitar nor the wet output is low-passed. */
static inline void grid_pair(float s,float depth,float bias,float edge,float *a,float *b){
    float swing=s*(1.f+.46f*(bias<.5f?bias:.5f)*(1.f-s*s));
    float mid=grid_rest+depth*(.5f-grid_rest);
    float delta=.5f*depth*swing;
    float left=t_lookup(inverse_slope,t_clamp(mid+delta,0.f,1.f)*256.f);
    float right=t_lookup(inverse_slope,t_clamp(mid-delta,0.f,1.f)*256.f);
    *a=(1.f-edge)*(left-.925f);
    *b=(1.f-edge)*(right-.925f);
}
/* Both gain paths use the same phase and never restart as Shape moves.
 * From square to triangle widen the ramps rather than mixing a persistent
 * sharp step into the triangle. Give the fastest ramp 3 ms
 * at every rate. The smoothed corners ease out completely at triangle.
 * The upper half interpolates to the existing sinusoid and measured LFO.
 * At 100 both follow the original code path, including high Bias. */
typedef struct {float scale,round,sine;} Wave61;
static inline Wave61 wave61(float shape,float step){
    float t=t_clamp(2.f*shape,0.f,1.f);
    float width=t*t+(1.f-t*t)*((.006f*FS)*step);
    Wave61 wave={1.f/width,.5f*(1.f-t),t_clamp(2.f*shape-1.f,0.f,1.f)};
    return wave;
}
static inline float control61(float phase,float depth,float bias,float edge,
                              Wave61 wave,float *a,float *b){
    float p=phase<0?phase+1.f:phase;
    float v=0.f;
    if(wave.sine<1.f){
        float t=p>=1.f?p-1.f:p;
        float tri=4.f*(t<.25f?t:t<.75f?.5f-t:t-1.f);
        float x=t_clamp(tri*wave.scale,-1.f,1.f);
        v=x+wave.round*x*(1.f-x*x);
    }
    if(edge<1.f){
        float s=wave.sine>0.f?flick_sin(p):0.f;
        if(wave.sine<1.f)s=v+(s-v)*wave.sine;
        grid_pair(s,depth,bias,edge,a,b);
    }
    if(edge==0.f)return 0.f;
    float raw=wave.sine>0.f?t_lfo(split_lfo,phase):0.f;
    /* Scale the symmetric oscillator to the measured drive voltage. */
    float mod=wave.sine==1.f?raw:.8f*v+wave.sine*(raw-.8f*v);
    return depth*1.58f*edge*mod;
}
/* Dual-band valve circuit. The grid sees the LFO feed and grid return in parallel.
 * The low path is a loaded band-pass, not an independent tone stack.
 * 220k into 10nF to ground, 2nF coupling into ~500k. Bright arm 250pF.
 * A 3nF plate shunt precedes the split. Extra trims voice this as a
 * post-cab effect, since the capture already has the amp and speaker.
 */
static void split61(Brown61 *s,float *x,float phase,float step,const float *a,
                    const float *knob,float mix,float mix_step,float trim_from){
    const float rest=.925f;
    const float bias=knob[V_BIAS],edge=t_clamp(2.f*bias-1.f,0.f,1.f);
    const float balance=knob[V_BANDS]-.5f;
    const float drive=.46f+6.2f*knob[V_VALVE]*knob[V_VALVE];
    const float lo=drive*(3.22f-3.0f*balance), hi=drive*(1.30f+1.35f*balance);
    const float trim=(2.f*a[3]*1.97f/drive)*(1.f+.22f*a[1]*(1.f-edge));
    const Wave61 wave=wave61(knob[V_SHAPE],step);
    float trim_step=(trim-trim_from)/64.f;
    float v1=0.f,v2=0.f;
    float mod=control61(phase,a[1],bias,edge,wave,&v1,&v2);
    for(unsigned j=0;j<64;j+=8){
        float end1=0.f,end2=0.f;
        float target=control61(phase+(float)(j+8)*step,a[1],bias,edge,wave,&end1,&end2);
        float delta=(target-mod)*.125f;
        float d1=(end1-v1)*.125f,d2=(end2-v2)*.125f;
        /* AC-coupled phase splitter, common 4k7 cathode and 4uF bypass.
         * The slow change in summed standing current moves both bias points.
         * Remove the resting outputs separately to avoid oscillator thump. */
        float centre=rest-s->common;
        float pump=t_plate(centre+mod)+t_plate(centre-.98f*mod)-2.f*t_plate(rest);
        float charge=0.f;
        for(unsigned i=j;i<j+8;i++){
            float dry=clean(x[i]);
            float src=t_rc(&s->plate,dry,plate_lp);
            float low=src-t_rc(&s->bass,src,bass_hp);
            low=t_rc(&s->band,low,bass_lp)*bass_scale*lo;
            float high=(src-t_rc(&s->bright,src,treble_hp))*hi;
            float vg1=centre+mod+v1,vg2=centre-.98f*mod+v2;
            v1+=d1;v2+=d2;
            float zero=t_plate(vg1)+t_plate(vg2);
            /* 2x evaluation with midpoint interpolation and a short
             * symmetric decimator on the nonlinear stage only. */
            float half=(t_plate(vg1+.5f*(s->low_in+low))+
                        t_plate(vg2+.5f*(s->high_in+high)))-zero;
            float present=(t_plate(vg1+low)+t_plate(vg2+high))-zero;
            float audio=.25f*(s->last+present)+.5f*half;
            s->low_in=low;s->high_in=high;s->last=present;
            charge+=audio;
            s->dc+=AT_RATE(.00183f,.001991680f)*(audio-s->dc);
            mix+=mix_step;
            trim_from+=trim_step;
            x[i]=blend(dry,trim_from*(audio-s->dc),mix);
            mod+=delta;
        }
        s->common+=AT_RATE(.008825f,.009601f)*(4.7f*(pump+.125f*charge)-s->common);
        s->common=t_clamp(s->common,-.62f,1.35f);
        mod=target;v1=end1;v2=end2;
    }
    s->level=trim;
}

/* Same level compensation as Flick Six at its unity Level 50.
 * All changes follow the knobs, never the input envelope. */
static inline float brown_calibration(const Controls *p,float depth){
    static const float weights[]={1.2984f,1.3734f,1.4362f,1.4635f,1.4433f};
    unsigned j=depth>=1.f?3u:(unsigned)(4.f*depth);
    float g=blend(weights[j],weights[j+1],4.f*depth-j);
    g*=contour_gain(100+p->shape,50+p->bias,(unsigned)p->amount);
    float b=.02f*p->bias;
    g*=1.f+depth*(b<0.f?-.022f*b:-.075f*b*(2.f-b));
    g*=1.f-.007f*p->mix*(.052f+.22f*depth*depth);
    return .5f*g*gain(p->brown_level);
}
static void brown_frame(Brown61 *s,const Controls *p,float *x){
    float target[4]={100+p->shape,50+p->bias,50+p->bands,50+p->valve};
    int cold=s->rate==0.f;
    const float slew=cold?1.f:AT_RATE(.088326f,.09574f);
    for(unsigned i=0;i<4;i++){
        float v=target[i]*.01f;
        s->knob[i]+=slew*(v-s->knob[i]);
        if(__builtin_fabsf(v-s->knob[i])<.00001f)s->knob[i]=v;
    }
    s->rate+=slew*(p->hz-s->rate);
    float depth=p->amount*.01f;
    s->depth+=slew*(depth-s->depth);
    float a[4]={0,s->depth,0,brown_calibration(p,depth)};
    float target_mix=depth>0?(100+p->mix)*.01f:0;
    float mix=s->mix;
    float delta=target_mix-mix;
    float end=__builtin_fabsf(delta)<.00001f?target_mix:mix+delta*.35f;
    float step=s->rate/FS;
    if(end!=0.f||mix!=0.f)
        split61(s,x,s->phase,step,a,s->knob,mix,(end-mix)/64.f,s->level);
    s->phase+=64.f*step;
    if(s->phase>=1.f)s->phase-=1.f;
    s->mix=end;
}
#undef BROWN_RC
