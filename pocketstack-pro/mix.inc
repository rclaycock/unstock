// Included at the output of the 60032 wet chain. The codec is 48 kHz.
// Preserve guitar volume, bypass, cuts, and ramp. Stereo backing enters
// only after the effects. Both signals obey the master and peak protection.
extern const float *pf_aux[2];
extern unsigned pf_backing;
static float guitar_gain=1, aux_gain;
static void output_buses(const float *in,float *l,float *r,int mode,int muted){
    (void)mode;
    float out=db((int)trims[TR_OUT]-64);
    Peaks *m=&levels.now;
    float gg=1-global27[12]*.01f, bg=1-global27[11]*.01f;
    float gt=global27[13]?0:gg*gg;
    float bt=(!levels.maintenance && pf_backing && pf_aux[0] && pf_aux[1])?bg*bg:0;
    for(unsigned i=0;i<BLOCK;i++){
        float x=safe(in[i]);
        state.dry_mix=ramp(state.dry_mix,state.bypass,1.f/240.f);
        if(muted){if(state.safety)state.safety--;}
        else if(state.safety<480)state.safety++;
        levels.output=glide(levels.output,out);
        float fade=state.safety*(1.f/480.f);
        float wet=fade*(1-state.dry_mix)*levels.output,dry=fade*state.dry_mix*x;
        float a=wet*safe(l[i])+dry,b=wet*safe(r[i])+dry;
        m->fx=bigger(m->fx,stereo_peak(a,b));
        state.master+=.003f*(state.master_goal-state.master);
        if(state.master_goal==0 && state.master<.000001f)state.master=0;
        guitar_gain=glide(guitar_gain,gt);
        aux_gain=glide(aux_gain,bt);
        float al=pf_aux[0]?safe(pf_aux[0][i]):0;
        float ar=pf_aux[1]?safe(pf_aux[1][i]):0;
        l[i]=(a*guitar_gain+al*aux_gain)*state.master;
        r[i]=(b*guitar_gain+ar*aux_gain)*state.master;
    }
    protect(&levels.amp,l,r,&m->out,&m->reduction);
}
