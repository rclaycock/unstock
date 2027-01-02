// SPDX-License-Identifier: GPL-3.0-or-later
// One translation unit per voice, as on the pedal. Parameters use 0..1.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
typedef struct { unsigned blocks; float p[10]; } Header;
static inline float clean(float a) { return fabsf(a)<8 ? a : 0; }
static inline int unit(float a) { return a>=0 && a<=1; }
static inline float blend(float a,float b,float t) { return t==1 ? b : a+t*(b-a); }
static inline float recip(float a) { return 1.f/a; }
#include VOICE
static State voice;
static float store[HISTORY/sizeof(float)+1];

bool ENTRY(float *l,float *r,const float *params,unsigned n) {
    if(n!=COUNT) return false;
    for(unsigned j=0;j<n;j++){
        if(!unit(params[j])) return false;
        voice.h.p[j]=params[j];
    }
    for(unsigned offset=0; offset<192; offset+=16) {
        float bus[32];
        for(unsigned j=0;j<16;j++){
            bus[j]=l[offset+j];
            bus[j+16]=r[offset+j];
        }
        render(&voice,store,bus,1,params[0]);
        if(!valid(&voice)) return false;
        voice.h.blocks++;
        for(unsigned j=0;j<16;j++){
            l[offset+j]=bus[j];
            r[offset+j]=bus[j+16];
        }
    }
    return true;
}
