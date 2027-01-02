#pragma once
#include "clock.h"
/* SPDX-License-Identifier: GPL-3.0-or-later */
typedef struct {
 unsigned pos,valid;
 float current,a,b,wet,mix;
} Digital;
typedef struct {
 __fp16 *base;
 unsigned n,pos,written;
 float len,frac,last;
} Line;
typedef struct {
 Line lines[13];
 float phase[4],prev[8],feed[2],low[2],high[2],dc1,dc2,hpf,lpf;
 float z[4],a,b,c,morph,mix,pre;
} Dattorro;
void digital(Digital*,__fp16 *,float*,const float*);
void plate(Dattorro*,__fp16 *,float*,const float*,unsigned,unsigned);
