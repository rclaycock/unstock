/* SPDX-License-Identifier: GPL-3.0-or-later
 * Mono M4 port of joulupukki/Flick e435cf8, Boyd Timothy 2025-26, including
 * PlateauNEVersio's Dattorro tank by Dale Johnson, Valley Audio Soft 2020.
 * The dry path stays at the chosen sample rate. All histories are private to the currently
 * selected algorithm. No heap, SDRAM allocator, scheduler or NAM page edits.
 */
#include "flick.h"
#define HOT __attribute__((noinline))
static inline float clamp(float x,float lo,float hi){
 return !(x>=lo)?lo:x>hi?hi:x;
}
static inline float unit(float x){return clamp(x,0,100)*.01f;}
static inline float interp(float a,float b,float f){return a+(b-a)*f;}
#define CAP ECHO_N
/* DaisySP's fractional read-before-write. Retain full 2 s time range,
 * rate-adjusted fonepole time constant and both makeup settings. Do not touch
 * unwritten samples when entered after a tape or native algorithm. */
HOT void digital(Digital *s,__fp16 *ECHO,float *x,const float *p){
 float target=clamp(p[1],50,2000)*(FS/4000.f)*(p[3]==0?.75f:p[3]==2?.3333f:1.f);
 float feedback=clamp(unit(p[2]),0,.985f),mix=unit(p[0]),make=p[4]==1?1.66f:1.f;
 if(!s->valid){s->current=target;s->mix=mix;}
 float dm=(mix-s->mix)/64.f;
 for(unsigned i=0;i<64;i+=4){
  float sum=0;
  for(unsigned j=0;j<4;j++){
   float v=x[i+j];
   float lp=AT_RATE(.04843164f,.055989295f)*v+s->a;
   s->a=AT_RATE(.09686329f,.11197859f)*v+AT_RATE(1.28826221f,1.22819176f)*lp+s->b;
   s->b=AT_RATE(.04843164f,.055989295f)*v-AT_RATE(.48198878f,.45214895f)*lp;
   sum+=lp;
  }
  float err=target-s->current;
  s->current=__builtin_fabsf(err)<1.25f?target:s->current+AT_RATE(.00079976f,.0008704563f)*err;
  unsigned d=(unsigned)s->current,k=s->pos+CAP-d;
  if(k>=CAP)k-=CAP;
  float r=d<=s->valid?ECHO[k]:0.f;
  float u=d<s->valid?ECHO[k?k-1:CAP-1]:0.f;
  float wet=interp(r,u,s->current-(float)d);
  ECHO[s->pos]=clamp(sum*.25f+wet*feedback,-8,8);
  if(++s->pos==CAP)s->pos=0;
  if(s->valid<CAP)++s->valid;
  for(unsigned j=0;j<4;j++){
   s->mix+=dm;
   float v=interp(s->wet,wet,.25f*(float)(j+1));
   x[i+j]=x[i+j]*(1-s->mix)*make+v*.333f*s->mix;
  }
  s->wet=wet;
 }
 s->mix=mix;
}
/* Flick runs the graph on every second 96 kHz codec tick. The original
 * passes the codec rate to the predelay and input diffusers, while the
 * tank clamps its internal clock to 32000. Match their physical timings,
 * including the 32 kHz default LFO clock. */
#define RATE (FS/12.f/29761.f)
#define FRONT (FS/4.f/29761.f)
#define N(delay) ((unsigned)((delay)*RATE)+3)
#define A(t) N((t)*1.8f+16)
#define B(t) N((t)*1.8f)
#define PRE_SAMPLES ((FS+15)/16+2)
#define LENS(y) y(PRE_SAMPLES)y(N(423))y(N(321))y(N(1137))y(N(831))y(A(672))y(B(4453))y(A(1800))y(B(3720))y(A(908))y(B(4217))y(A(2656))y(B(3163))
#define ADD(i) +(i)
#define ITEM(i) (i),
_Static_assert((0 LENS(ADD))==REVERB_N,"Reverb history overlap");
static const unsigned short lengths[]={LENS(ITEM)};
static const unsigned short times[]={141,107,379,277,672,4453,1800,3720,908,4217,2656,3163};
static const float hz[]={.10f,.15f,.12f,.18f};
static void setup(Dattorro *s,__fp16 *mem){
 for(unsigned i=0;i<13;i++){
  Line *d=s->lines+i;
  d->base=mem;d->n=lengths[i];mem+=d->n;
  if(i)d->len=(float)times[i-1]*FRONT;
 }
}
/* At this reduced wet rate, repeated linear interpolation damps the
 * reverberation too quickly. Use a first-order Thiran interpolator in the
 * tank, with a half-sample offset to keep its pole well inside unity.
 * The variable predelay still uses the source linear interpolation. */
HOT static float push(Line *d,float v){
 unsigned i=d->pos,n=d->n;
 d->base[i]=v;
 unsigned k=(unsigned)d->len;
 unsigned r=i+n-k;if(r>=n)r-=n;
 d->pos=++i==n?0:i;
 /* Reuse stale memory without clearing a whole tank on the audio thread. */
 if(d->written<n)d->written++;
 float a=k<d->written?d->base[r]:0.f;
 float b=k+1<d->written?d->base[r?r-1:n-1]:0.f;
 if(n==PRE_SAMPLES)return interp(a,b,d->len-(float)k);
 d->last=b+d->frac*(a-d->last);
 return d->last;
}
HOT static float ap(Line *d,float *old,float v,float gain){
 float sum=v+gain*(*old);
 float out=*old-gain*sum;
 *old=push(d,sum);
 return out;
}
__attribute__((always_inline)) static inline float tap(Line *d,unsigned time){
 unsigned k=(unsigned)((float)time*RATE);
 unsigned r=d->pos+d->n-k;
 return k<=d->written?d->base[r>=d->n?r-d->n:r]:0.f;
}
/* Both outputs summed. Mirrored terms collapse to the same seven signed
 * taps per side, at the original sample-rate-scaled, unscaled-by-size times. */
HOT static float taps(Line *q){
 return tap(q+1,266)+tap(q+1,2974)-tap(q+2,1913)+tap(q+3,1996)
       -tap(q+1,1990)-tap(q+2,187)-tap(q+3,1066);
}
static inline float hp(float *z,float x,float g){
 float y=x-*z;*z+=g*y;return y*(1-.5f*g);
}
HOT static float tick(Dattorro *s,float x,float diff,float decay,float tone){
 x=hp(&s->dc1,x,AT_RATE(.030928f,.033616654f));
 s->lpf+=AT_RATE(.6657f,.69657372f)*(x-s->lpf);
 float a=hp(&s->hpf,s->lpf,AT_RATE(.0513f,.05570805f));
 a=push(s->lines,a);
 for(unsigned j=0;j<4;j++)a=ap(s->lines+1+j,s->prev+j,a,j<2?.75f:.625f);
 float v=0,carry=s->feed[0];
 for(unsigned j=0;j<2;j++){
  Line *q=s->lines+5+4*j;
  float y=ap(q,s->prev+4+2*j,a+s->feed[1-j],-diff);
  v+=y;
  float w=push(q+1,y);
  s->low[j]+=tone*(w-s->low[j]);
  w=hp(s->high+j,s->low[j],AT_RATE(.1461f,.157944f));
  y=ap(q+2,s->prev+5+2*j,w*decay,diff);
  w=push(q+3,y)*decay;
  if(j)s->feed[1]=w;else carry=w;
  v+=taps(q);
 }
 s->feed[0]=carry;
 return hp(&s->dc2,v,AT_RATE(.030928f,.033616654f))*.25f;
}
/* 4th-order 2.19 kHz Butterworth on the send. */
static inline float decimate(Dattorro *s,float v){
 float a=AT_RATE(.00029787977f,.000406345004f)*v+s->z[0];
 s->z[0]=AT_RATE(.00059575954f,.000812690009f)*v+AT_RATE(1.52103262f,1.48286521f)*a+s->z[1];
 s->z[1]=AT_RATE(.00029787977f,.000406345004f)*v-AT_RATE(.585745813f,.558098366f)*a;
 float b=a+s->z[2];
 s->z[2]=2*a+AT_RATE(1.73106684f,1.70332678f)*b+s->z[3];
 s->z[3]=a-AT_RATE(.804716059f,.789745054f)*b;
 return b;
}
/* Control-rate approximation to 1-exp(-2*pi*440*2^(10*tone-5)/4000). */
static float cutoff(float t){
 float x=t*10;
 unsigned n=(unsigned)x;
 float f=x-(float)n;
 float z=(float)(1u<<n)*(.02159845f/CLOCK_RATIO)*(1+f*(.69314718f+f*(.2402265f+f*(.0555041f+.0111222f*f))));
 if(z>=8)return 1;
 z*=.0625f;
 float p=1-z*(1-z*(.5f-z*(.16666667f-z*.04166667f)));
 p*=p;p*=p;p*=p;p*=p;
 return 1-p;
}
static const float targets[2][5]={{.08f,.55f,.85f,.10f,.70f},{.14f,.95f,.80f,.25f,.82f}};
void plate(Dattorro *s,__fp16 *mem,float *x,const float *p,unsigned id,unsigned fresh){
 float mix=unit(p[0]);
 if(fresh){setup(s,mem);s->morph=mix;s->mix=mix;}
 float diff=mix-s->morph;
 if(__builtin_fabsf(diff)>.002f)s->morph+=clamp(diff,-256.f/FS,256.f/FS);
 float t=id==7?0:s->morph;
 float q[5];
 for(unsigned j=0;j<5;j++)q[j]=interp(unit(p[1+j]),targets[id==8][j],t);
 /* Avoid unity feedback in a finite-precision tank. Leave both Flick
  * endpoints (Hall and Bloom) and all factory values unaltered. */
 q[1]=clamp(q[1],0,.975f);
 q[4]=clamp(q[4],0,.96f);
 float scale=id==8?1.6f:1.0075f+t*.7925f;
 float tone=cutoff(q[2]),mod=q[3];
 float predelay=(FS/16.f)*q[0];
 s->pre=fresh?predelay:interp(s->pre,predelay,AT_RATE(.10f,.10834689f));
 s->lines[0].len=s->pre;
 for(unsigned j=0;j<4;j++){
  float phase=s->phase[j];
  float lfo=phase<.25f?phase*8-1:(1-phase)*(8.f/3)-1;
  phase+=hz[j]*(.5f+mod)*(96.f/FS);
  s->phase[j]=phase>=1?phase-1:phase;
  s->lines[5+2*j].len=RATE*((float)times[4+2*j]*scale+16*(.1f+.9f*mod)*lfo);
  s->lines[6+2*j].len=RATE*(float)times[5+2*j]*scale;
 }
 for(unsigned i=1;i<=12;i++){
  Line*d=s->lines+i;
  float len=i<=4?(float)times[i-1]*FRONT:d->len;
  float cut=(float)(unsigned)(len-.5f),frac=len-cut;
  d->len=cut;
  d->frac=(1-frac)/(1+frac);
 }
 float dMix=(mix-s->mix)/64;
 for(unsigned i=0;i<64;i+=8){
  float input=0;
  for(unsigned j=0;j<8;j++)input=decimate(s,clamp(x[i+j],-1,1));
  float y=tick(s,input*1.00714032f,q[4],q[1],tone);
  /* Cubic interpolation of just the mono wet return. */
  float a=s->a,b=s->b,c=s->c;
  float f=.5f*(c-a),g=a-2.5f*b+2*c-.5f*y,h=.5f*(y-a)+1.5f*(b-c);
  for(unsigned j=0;j<8;j++){
   float u=(float)j*.125f;
   float out=b+u*(f+u*(g+u*h));
   s->mix+=dMix;
   float wet=id==8?clamp(s->mix+.1f,0,1):s->mix;
   float dry=1-(id==6?.5f:1)*wet;
   x[i+j]=dry*clamp(x[i+j],-1,1)+wet*out;
  }
  s->a=b;s->b=c;s->c=y;
 }
 s->mix=mix;
}
