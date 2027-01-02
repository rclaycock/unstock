// SPDX-License-Identifier: GPL-3.0-or-later
#include "../pocketstack/stack.h"
#include "../pocketstack/brown.h"
#include <stdbool.h>

void pocket_brown(float *x){
    static Brown61 s;
    const Controls p={.voice=BROWN61,.hz=3.5f,.amount=55};
    brown_frame(&s,&p,x);
}
void pocket_echo(float *x){
    static Digital s;
    static __fp16 ring[ECHO_N];
    const float p[]={35,390,36,1,0};
    digital(&s,ring,x,p);
}
void pocket_plate(float *x){
    static Dattorro s;
    static __fp16 ring[REVERB_N];
    static bool fresh=true;
    const float p[]={35,8,55,85,10,70};
    plate(&s,ring,x,p,7,fresh);
    fresh=false;
}
