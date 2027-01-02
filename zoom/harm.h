/* Pocket Master r42 oscillator and RC split with the Zoom's stereo controls.
 * Per-channel crossover histories stay independent at every Width. */
#define COUNT 7
#define COOKIE 0x42485402u
#define HISTORY 0
typedef struct {
    Header h;
    float phase, low[2], high[2];
} State;
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(valid)
#pragma FUNC_ALWAYS_INLINE(osc)
#pragma FUNC_ALWAYS_INLINE(coeff)
#endif
static int valid(const State *s) { return unit(s->phase) && s->phase<1.f; }
static float osc(float phase) {
    if(phase<0.f)phase+=1.f;
    if(phase>=1.f)phase-=1.f;
    float x=phase<.25f ? 4.f*phase : phase<.75f ? 2.f-4.f*phase : 4.f*phase-4.f;
    float q=x*x;
    float y=x*(1.7984574040f+q*(-1.2975867261f+q*(.7613162847f+
            q*(-.3237020071f+q*.0615150445f))));
    return y>1.f ? 1.f : y< -1.f ? -1.f : y;
}
static float coeff(float hz) {
    float x=hz*(3.14159265f/44100.f), q=x*x;
    float g=x*(1.f+q*(.333333333f+q*.133333333f));
    return g*recip(1.f+g);
}
static void render(State *s,float *history,float *bus,float fade,float old_first) {
    const float *p=s->h.p;
    float advance=(.5f+11.5f*p[0])*(16.f/44100.f);
    float scale=.5f+p[2], a=coeff(144.f*scale), b=coeff(636.f*scale);
    float spread=.125f*p[5], depth=p[1];
    /* The two RC paths can peak together on an attack. Reserve up to
     * 1.16 dB at full depth without reducing modulation contrast or
     * inserting a signal-dependent limiter. Depth zero remains unity. */
    float level=2.f*p[3]*(1.f-.125f*depth);
    unsigned ch,i;
    (void)history;(void)old_first;
    for(ch=0;ch<2;++ch){
        float weight=ch ? 2.f*p[6] : 2.f*(1.f-p[6]);
        float mix=fade*p[4]*(weight>1.f ? 1.f : weight);
        float lo=clean(s->low[ch]),hi=clean(s->high[ch]);
        float phase=s->phase+(ch ? spread : -spread);
        /* Interpolate the rounded oscillator over one 16-frame interval.
         * Both channels use the same phase clock, including at wrap. At
         * 12 Hz this interval spans less than 0.00436 of a cycle. */
        float mod=depth*osc(phase);
        float slope=(depth*osc(phase+advance)-mod)*(1.f/16.f);
        for(i=0;i<16;++i){
            float dry=clean(bus[16*ch+i]);
            float v=(dry-lo)*a, low=lo+v;
            lo=low+v;
            v=(dry-hi)*b;
            float high=dry-(hi+v);
            hi+=2.f*v;
            float wet=dry+mod*(low-high);
            float out=blend(dry,wet*level,mix);
            /* Keep a valid dry sample if the wet combination crosses
             * the bus guard. Do not punch a zero into a hot transient. */
            bus[16*ch+i]=out<8.f && out> -8.f ? out : dry;
            mod+=slope;
        }
        s->low[ch]=lo;s->high[ch]=hi;
    }
    s->phase+=advance;
    if(s->phase>=1.f)s->phase-=1.f;
}
