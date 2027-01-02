// SPDX-License-Identifier: GPL-3.0-or-later
// Ordinals and fractional offsets are exact integers. n input frames
// produce ceil(n*160/147) Stack ticks and n or n+1 returned samples.
enum { taps=80 };
typedef struct {float h[2*taps];int pos;} Line;
static float up[160][taps],down[147][taps];
static struct {
    int rate,src,dst,at,count;
    Line in,l,r;
    float x[48],left[48],right[48],fifo[4][2],gain;
} io;
static void table(float (*a)[taps],int phases,double cutoff){
    for(int k=0;k<phases;k++){
        double sum=0;
        for(int j=0;j<taps;j++){
            double x=j+(double)k/phases-taps/2;
            double theta=2*M_PI*x/taps;
            double w=.42+.5*cos(theta)+.08*cos(2*theta);
            a[k][j]=w*(x==0?cutoff:sin(M_PI*x*cutoff)/(M_PI*x));
            sum+=a[k][j];
        }
        for(int j=0;j<taps;j++)a[k][j]/=sum;
    }
}
static inline void push(Line *s,float x){
    if(!s->pos)s->pos=taps;
    int p=--s->pos;s->h[p]=s->h[p+taps]=x;
}
static inline float fir(Line *s,const float *f){
    const float *x=s->h+s->pos;
    float a=0,b=0,c=0,d=0;
    for(int j=0;j<taps;j+=4){
        a+=x[j]*f[j];b+=x[j+1]*f[j+1];c+=x[j+2]*f[j+2];d+=x[j+3]*f[j+3];
    }
    return a+b+c+d;
}
int fp_reset(int rate){
    if(!ready||(rate!=44100&&rate!=48000))return 0;
    memset(&io,0,sizeof io);io.rate=rate;
    table(up,160,.935);table(down,147,.935*147/160);
    apply();
    audio_mute(1);
    for(int i=0;i<150;i++)sim_block(io.x,io.left,io.right);
    audio_mute(0);
    for(int i=0;i<120;i++)sim_block(io.x,io.left,io.right);
    memset(io.left,0,sizeof io.left);memset(io.right,0,sizeof io.right);
    atomic_store(&active,active_index()+1);
    atomic_store(&blocks,0);atomic_store(&faults,0);
    return !audio_faults()&&!audio_pending();
}
static inline void step48(float x,float *l,float *r){
    *l=io.left[io.at];*r=io.right[io.at];io.x[io.at]=x;
    if(++io.at==48){
        io.at=0;apply();sim_block(io.x,io.left,io.right);
        atomic_fetch_add(&blocks,1);
        atomic_store(&active,active_index()+1);
        if(audio_faults()||pre_error)atomic_fetch_add(&faults,1);
    }
}
static inline void step44(float x,float *l,float *r){
    push(&io.in,x);
    while(io.src<160){
        float a,b;step48(fir(&io.in,up[io.src]),&a,&b);io.src+=147;
        push(&io.l,a);push(&io.r,b);
        if(io.dst<147){
            io.fifo[io.count][0]=fir(&io.l,down[io.dst]);
            io.fifo[io.count++][1]=fir(&io.r,down[io.dst]);
            io.dst+=160;
        }
        io.dst-=147;
    }
    io.src-=160;
    if(io.count<1||io.count>2){
        *l=*r=0;io.count=0;atomic_fetch_add(&faults,1);return;
    }
    *l=io.fifo[0][0];*r=io.fifo[0][1];
    if(--io.count)memcpy(io.fifo[0],io.fifo[1],2*sizeof(float));
}
static float bound_sample(float x){
    if(!isfinite(x)){atomic_fetch_add(&faults,1);return 0;}
    return fminf(1.f,fmaxf(-1.f,x));
}
void fp_render(const float *in,float *left,float *right,unsigned n){
    float peak=0,out=0;
    int silent=atomic_load(&muted);
    for(unsigned i=0;i<n;i++){
        float a=0,b=0,x=bound_sample(in[i]);
        if(io.rate==44100)step44(x,&a,&b);
        else if(io.rate==48000)step48(x,&a,&b);
        float goal=silent?0:level*.01f;
        io.gain+=fmaxf(-.004f,fminf(.004f,goal-io.gain));
        left[i]=bound_sample(a*io.gain);right[i]=bound_sample(b*io.gain);
        peak=fmaxf(peak,fabsf(x));out=fmaxf(out,fmaxf(fabsf(left[i]),fabsf(right[i])));
    }
    atomic_store(&meters[0],(unsigned)(peak*10000));atomic_store(&meters[1],(unsigned)(out*10000));
}
