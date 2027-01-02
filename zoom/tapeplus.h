/* SPDX-License-Identifier: GPL-3.0-or-later
 * StackTape+ for the MS-50G+. Adapted from the TONEX colour.inc source.
 * The planar bus and dry guitar stay at 44.1 kHz. Two 22.05 kHz float
 * rings keep the full second of repeats without quantising the fades. */
#define COUNT 9
#define COOKIE 0x464c7401u
#define TP_RING 22528u
#define HISTORY (8u*TP_RING)
typedef struct {
    Header h;
    unsigned at, filled;
    float delay, wow, flutter;
    float fir[2][2], magnet[2], dc[2], wet[2];
} State;
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(valid)
#pragma FUNC_ALWAYS_INLINE(tp_motion)
#pragma FUNC_ALWAYS_INLINE(tp_head)
#pragma FUNC_ALWAYS_INLINE(tp_quiet)
#endif
static int valid(const State *s){
    return s->at<TP_RING && !(s->at&7u) && s->filled<=TP_RING &&
           s->delay>=881.f && s->delay<=22051.f &&
           unit(s->wow) && unit(s->flutter);
}
/* Parabolic sine approximation evaluated at block boundaries. */
static inline float tp_motion(float phase){
    float t=2.f*phase-1.f;
    return 4.f*t*(1.f-(t<0.f?-t:t));
}
static inline float tp_head(const float *line,unsigned at,unsigned filled,float lag){
    /* 40..1000 ms + at most 19 samples of wow. The earliest head is
       always >287 samples behind the write head, even during time sweeps. */
    int n=(int)lag;
    unsigned d=(unsigned)n;
    unsigned a=at+TP_RING-d;
    /* d < TP_RING, so subtract one before wrapping either address.
       Both loads stay guarded until this instance owns those samples. */
    unsigned b=a-1;
    if(a>=TP_RING)a-=TP_RING;
    if(b>=TP_RING)b-=TP_RING;
    float x=d>filled?0.f:line[a],y=d>=filled?0.f:line[b];
    return x+(lag-(float)n)*(y-x);
}
static inline float tp_quiet(float x){
    return (x>1.e-20f || x< -1.e-20f)?clean(x):0.f;
}
/* The callback checks all three buffers for overlap before rendering. */
static void render(State *restrict s,float *restrict history,float *restrict bus,
                   float fade,float old_first){
    const float *p=s->h.p;
    float width=p[6], mix=fade*p[2], level=2.f*p[8];
    float color=.935f-.704f*p[3];
    float curve=.18f+(.92f+1.8f*p[3])*p[7]*2.f;
    float feedback=.935f*p[1], cross=.24f*width;
    /* Full, then 2/3 and 1/3 heads. Normalising the weighted return
       keeps the feedback gain independent of the selected head count. */
    float heads=2.f*p[5], h2=.60f*(heads>1.f?1.f:heads);
    float h1=heads>1.f?.38f*(heads-1.f):0.f;
    float norm=recip(1.f+h2+h1);
    float goal=882.f+21168.f*p[0];
    if(!s->h.blocks)s->delay=goal;
    float start=s->delay;
    float delta=(goal-start)*.002435f;
    if(delta>5.6f)delta=5.6f;
    if(delta< -5.6f)delta=-5.6f;
    s->delay=(delta<.0025f && delta>-.0025f)?goal:start+delta;
    float wobble=p[4]*(17.f*tp_motion(s->wow)+1.93f*tp_motion(s->flutter));
    s->wow+=.52f*(16.f/44100.f);s->flutter+=6.47f*(16.f/44100.f);
    if(s->wow>=1.f)s->wow-=1.f;
    if(s->flutter>=1.f)s->flutter-=1.f;
    float next=p[4]*(17.f*tp_motion(s->wow)+1.93f*tp_motion(s->flutter));
    float step=(s->delay-start)*.125f, drift=(next-wobble)*.125f;
    unsigned at=s->at,filled=s->filled;
    (void)old_first;
    /* Each tap is 287..22070 samples behind the write head in a 22528
       sample ring. None can read this block's eight writes. Read one head
       at a time for locality, then apply feedback with both channels ready.
       Keep the per-sample lag increments and summation order unchanged. */
    float echo[2][8];
    for(unsigned ch=0;ch<2;ch++){
        const float *line=history+ch*TP_RING;
        float lag[8];
        float d0=start,w=wobble;
        for(unsigned k=0;k<8;k++){
            float d=d0+w*(ch?1.f-1.71f*width:1.f);
            lag[k]=d;
            echo[ch][k]=tp_head(line,at+k,filled+k,d);
            d0+=step;w+=drift;
        }
        if(h2>0.f)for(unsigned k=0;k<8;k++)
            echo[ch][k]+=h2*tp_head(line,at+k,filled+k,lag[k]*(2.f/3.f));
        if(h1>0.f)for(unsigned k=0;k<8;k++)
            echo[ch][k]+=h1*tp_head(line,at+k,filled+k,lag[k]*(1.f/3.f));
        for(unsigned k=0;k<8;k++){
            float head=echo[ch][k];
            float m=s->magnet[ch]+color*(norm*head-s->magnet[ch]);
            float bass=s->dc[ch]+.0076f*(m-s->dc[ch]);
            s->magnet[ch]=m;s->dc[ch]=bass;
            echo[ch][k]=m-bass;
        }
    }
    for(unsigned ch=0;ch<2;ch++){
        for(unsigned k=0;k<8;k++){
            float *io=bus+16*ch+2*k;
            float a=clean(io[0]),b=clean(io[1]);
            /* Transposed six-tap binomial low-pass, evaluated once per pair. */
            float in=(5.f*a+b+s->fir[ch][0])*.03125f;
            s->fir[ch][0]=10.f*(a+b)+s->fir[ch][1];
            s->fir[ch][1]=a+5.f*b;
            float send=in+feedback*(echo[ch][k]+cross*(echo[1-ch][k]-echo[ch][k]));
            float mag=send<0.f?-send:send;
            history[ch*TP_RING+at+k]=clean(send*recip(1.f+curve*mag));
            float wet=echo[ch][k]*level;
            float l=blend(a,.5f*(s->wet[ch]+echo[ch][k])*level,mix);
            float r=blend(b,wet,mix);
            io[0]=l<8.f && l> -8.f?l:a;
            io[1]=r<8.f && r> -8.f?r:b;
            s->wet[ch]=echo[ch][k];
        }
    }
    s->at=at+8==TP_RING?0:at+8;
    s->filled=filled+8>TP_RING?TP_RING:filled+8;
    for(unsigned c=0;c<2;c++){
        s->magnet[c]=tp_quiet(s->magnet[c]);
        s->dc[c]=tp_quiet(s->dc[c]);
    }
}
