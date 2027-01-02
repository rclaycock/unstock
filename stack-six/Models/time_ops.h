// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Included after the pinned load line and the 48k coefficients.
// An algebraic barrier for Faust's simplifier only. No extra rounding at runtime.
static inline float f6tm_round(float x){return x;}
static inline float f6tm_mix(float x,float y,float t){return t==0.f?x:t==1.f?y:x+t*(y-x);}
static inline float f6tm_bound(float u){return __builtin_fminf(511.999f,__builtin_fmaxf(0.f,u));}
static inline float f6tm_current(int i){return f6tm_loaded_current[i];}
