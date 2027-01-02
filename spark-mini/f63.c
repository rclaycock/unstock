/* SPDX-License-Identifier: GPL-3.0-or-later
 * Add Flick 63 to PocketFlick using its existing shared reverb arena.
 * This target has one audio stream. The MINI trial's control packing and
 * model-selection code are intentionally absent.
 */
typedef struct {float p[6];} Header;
static float dispersion[48];
static inline float *dispersion_state(void){return dispersion;}
static inline float clean(float x){return __builtin_isfinite(x)?x:0.f;}
static inline float recip(float x){return 1.f/x;}
#include "recall_spring.h"
static State spring;
void mini_flick63(float *ring,float *x,const float *knobs,unsigned fresh){
    static const unsigned char index[6]={0,1,3,4,2,5};
    /* A new voice ignores all earlier ring samples until written again. */
    if(fresh)spring=(State){0};
    for(unsigned i=0;i<64;i+=32){
        for(unsigned j=0;j<6;j++){
            float t=knobs[index[j]]*.01f;
            float a=spring.h.p[j];
            spring.h.p[j]=(fresh||__builtin_fabsf(t-a)<.0001f)?t:a+.07f*(t-a);
        }
        render(&spring,ring,x+i,1.f,0.f);
    }
}
