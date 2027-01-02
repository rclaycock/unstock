// SPDX-License-Identifier: GPL-3.0-or-later
// Extracted from the 05.13 core for standalone use.
#include "clock.h"
#include "flick_core.h"
#include "controls.h"
typedef struct {
    float plate,bass,band,bright,common,dc,low_in,high_in,last;
    float knob[4],level,mix,rate,depth,phase;
} Brown61;
static float gain(float db) {
    static const float g[]={.25118864f,.28183829f,.31622777f,.35481339f,.39810717f,
      .44668359f,.50118723f,.56234133f,.63095734f,.70794578f,.79432823f,.89125094f,
      1.f,1.12201845f,1.25892541f,1.41253754f,1.58489319f,1.77827941f,
      1.99526231f,2.23872114f,2.51188643f,2.81838293f,3.16227766f,3.54813389f,3.98107171f};
    return g[(int)db+12];
}
#include "brown61.h"
