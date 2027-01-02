// SPDX-License-Identifier: GPL-3.0-or-later
#define STACK_SIM
#include "../stack-six/valve_tables.h"
#include "../stack-six/f6_trem.h"
#include <stdbool.h>

bool tonex_block(float *l,float *r,unsigned mode){
    static F6Trem state;
    F6TremCtl controls=f6tm_defaults(mode);
    if(!f6tm_valid(&controls)) return false;
    for(unsigned i=0;i<192;i+=48) f6tm_post48(&state,&controls,l+i,r+i);
    return true;
}
