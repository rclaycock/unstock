/* SPDX-License-Identifier: GPL-3.0-or-later
 * Stack 63, an algorithmic approximation of the '63 reference.
 * Full-rate stereo dry, a mono send and a stereo 11.025 kHz tank.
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
static int valid(const State *s){return s->pos<4096 && s->age<=853;}
/* One rotating store. A line with start b moves from j-b to j-b-n
 * after n ticks. Always read each line before writing its neighbour.
 * Offset ranges are 0..47 disperser, 48..457 two taps, 458..917
 * diffusion and 918..4001 late tank. Unsigned arithmetic wraps. */
static inline float s63_get(const float *r,unsigned j,unsigned age,unsigned b,unsigned n){
    return age<n?0.f:r[(j-b-n)&4095u];
}
static inline float s63_scatter(float *r,unsigned j,unsigned age,unsigned b,unsigned n,float x,float g){
    float v=s63_get(r,j,age,b,n)-g*x;
    r[(j-b)&4095u]=x+g*v;
    return v;
}
/* The callback checks the state, ring and bus for overlap before entry. */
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
    (void)old_first;
    float send[4];
    for(unsigned i=0;i<16;i+=4){
        float m=0.f;
        for(unsigned k=0;k<4;k++){
            float v=clean(bus[i+k])+clean(bus[i+16+k]);
            s->in1+=.53f*(v-s->in1);
            s->in2+=.53f*(s->in1-s->in2);
            m+=s->in2;
        }
        m*=.25f;
        s->dc+=.036f*(m-s->dc);
        float x=drive*(m-s->dc);
        x*=recip(1.f+sat*x*x);
        /* A short, pick-sensitive high band drives the chirp, leaving
           sustained chords free to decay through the diffuse field. */
        s->low+=.46f*(x-s->low);
        float hi=x-s->low, peak=hi<0.f?-hi:hi;
        s->env+=(peak>s->env?.35f:.018f)*(peak-s->env);
        s->slow+=.002f*(peak-s->slow);
        float hit=(s->env-1.38f*s->slow)*recip(.003f+s->env);
        x+=drip*drip*(hit>0.f?hit:0.f)*hi;
        send[i/4]=x;
    }
    /* All four tank ticks pass through a stage before the next stage.
       Each tick reads the preceding tick's store, so keep those three
       values in registers. Only the fourth goes back into the ring.
       Reads descend from j-1 to j-48, writes from j+3 to j-44, always
       behind the read head. The following tap fills j-48 through j-45.
       The unused tail of the 4096-word ring protects the far delay. */
    /* Delay the stores by seven stages to let the C6740 pipeline overlap
       the four dependent recurrences. Drain the queue before the taps.
       At k=7, the first store goes to j+3. Stage 47 goes to j-44. */
    float z0=0.f,z1=0.f,z2=0.f,z3=0.f,z4=0.f,z5=0.f,z6=0.f;
    float x0=send[0],x1=send[1],x2=send[2],x3=send[3];
    for(unsigned k=0;k<48;k++){
        float y0=(age?r[(j-k-1u)&4095u]:0.f)+.5f*x0;
        float y1=(x0-.5f*y0)+.5f*x1;
        float y2=(x1-.5f*y1)+.5f*x2;
        float y3=(x2-.5f*y2)+.5f*x3;
        if(k>=7)r[(j+10u-k)&4095u]=z0;
        z0=z1;z1=z2;z2=z3;z3=z4;z4=z5;z5=z6;z6=x3-.5f*y3;
        x0=y0;x1=y1;x2=y2;x3=y3;
    }
    r[(j-38u)&4095u]=z0;r[(j-39u)&4095u]=z1;
    r[(j-40u)&4095u]=z2;r[(j-41u)&4095u]=z3;
    r[(j-42u)&4095u]=z4;r[(j-43u)&4095u]=z5;
    r[(j-44u)&4095u]=z6;
    send[0]=x0;send[1]=x1;send[2]=x2;send[3]=x3;
    for(unsigned i=0;i<16;i+=4){
        float x=send[i/4];
        /* First-pass group delay rises with frequency. Both taps arrive
           around 30 and 39 ms at the bottom of the guitar's range. */
        float a=s63_get(r,j,age,48,315), b=s63_get(r,j,age,48,409);
        r[(j-48u)&4095u]=x;
        float early=a-.77f*b;
        float z=s63_scatter(r,j,age,458,59,a+.61f*b,.64f);
        z=s63_scatter(r,j,age,517,89,z,-.68f);
        z=s63_scatter(r,j,age,606,139,z,.62f);
        z=s63_scatter(r,j,age,745,173,z,-.58f);
        /* The sign changes and normalised Hadamard conserve energy.
           Low-pass and feedback magnitude below one damp each pass. */
#define S63_READ(k,start,n) float v##k=s->lp[k]+.87f*(s63_get(r,j,age,start,n)-s->lp[k]);s->lp[k]=v##k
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
        for(unsigned ch=0;ch<2;ch++){
            /* Complementary tilt, 900 Hz at 11.025 kHz. */
            float t=ch?mid-side:mid+side, change=.20775f*(t-s->tilt[ch]);
            float bass=s->tilt[ch]+change;
            s->tilt[ch]=bass+change;
            float target=t*stack+slope*(t-2.f*bass);
            /* High wash, resonance and tilt can reinforce a held note.
               Bound only the wet component, well outside normal levels. */
            float mag=target<0.f?-target:target;
            if(mag>.58f){
                float rise=mag-.58f;
                target=(target<0.f?-1.f:1.f)*(.58f+.38f*rise*recip(.38f+rise));
            }
            float prev=s->wet[ch], step=.25f*(target-prev);
            s->wet[ch]=target;
            for(unsigned k=0;k<4;k++){
                float *out=bus+16*ch+i+k;
                float dry=clean(*out);
                prev+=step;
                float y=blend(dry,prev,mix);
                *out=(y<8.f && y>-8.f)?y:dry;
            }
        }
        if(age<853)age++;
        j=(j+1u)&4095u;
    }
    s->pos=j;s->age=age;
}
