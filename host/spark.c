// SPDX-License-Identifier: GPL-3.0-or-later
#include "../spark-mini/mini.h"
#include <stdbool.h>

void pocket_brown(float *x);
void spring_mono(float *x){
    static float history[4096];
    static bool fresh=true;
    const float p[]={35,80,50,50,50,50};
    mini_stack63(history,x,p,fresh);
    fresh=false;
}
bool spark_echo(float *x, unsigned id){
    static __fp16 ring[32768];
    static bool fresh=true;
    static const Controls patches[]={
        {7,{390,2,2,34,60,30}}, {8,{320,35,32,45,55,45}}, {9,{36,1,20,35,50,35}}
    };
    if(id>=3 || !mini_delay_valid(&patches[id])) return false;
    mini_delay(ring,x,&patches[id],fresh);
    fresh=false;
    return true;
}
