/* Original stereo tank. The input dispersion and drive follow Studio Spring
 * r42. Zoom and Pocket Master native reverb routines are not involved. */
#define HISTORY (4096u*4u)
#define COOKIE 0x42535001u
#define COUNT 6
typedef struct {
    Header h;
    unsigned filled, drip_filled;
    unsigned short at[14];
    float lp[8], input[2][2], dc, wet[2];
} State;
/* Four Drip paths, two common diffusers, then eight irregular tank lines. */
static const unsigned short length[14]={11,19,31,39,59,83,167,211,263,331,379,433,541,613};
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(valid)
#pragma FUNC_ALWAYS_INLINE(scatter)
#endif
static int valid(const State *s) {
    for(unsigned k=0;k<14;k++)if(s->at[k]>=length[k])return 0;
    return s->filled<=613 && s->drip_filled<=39;
}
static float scatter(State *s,float *line,unsigned k,float x,float g) {
    unsigned n=length[k], pos=s->at[k];
    unsigned filled=k<4 ? s->drip_filled : s->filled;
    float y=(filled<n ? 0.f : clean(line[pos]))-g*x;
    line[pos]=clean(x+g*y);
    s->at[k]=(pos+1==n) ? 0 : pos+1;
    return y;
}
static void render(State *s,float *hist,float *bus,float fade,float old_first) {
    float *p=s->h.p;
    float u=1.f-p[1], feedback=.975f-.435f*u*u*u;
    float damp=(.32f+.62f*p[2])*(.73f+.27f*p[4]);
    float gain=p[5]<=.5f ? .25f+1.5f*p[5] : 1.f+10.6f*(p[5]-.5f);
    float compensation=gain>1.f ? recip(1.f+.46f*(gain-1.f)) : 1.f;
    float age=.24f+.76f*p[4], g=.21f+.48f*p[3], amount=p[3]*p[3];
    (void)old_first;
    for(unsigned i=0;i<16;i+=4){
        float send[2], pickup[2], z[8], sum=0.f;
        for(unsigned ch=0;ch<2;ch++){
            float a=s->input[ch][0], b=s->input[ch][1];
            /* Cascaded smoothing and averaging ahead of the 4:1 tank. */
            float avg=0.f;
            for(unsigned j=0;j<4;j++){
                float x=clean(bus[16*ch+i+j]);
                a+=.55f*age*(x-a); b+=.55f*(a-b);
                avg+=b;
            }
            s->input[ch][0]=a;s->input[ch][1]=b;
            send[ch]=.25f*avg;
        }
        float mid=.5f*(send[0]+send[1]);
        s->dc+=.028f*(mid-s->dc);
        float side=.25f*(send[0]-send[1]);
        float x=(mid-s->dc)*gain;
        float mag=x<0.f ? -x : x;
        if(gain>1.f && mag>.6f){
            float d=mag-.6f;
            x=(x<0.f ? -1.f : 1.f)*(.6f+.35f*d*recip(.35f+d));
        }
        x*=compensation;
        float chirp=x;
        unsigned off=0;
        if(amount>0.f){
            for(unsigned k=0;k<4;k++){
                chirp=scatter(s,hist+off,k,chirp,g);
                off+=length[k];
            }
            if(s->drip_filled<39)++s->drip_filled;
            x=blend(x,chirp,amount);
        } else {
            /* No history reads at zero, including on reopening until filled. */
            s->drip_filled=0;
            off=100;
        }
        for(unsigned k=4;k<6;k++){
            x=scatter(s,hist+off,k,x,.56f);
            off+=length[k];
        }
        unsigned start=off;
        for(unsigned k=0;k<8;k++){
            float y=s->filled<length[k+6] ? 0.f : clean(hist[off+s->at[k+6]]);
            s->lp[k]+=damp*(y-s->lp[k]);
            z[k]=s->lp[k]; sum+=z[k];
            off+=length[k+6];
        }
        /* Reflect in eight dimensions, then flip four signs. Both transforms
         * preserve energy. Only the gain and low pass attenuate each loop. */
        off=start;
        for(unsigned k=0;k<8;k++){
            float back=feedback*(z[k]-.25f*sum);
            float drive=x+((k&1) ? side : -side);
            unsigned n=length[k+6], at=s->at[k+6];
            hist[off+at]=clean(((k&2) ? -back : back)+.36f*drive);
            s->at[k+6]=at+1==n ? 0 : at+1;
            off+=n;
        }
        if(s->filled<613)++s->filled;
        float centre=.43f*(z[0]-z[1]+z[2]-z[3]+z[4]-z[5]+z[6]-z[7]);
        float spread=.30f*(z[0]+z[1]-z[2]-z[3]-z[4]-z[5]+z[6]+z[7]);
        centre+=.28f*amount*chirp;
        pickup[0]=centre+spread;pickup[1]=centre-spread;
        for(unsigned ch=0;ch<2;ch++){
            for(unsigned j=0;j<4;j++){
                float *io=bus+16*ch+i+j;
                float wet=blend(s->wet[ch],pickup[ch],.25f*(float)(j+1));
                *io=clean(blend(clean(*io),wet,p[0]*fade));
            }
            s->wet[ch]=pickup[ch];
        }
    }
}
