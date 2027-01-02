/* SPDX-License-Identifier: GPL-3.0-or-later
 * Portable adaptation of Boyd Timothy's Flick HarmonicTremolo (2025-26).
 * Independent history per channel, shared sine phase. No dynamic allocation.
 * Biquads share input delays with the preceding output pair. */
#include "coeff.h"
typedef struct {
    float lo, prev, hi, raw, hp;
    float l1,l2, s1,s2, b1,b2, t1,t2;
} Stack;
#ifdef __TI_COMPILER_VERSION__
#pragma FUNC_ALWAYS_INLINE(stack_sample)
#pragma FUNC_ALWAYS_INLINE(stack_sin)
#endif
/* Fold cycles to [-pi/2,pi/2] for the odd sine series. */
static inline float stack_sin(float p){
    if(p>=1.f)p-=1.f;
    float x=6.28318530718f*(p<.25f?p:p<.75f?.5f-p:p-1.f);
    float z=x*x;
    return x*(1.f+z*(-.1666666667f+z*(.00833333333f+z*(-.000198412698f+
              z*(.00000275573192f-z*.0000000250521084f)))));
}
static inline float stack_sample(Stack *s, float in, float mod){
    float lo=F_LO1*in+F_LO0*s->lo;
    float hi=F_HI1*(in-s->prev)+F_HI0*s->hi;
    float raw=lo*(1.f+mod)+hi*(1.f-mod);
    float hp=F_HP1*(raw-s->raw)+F_HP0*s->hp;
    float l=F_LP1*hp+F_LP0*s->l1;
    float sh=F_SHELF0*l+F_SHELF1*s->l1+F_SHELF2*s->l2-F_SHELF3*s->s1-F_SHELF4*s->s2;
    float b=F_BODY0*sh+F_BODY1*s->s1+F_BODY2*s->s2-F_BODY3*s->b1-F_BODY4*s->b2;
    float t=F_TOP0*b+F_TOP1*s->b1+F_TOP2*s->b2-F_TOP3*s->t1-F_TOP4*s->t2;
    s->lo=lo;s->prev=in;s->hi=hi;s->raw=raw;s->hp=hp;
    s->l2=s->l1;s->l1=l;s->s2=s->s1;s->s1=sh;
    s->b2=s->b1;s->b1=b;s->t2=s->t1;s->t1=t;
    return 1.2f*t;
}
