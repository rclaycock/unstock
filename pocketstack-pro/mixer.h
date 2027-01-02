// SPDX-License-Identifier: GPL-3.0-or-later
// ME-05 mixer harness. Retains the 0.4 limiter timing and omits board I/O.
#include <math.h>
enum {BLOCK=48, TR_OUT=0};
static unsigned global27[14], trims[1]={64};
static struct {float dry_mix, master, master_goal; unsigned faults,safety,bypass;} state;
const float *pf_aux[2];
unsigned pf_backing;
static float bound(float x,float limit){
    return __builtin_fminf(limit,__builtin_fmaxf(-limit,x));
}
static float safe(float x){
    if(!__builtin_isfinite(x)){state.faults++;return 0;}
    return bound(x,4.f);
}
static float db(int n){
    static const float g[13]={1,1.12201845f,1.25892541f,1.41253754f,1.58489319f,
        1.77827941f,1.99526231f,2.23872114f,2.51188643f,2.81838293f,3.16227766f,
        3.54813389f,3.98107171f};
    if(n>12)n=12;
    if(n< -12)n=-12;
    return n<0?1.f/g[-n]:g[n];
}
static float ramp(float v,float target,float delta){
    if(v<target-delta)return v+delta;
    if(v>target+delta)return v-delta;
    return target;
}
/* SPDX-License-Identifier: GPL-3.0-or-later
 * One stereo bus. One block of latency on all outputs.
 * Gain at each segment boundary satisfies the peak limits of BOTH adjoining
 * segments. Linear interpolation therefore protects every sample, including
 * the first one after a quiet block. No audio-rate waveshaping. */
enum { LOOK=48, HOLD=12, METER_MS=150 };
_Static_assert((int)BLOCK==(int)LOOK,"48 kHz one-block limiter");
typedef struct {
    float l[LOOK],r[LOOK],gain,cap;
    unsigned hold;
} PeakBus;
typedef struct {
    float raw,front,amp,fx,out,reduction,usb,usb_reduction;
} Peaks;
static inline float bigger(float a,float b){return __builtin_fmaxf(a,b);}
static inline float stereo_peak(float l,float r){
    return bigger(__builtin_fabsf(l),__builtin_fabsf(r));
}
static inline float glide(float v,float goal){
    float d=goal-v;
    return __builtin_fabsf(d)<.000005f?goal:v+.005f*d;
}
static void protect(PeakBus *bus,float *l,float *r,float *meter,float *reduction){
    const float ceiling=.8912508f; /* -1 dBFS sample peak */
    float peak=0,emitted=0;
    for(unsigned i=0;i<LOOK;i++)peak=bigger(peak,stereo_peak(l[i],r[i]));
    float cap=peak>ceiling?ceiling/peak:1.f;
    float goal=__builtin_fminf(bus->cap,cap);
    float start=bus->gain,end;
    if(goal<start){
        end=goal;
        bus->hold=HOLD; /* avoid pumping between slow guitar peaks */
    }else if(bus->hold){
        bus->hold--;
        end=start;
    }else{
        /* 75 ms release time constant, then return to exact unity. */
        float release=start+(1.f-start)*.0132448382f;
        end=__builtin_fminf(goal,release>.99999f?1.f:release);
    }
    if(start==1.f && end==1.f){
        for(unsigned i=0;i<LOOK;i++){
            float a=bus->l[i],b=bus->r[i];
            bus->l[i]=l[i];bus->r[i]=r[i];
            l[i]=a;r[i]=b;
            emitted=bigger(emitted,stereo_peak(a,b));
        }
        bus->cap=cap;*meter=bigger(*meter,emitted);
        return;
    }
    float step=(end-start)*(1.f/LOOK);
    for(unsigned i=0;i<LOOK;i++){
        float g=start+step*(float)(i+1);
        float a=bus->l[i]*g,b=bus->r[i]*g;
        bus->l[i]=l[i];bus->r[i]=r[i];
        l[i]=a;r[i]=b;
        emitted=bigger(emitted,stereo_peak(a,b));
    }
    bus->cap=cap;
    bus->gain=end;
    *meter=bigger(*meter,emitted);
    *reduction=bigger(*reduction,1.f-__builtin_fminf(start,end));
}
static struct {PeakBus amp; Peaks now; float output; unsigned maintenance;} levels;
#include "mix.inc"
