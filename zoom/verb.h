/* SPDX-License-Identifier: GPL-3.0-or-later
 * Flick Verb. One stereo, cross-fed Dattorro-style tank for three voicings.
 * The dry path and host run at 44100 Hz. Only the diffuse return is at 22050.
 * Timing ratios adapted from Flick's PlateauNEVersio Dattorro tank.
 * Disjoint float rings, in samples:
 * 0..8191 predelay, 8192..9215 input diffusers, 9216..11263 mod APs,
 * 11264..19455 long delays, 19456..23551 AP2, 23552..31743 returns.
 */
#define COUNT 7
#define COOKIE 0x464c5601u
#define HISTORY 131072
typedef struct {
    Header h;
    unsigned pos,filled;
    float prev,prev2,lp[2],low[2],back[2],out[2],lfo,phase;
} State;
static int valid(const State *s){
    return s->pos<8192 && s->filled<=8192 && unit(s->lfo) && unit(s->phase);
}
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(take)
#pragma FUNC_ALWAYS_INLINE(delayRead)
#pragma FUNC_ALWAYS_INLINE(diffuse)
#pragma FUNC_ALWAYS_INLINE(curve)
#pragma FUNC_ALWAYS_INLINE(voiceReturn)
#endif
/* Never expose pre-existing delay RAM, even after a change of voice or
   a jump to maximum pre-delay. Widen each ring's readable range as it fills. */
static inline float take(float *p,unsigned mask,unsigned at,unsigned filled,unsigned age){
    return filled<age?0.f:p[(at-age)&mask];
}
static inline float delayRead(float *p,unsigned mask,unsigned at,unsigned filled,float d){
    int j=(int)d;
    float a=take(p,mask,at,filled,j),b=take(p,mask,at,filled,j+1u);
    return a+(b-a)*(d-(float)j);
}
static inline float diffuse(float *p,unsigned mask,unsigned at,unsigned filled,unsigned age,float x,float g){
    float z=take(p,mask,at,filled,age);
    float v=x-g*z;
    p[at&mask]=v;
    return z+g*v;
}
static inline float curve(float p){
    float t=p<.5f?4.f*p-1.f:3.f-4.f*p;
    return t*(1.5f-.5f*t*t);
}
static inline float voiceReturn(float dry,float old,float wet,float mix){
    float y=blend(dry,(old+wet)*.5f,mix);
    return y<8.f && y> -8.f?y:dry;
}
static void render(State *s,float *buf,float *bus,float fade,float old_first){
    const float *p=s->h.p;
    float m=p[0],mix=m*fade,v=2.f*p[4]-1.f;
    float room=v<0.f?-v:0.f,air=v>0.f?v:0.f;
    float hall=room*m, bloom=air*m;
    /* One continuous tank with no memory reset as controls move.
       Raise early energy for small rooms, recede towards the late return
       for hall. Ambient keeps a higher late feedback floor. */
    float start=.20f-.12f*room+.09f*hall+.25f*air+.105f*bloom;
    float end=.885f-.20f*room+.15f*hall+.018f*air+.037f*bloom;
    float decay=start+(end-start)*p[1];
    float tone=.15f+.79f*p[2]-.075f*air-.10f*room+.065f*hall;
    float diffusion=.42f+.31f*p[6]-.23f*room+.12f*hall+.045f*air;
    float scatter=.34f+.32f*p[6]+.05f*bloom;
    float wobble=(.5f+air*.65f+hall*.2f)*p[5]*12.f;
    float early=.24f+.75f*room-.56f*hall-.19f*air;
    float d=5512.5f*p[3]+air*(90.f+350.f*m)+hall*175.f;
    float wetLevel=.69f-.12f*air-.10f*p[1];
    unsigned i,j=s->pos,f=s->filled;
    (void)old_first;
    for(i=0;i<16;i+=2){
        float l0=clean(bus[i]),r0=clean(bus[16+i]);
        float l1=clean(bus[i+1]),r1=clean(bus[i+17]);
        float a=.5f*(l0+r0),b=.5f*(l1+r1);
        float x=.125f*(s->prev2+3.f*(s->prev+a)+b);
        s->prev2=a;s->prev=b;
        buf[j]=x;
        x=delayRead(buf,8191,j,f,d);
        x=diffuse(buf+8192,127,j,f,105,x,diffusion);
        x=diffuse(buf+8320,127,j,f,79,x,diffusion);
        x=diffuse(buf+8448,511,j,f,281,x,diffusion*.83f);
        x=diffuse(buf+8960,255,j,f,205,x,diffusion*.83f);
        float a0=delayRead(buf+9216,1023,j,f,498.f+wobble*curve(s->lfo));
        float a1=delayRead(buf+10240,1023,j,f,673.f+wobble*curve(s->phase));
        s->lfo+=.0000389f;s->phase+=.0000483f;
        if(s->lfo>=1.f)s->lfo-=1.f;
        if(s->phase>=1.f)s->phase-=1.f;
        float u=.58f*x+s->back[0]+scatter*a0;
        float w=.58f*x+s->back[1]+scatter*a1;
        buf[9216+(j&1023)]=u;buf[10240+(j&1023)]=w;
        float y0=a0-scatter*u, y1=a1-scatter*w;
        float *l=buf+11264,*r=buf+15360,*al=buf+19456,*ar=buf+21504;
        float *bl=buf+23552,*br=buf+27648;
        l[j&4095]=y0;r[j&4095]=y1;
        float dl=take(l,4095,j,f,3299),dr=take(r,4095,j,f,3125);
        s->lp[0]+=tone*(dl-s->lp[0]);s->lp[1]+=tone*(dr-s->lp[1]);
        s->low[0]+=.009f*(s->lp[0]-s->low[0]);s->low[1]+=.009f*(s->lp[1]-s->low[1]);
        bl[j&4095]=diffuse(al,2047,j,f,1333,(s->lp[0]-s->low[0])*decay,scatter);
        br[j&4095]=diffuse(ar,2047,j,f,1967,(s->lp[1]-s->low[1])*decay,scatter);
        s->back[0]=clean(decay*take(br,4095,j,f,2343));
        s->back[1]=clean(decay*take(bl,4095,j,f,2756));
        float left=early*y0+take(l,4095,j,f,197)+take(l,4095,j,f,2203)
                  -take(al,2047,j,f,1249)+take(bl,4095,j,f,1479)
                  -take(r,4095,j,f,1474)-take(ar,2047,j,f,139)-take(br,4095,j,f,790);
        float right=early*y1+take(r,4095,j,f,262)+take(r,4095,j,f,2687)
                   -take(ar,2047,j,f,909)+take(br,4095,j,f,1980)
                   -take(l,4095,j,f,1563)-take(al,2047,j,f,248)-take(bl,4095,j,f,90);
        left=clean(wetLevel*left);right=clean(wetLevel*right);
        bus[i]=voiceReturn(l0,s->out[0],left,mix);
        bus[i+1]=voiceReturn(l1,left,left,mix);
        bus[i+16]=voiceReturn(r0,s->out[1],right,mix);
        bus[i+17]=voiceReturn(r1,right,right,mix);
        s->out[0]=left;s->out[1]=right;
        j=(j+1u)&8191u;if(f<8192)++f;
    }
    s->pos=j;s->filled=f;
}
