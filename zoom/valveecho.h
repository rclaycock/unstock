/* SPDX-License-Identifier: GPL-3.0-or-later
 * Valve Echo for the MS-50G+, from the Stack 6 source at src/dsp/valve_echo.inc.
 * The curve data in valveecho_tables.h is the unmodified echo_tables.h from
 * that directory. Regenerate with ../stack-six/Six/echo_curves.py.
 * Time Rpt Mix Age Wow Width Preamp Record Level. Time = 40 + 10*dial ms.
 * Full rate stereo lines, double-rate input and record valve curves.
 */
#include "valveecho_tables.h"
#define COUNT 9
#define COOKIE 0x56453132u
/* Same 368 KiB allocation. Keep the last 1024 floats for a mono side
 * delay and temporary frames. Maximum moving head is 45864+180 samples. */
#define VE_RING 46592u
#define HISTORY (8u*47104u)
typedef char ve_geometry[(VE_RING%512==0 && VE_RING>45864+180+16 &&
    (VE_RING*2+512+64)*4<=HISTORY)?1:-1];
typedef struct {
    float grid0,plate0,cathode,coupling,treble;
    float emphasis,print0,print1,loss,bottom,playback;
} VEChannel;
typedef struct {
    Header h;
    VEChannel track[2];
    unsigned cursor,clock,seed;
    float delay,velocity,drift,from,to;
} State;
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(valid)
#pragma FUNC_ALWAYS_INLINE(ve_clip)
#pragma FUNC_ALWAYS_INLINE(ve_curve)
#pragma FUNC_ALWAYS_INLINE(ve_pole)
#pragma FUNC_ALWAYS_INLINE(ve_sin)
#pragma FUNC_ALWAYS_INLINE(ve_wow)
#pragma FUNC_ALWAYS_INLINE(ve_read)
#endif
/* cursor = first-lap position, then VE_RING + position. Bypass invalidates
 * the first lap without clearing 368 KiB or affecting the activity clock. */
static int valid(const State *s){
    return !(s->cursor&15u) && s->cursor<2u*VE_RING &&
        (s->clock&511u)<441u && (s->clock>>9)<1000000u &&
        (!s->cursor || (s->delay>=1763.f && s->delay<=45865.f)) &&
        s->from>=-180.f && s->from<=180.f && s->to>=-180.f && s->to<=180.f &&
        s->velocity>=-1.f && s->velocity<=1.f && s->drift>=-1.f && s->drift<=1.f;
}
static inline float ve_clip(float x,float lo,float hi){
    x=x>=lo?x:lo;
    return x>hi?hi:x;
}
static inline float ve_curve(const float *table,float v){
    float x=ve_clip(v*64.f+192.f,0.f,383.99997f);
    int i=(int)x;
    return table[i]+(x-(float)i)*(table[i+1]-table[i]);
}
static inline float ve_pole(float *z,float x,float a){
    *z+=a*(x-*z);
    return *z;
}
/* Q32 phases wrap on unsigned multiply. The four frequencies all complete
 * integer cycles in 1000 seconds. Avoid accumulating floating-point drift. */
static inline float ve_sin(unsigned phase){
    float p=(float)(phase>>8)*(1.f/16777216.f);
    float x=6.28318530718f*(p<.25f?p:p<.75f?.5f-p:p-1.f);
    float z=x*x;
    return x*(1.f+z*(-.1666666667f+z*(.00833333333f+z*(-.000198412698f+
              z*(.00000275573192f-z*.0000000250521084f)))));
}
static inline float ve_wow(State *s,unsigned tick){
    s->seed=s->seed*1664525u+1013904223u;
    float noise=(float)(s->seed>>8)*(1.f/8388608.f)-1.f;
    ve_pole(&s->velocity,noise,.016f);
    ve_pole(&s->drift,s->velocity,.012f);
    return (46.f*ve_sin(tick*2048699u)+17.f*ve_sin(tick*3534758u)+
        2.85f*ve_sin(tick*25396142u)+.81f*ve_sin(tick*45612553u)+
        125.f*s->drift)*(44100.f/48000.f);
}
static inline float ve_read(const float *line,unsigned w,unsigned age,float lag){
    int d=(int)lag;
    unsigned n=(unsigned)d,a=w+VE_RING-n,b=a-1;
    if(a>=VE_RING)a-=VE_RING;
    if(b>=VE_RING)b-=VE_RING;
    float first=age>=n?line[a]:0.f, second=age>n?line[b]:0.f;
    return first+(lag-(float)d)*(second-first);
}
static void render(State *restrict s,float *restrict history,float *restrict bus,
                   float fade,float old_first){
    (void)old_first;
    if(!fade){
        if(s->cursor){
            volatile unsigned char *b=(volatile unsigned char *)s;
            for(unsigned i=sizeof(Header);i<sizeof(*s);i++)b[i]=0;
        }
        return;
    }
    const float *p=s->h.p;
    unsigned cursor=s->cursor,at=cursor>=VE_RING?cursor-VE_RING:cursor;
    float goal=1764.f+44100.f*p[0];
    float *sideLine=history+VE_RING*2;
    float *returns=sideLine+512,*preamp=returns+32;
    if(!cursor){
        s->seed=24115u;
        s->to=ve_wow(s,1u);
        s->delay=goal;
    }
    /* Ten subframes per sample, exactly 441 per millisecond. Store the
     * millisecond and fraction in one word. Interpolate the shared motion
     * between block endpoints, preserving the source's drift generator. */
    unsigned tick=s->clock>>9,sub=s->clock&511u;
    float wow=p[4]*(1.f/441.f);
    float start=s->delay+wow*(441.f*s->from+(float)sub*(s->to-s->from));
    sub+=160u;
    if(sub>=441u){
        sub-=441u;
        if(++tick==1000000u)tick=0;
        s->from=s->to;s->to=ve_wow(s,tick+1u);
    }
    s->clock=(tick<<9)|sub;
    float diff=goal-s->delay;
    float slide=ve_clip(.003274715f*diff,-8.f,8.f);
    s->delay=(diff<.61f && diff>-.61f)?goal:s->delay+slide;
    float end=s->delay+wow*(441.f*s->from+(float)sub*(s->to-s->from));
    float step=(end-start)*.0625f;
    /* The dry valve is always present. Record changes only the write path.
     * Use one reciprocal for each smoothed voltage so an edit cannot split
     * drive from gain compensation. The last repeats settings regenerate. */
    float mix=p[2],dry=ve_clip((1.f-mix)*(1.f/.6f),0.f,1.f);
    float pre=p[6],rec=p[7],age=p[3],level=2.f*p[8];
    float grid=1.35f+40.f*pre*pre*pre, record=1.55f+21.f*rec*rec*rec;
    float recovery=.25f*ve_normal*(1.f+.8f*pre*pre)*recip(grid);
    float recout=.25f*recip(record);
    float hot=ve_clip((p[1]-.86f)*(1.f/.12f),0.f,1.f);
    float feedback=p[1]+.28f*hot*hot;
    /* Pole matching a' = 1-(1-a)^(48000/44100), including the two
     * half-sample updates. Cubic fits over Age have <2.2e-5 error. */
    float loss=.66116516f-age*(.4390618f+age*(.0207041f-.00357212f*age));
    float bottom=.005440972f+age*(.00652772f-.000001745f*age);
    float playback=.69094439f-age*(.27715717f+age*(.00945938f-.00134149f*age));
    /* The valve cathode is serial at 2x sample rate. Interleave both
     * independent channels so the VLIW core can process them together.
     * This block's next 16 writes cannot be read by the moving head.
     * Store preamplified samples there until the final record pass. */
    float grid0L=s->track[0].grid0;
    float plate0L=s->track[0].plate0;
    float cathodeL=s->track[0].cathode;
    float couplingL=s->track[0].coupling;
    float trebleL=s->track[0].treble;
    float grid0R=s->track[1].grid0;
    float plate0R=s->track[1].plate0;
    float cathodeR=s->track[1].cathode;
    float couplingR=s->track[1].coupling;
    float trebleR=s->track[1].treble;
    for(unsigned i=0;i<16;i++){
        {
            float in=clean(bus[i]),v=in*grid;
            float mid=ve_curve(ve_plate,(grid0L+v)*.5f-cathodeL);
            ve_pole(&cathodeL,mid*4.7f,.047100687f);
            float top=ve_curve(ve_plate,v-cathodeL);
            ve_pole(&cathodeL,top*4.7f,.047100687f);
            float y=(plate0L+2.f*mid+top)*recovery;
            grid0L=v;plate0L=top;
            y-=ve_pole(&couplingL,y,.0025575572f);
            float direct=.51f*y+.49f*ve_pole(&trebleL,y,.172852624f);
            history[at+i]=direct;
        }
        {
            float in=clean(bus[i+16]),v=in*grid;
            float mid=ve_curve(ve_plate,(grid0R+v)*.5f-cathodeR);
            ve_pole(&cathodeR,mid*4.7f,.047100687f);
            float top=ve_curve(ve_plate,v-cathodeR);
            ve_pole(&cathodeR,top*4.7f,.047100687f);
            float y=(plate0R+2.f*mid+top)*recovery;
            grid0R=v;plate0R=top;
            y-=ve_pole(&couplingR,y,.0025575572f);
            float direct=.51f*y+.49f*ve_pole(&trebleR,y,.172852624f);
            history[at+i+VE_RING]=direct;
        }
    }
    s->track[0].grid0=grid0L;
    s->track[0].plate0=plate0L;
    s->track[0].cathode=cathodeL;
    s->track[0].coupling=couplingL;
    s->track[0].treble=trebleL;
    s->track[1].grid0=grid0R;
    s->track[1].plate0=plate0R;
    s->track[1].cathode=cathodeR;
    s->track[1].coupling=couplingR;
    s->track[1].treble=trebleR;
    for(unsigned k=0;k<2;k++){
        VEChannel *c=&s->track[k];
        float *line=history+k*VE_RING;
        float wet[16];
        /* All reads are at least 1583 samples behind the write position.
         * Priming protects both ends of every fractional read. */
        for(unsigned i=0;i<16;i++){
            wet[i]=ve_read(line,at+i,cursor+i,start+(float)i*step);
        }
        for(unsigned i=0;i<16;i++){
            float r=wet[i];
            float low=ve_pole(&c->loss,r,loss);
            float ac=low-ve_pole(&c->bottom,low,bottom);
            wet[i]=ve_pole(&c->playback,ac,playback);
        }
        for(unsigned i=0;i<16;i++){
            float direct=line[at+i];
            float high=direct-ve_pole(&c->emphasis,direct,.37429694f);
            float write=(direct+.36f*high+feedback*wet[i])*record;
            float a=ve_curve(ve_print,.5f*(write+c->print0));
            float b=ve_curve(ve_print,write);
            line[at+i]=(c->print1+2.f*a+b)*recout;
            c->print0=write;c->print1=b;
            preamp[16*k+i]=direct;
            returns[16*k+i]=wet[i];
        }
    }
    /* Narrow only the wet stereo difference below centre. Above centre,
     * introduce a delayed difference of two mid taps (3.56 and 10.59 ms).
     * This also spreads mono input. The taps cancel on summing, leaving
     * the full original mid intact. Neither tap feeds back into the tape. */
    float narrow=ve_clip(1.f-2.f*p[5],0.f,1.f);
    float spread=.21f*ve_clip(2.f*p[5]-1.f,0.f,1.f);
    for(unsigned i=0;i<16;i++){
        unsigned n=cursor+i;
        float l=returns[i],r=returns[16+i],mid=.5f*(l+r);
        float a=n>=157u?sideLine[(n-157u)&511u]:0.f;
        float b=n>=467u?sideLine[(n-467u)&511u]:0.f;
        sideLine[n&511u]=mid;
        float extra=spread*(a-b);
        float left=level*(dry*preamp[i]+mix*(blend(l,mid,narrow)+extra));
        float right=level*(dry*preamp[16+i]+mix*(blend(r,mid,narrow)-extra));
        float inL=clean(bus[i]),inR=clean(bus[16+i]);
        bus[i]=blend(inL,(left<8.f && left> -8.f)?left:inL,fade);
        bus[16+i]=blend(inR,(right<8.f && right> -8.f)?right:inR,fade);
    }
    s->cursor=cursor+16u==2u*VE_RING?VE_RING:cursor+16u;
}
