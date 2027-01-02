/* SPDX-License-Identifier: GPL-3.0-or-later
 * Flick 63, an algorithmic approximation of the '63 reference.
 * Full-rate mono dry, stereo 11.025 kHz tank folded back before Delay.
 * The early path uses 48 first-order allpasses and two propagation
 * times. The late path has its own diffusion and an eight-line FDN.
 * No samples from the tank recordings are present.
 */
#define HISTORY (4096u*4u)
#define COUNT 6
#define COOKIE 0x464c6301u
typedef struct {
    Header h;
    unsigned pos,age;
    float in1,in2,dc,low,env,slow,lp[8],tilt[2],wet[2];
} State;
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(valid)
#pragma FUNC_ALWAYS_INLINE(s63_get)
#pragma FUNC_ALWAYS_INLINE(s63_scatter)
#endif
static int valid(const State *s){return s->pos<4096 && s->age<=1168;}
/* One rotating store. A line with start b moves from j-b to j-b-n
 * after n ticks. Always read each line before writing its neighbour.
 * Offset ranges are 0..47 unused, 48..457 two taps, 458..917
 * diffusion and 918..4001 late tank. Unsigned arithmetic wraps. */
static inline float s63_get(const float *r,unsigned j,unsigned age,unsigned b,unsigned n){
    return age<n?0.f:r[(j-b-n)&4095u];
}
static inline __attribute__((always_inline)) float s63_scatter(float *r,unsigned j,unsigned age,unsigned b,unsigned n,float x,float g){
    float v=s63_get(r,j,age,b,n)-g*x;
    r[(j-b)&4095u]=x+g*v;
    return v;
}
/* Block size, bus layout and effect identities are checked in recall.c. */
static inline __attribute__((always_inline)) float tilt(float *memory,float t,float stack,float slope){
    float change=.20775f*(t-*memory), bass=*memory+change;
    *memory=bass+change;
    return t*stack+slope*(t-2.f*bass);
}
static float gentle(float t){
    float mag=t<0.f?-t:t;
    if(mag<=.58f)return t;
    float rise=mag-.58f;
    return (t<0.f?-1.f:1.f)*(.58f+.38f*rise*recip(.38f+rise));
}
static void render(State *restrict s,float *restrict r,float *restrict bus,float fade,float old_first){
    const float *p=s->h.p;
    float mix=p[0]*fade, dwell=p[1], tone=2.f*p[2]-1.f, drip=p[3], wash=p[5];
    float u=1.f-p[4], feedback=.976f-.38f*u*u*u;
    /* Piecewise drive fitted to the Dwell sweep. Limit only the send. */
    float drive=dwell<.2f?.41f*dwell:dwell<.4f?.082f+1.625f*(dwell-.2f):
                dwell<.8f?.407f+1.045f*(dwell-.4f):.825f+.45f*(dwell-.8f);
    float heat=dwell>.8f?(dwell-.8f)*5.f:0.f;
    float sat=.25f+1.8f*heat*heat;
    float slope=.75f*tone,stack=1.f+.25f*tone*tone;
    float splash=drip*(1.20f-.72f*wash), width=.12f+.87f*wash;
    float late=(.48f+wash)*(.33f-.13f*p[4]);
    unsigned j=s->pos,age=s->age;
    float A=s->in1,B=s->in2,dc=s->dc,L=s->low,env=s->env,slow=s->slow;
    (void)old_first;
    float send[8];
    for(unsigned i=0;i<32;i+=4){
        float m=0.f;
        #pragma clang loop unroll_count(2)
        for(unsigned k=0;k<4;k++){
            float dry=clean(bus[i+k]);
            bus[i+k]=dry;
            float v=dry+dry;
            A+=.53f*(v-A);
            B+=.53f*(A-B);
            m+=B;
        }
        m*=.25f;
        dc+=.036f*(m-dc);
        float x=drive*(m-dc);
        x*=recip(1.f+sat*x*x);
        /* A short, pick-sensitive high band drives the chirp, leaving
           sustained chords free to decay through the diffuse field. */
        L+=.46f*(x-L);
        float hi=x-L, peak=hi<0.f?-hi:hi;
        env+=(peak>env?.35f:.018f)*(peak-env);
        slow+=.002f*(peak-slow);
        float hit=(env-1.38f*slow)*recip(.003f+env);
        x+=drip*drip*(hit>0.f?hit:0.f)*hi;
        send[i/4]=x;
    }
    s->in1=A;s->in2=B;s->dc=dc;s->low=L;s->env=env;s->slow=slow;
    /* Fixed allpass addresses in the unused part of the private shadow.
       Read once and write once per 8 ticks. The delay ring is unchanged. */
    float *ap=dispersion_state();
    float x0=send[0],x1=send[1],x2=send[2],x3=send[3];
    float x4=send[4],x5=send[5],x6=send[6],x7=send[7];
    #pragma clang loop unroll_count(2)
    for(unsigned k=0;k<48;k++){
        float y0=(age?ap[k]:0.f)+.5f*x0;
        float y1=(x0-.5f*y0)+.5f*x1;
        float y2=(x1-.5f*y1)+.5f*x2;
        float y3=(x2-.5f*y2)+.5f*x3;
        float y4=(x3-.5f*y3)+.5f*x4;
        float y5=(x4-.5f*y4)+.5f*x5;
        float y6=(x5-.5f*y5)+.5f*x6;
        float y7=(x6-.5f*y6)+.5f*x7;
        ap[k]=x7-.5f*y7;
        x0=y0;x1=y1;x2=y2;x3=y3;x4=y4;x5=y5;x6=y6;x7=y7;
    }
    send[0]=x0;send[1]=x1;send[2]=x2;send[3]=x3;
    send[4]=x4;send[5]=x5;send[6]=x6;send[7]=x7;
    for(unsigned i=0;i<32;i+=4){
        float x=send[i/4];
        /* First-pass group delay rises with frequency. Both taps arrive
           around 30 and 39 ms at the bottom of the guitar's range. */
        float a=s63_get(r,j,age,48,315), b=s63_get(r,j,age,48,409);
        r[(j-48u)&4095u]=x;
        /* No tap can return during the first 315 ticks. Keep the dry
           path and the dispersive send, and start the late tank's own
           clock at the first tap. Old history then stays inaccessible. */
        if(age<315u){
            for(unsigned k=0;k<4;k++)bus[i+k]*=1.f-mix;
            age++;
            j=(j+1u)&4095u;
            continue;
        }
        unsigned life=age-315u;
        float early=a-.77f*b;
        float z=s63_scatter(r,j,life,458,59,a+.61f*b,.64f);
        z=s63_scatter(r,j,life,517,89,z,-.68f);
        z=s63_scatter(r,j,life,606,139,z,.62f);
        z=s63_scatter(r,j,life,745,173,z,-.58f);
        /* The sign changes and normalised Hadamard conserve energy.
           Low-pass and feedback magnitude below one damp each pass. */
#define S63_READ(k,start,n) float v##k=s->lp[k]+.87f*(s63_get(r,j,life,start,n)-s->lp[k]);s->lp[k]=v##k
        S63_READ(0,918,167);    S63_READ(1,1085,211);
        S63_READ(2,1296,239);   S63_READ(3,1535,277);
        S63_READ(4,1812,311);   S63_READ(5,2123,373);
        S63_READ(6,2496,653);   S63_READ(7,3149,853);
#undef S63_READ
        float h0=v0+v1,h1=v0-v1,h2=v2+v3,h3=v2-v3;
        float h4=v4+v5,h5=v4-v5,h6=v6+v7,h7=v6-v7;
        float f0=h0+h2,f1=h1+h3,f2=h0-h2,f3=h1-h3;
        float f4=h4+h6,f5=h5+h7,f6=h4-h6,f7=h5-h7;
        float g=feedback*.35355339f;
        z*=late;
        r[(j-918u)&4095u]=clean(g*(f0+f4)-z);
        r[(j-1085u)&4095u]=clean(g*(f1+f5)+z);
        r[(j-1296u)&4095u]=clean(g*(f2+f6)-z);
        r[(j-1535u)&4095u]=clean(g*(f3+f7)-z);
        r[(j-1812u)&4095u]=clean(g*(f0-f4)+z);
        r[(j-2123u)&4095u]=clean(g*(f1-f5)+z);
        r[(j-2496u)&4095u]=clean(g*(f2-f6)-z);
        r[(j-3149u)&4095u]=clean(g*(f3-f7)+z);
        float mid=.35355339f*(h0-h3+h5-h6)+splash*early;
        float side=.35355339f*width*(h1+h2-h4-h7);
        /* Restore the tilt filter before the two wet limiters. */
        float prev=.5f*(s->wet[0]+s->wet[1]);
        float a0=tilt(&s->tilt[0],mid+side,stack,slope);
        float a1=tilt(&s->tilt[1],mid-side,stack,slope);
        if(__builtin_expect(!(__builtin_fabsf(a0)<=.58f && __builtin_fabsf(a1)<=.58f),0)){
            a0=gentle(a0);a1=gentle(a1);
        }
        float step=.25f*(.5f*(a0+a1)-prev);
        s->wet[0]=a0;s->wet[1]=a1;
        #pragma clang loop unroll_count(2)
        for(unsigned k=0;k<4;k++){
            float dry=bus[i+k];
            prev+=step;
            bus[i+k]=clean(dry+mix*(prev-dry));
        }
        if(age<1168)age++;
        j=(j+1u)&4095u;
    }
    s->pos=j;s->age=age;
}
