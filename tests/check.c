// SPDX-License-Identifier: GPL-3.0-or-later
#include <assert.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdatomic.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "../parametric/gain.h"
#include "../pocketstack-pro/address.h"
#include "../pocketstack-pro/mixer.h"
#include "../pocketstack/tuner523.h"
#include "../stack-six/half32.h"
#define STACK_SIM
#include "../stack-six/valve_tables.h"
#include "../stack-six/f6_trem.h"
#define STACK_FS 48000
#include "../core/stack_core.h"

static void check_tuner(void){
    const int notes[]={38,40,45,50,55,59,64,69};
    for(int offset=-12;offset<=12;offset+=12)for(unsigned j=0;j<8;j++){
        Pitch523 pitch={0};
        double hz=440*exp2((notes[j]-69+offset*.01)/12);
        int16_t signal[64];
        for(unsigned i=0;i<360;i++){
            for(unsigned k=0;k<64;k++)
                signal[k]=(int16_t)(9000*sin(2*M_PI*hz*(64*i+k)/44100));
            feed523(&pitch,signal,i,440);
        }
        assert(pitch.note==notes[j] && abs(pitch.cents-offset)<=1);
        memset(signal,0,sizeof signal);
        for(unsigned i=360;i<640;i++)feed523(&pitch,signal,i,440);
        assert(pitch.note==0);
    }
    puts("PocketStack   24 pitch checks and silence release");
}
static void check_pro(void){
    for(unsigned a=0;a<256;a++){
        uint8_t msg[]={0xf0,a&127,1,0xf7};
        assert(pf_address(msg,a<128?3:4,1,3)==(a<=151 && a!=65?a:0));
    }
    uint8_t bad[]={0xf0,1,2,0xf7};
    assert(!pf_address(bad,4,1,3) && !pf_address(bad,1,1,3));
    state.master_goal=1;
    levels.amp.cap=levels.amp.gain=levels.output=1;
    float dry[48]={0},left[48],right[48],a[48]={0},b[48]={0};
    pf_aux[0]=a;pf_aux[1]=b;pf_backing=1;
    double peak=0;
    for(int j=0;j<500;j++){
        for(int i=0;i<48;i++){
            left[i]=i==j%48?3:0;
            right[i]=0;
            b[i]=-.25f;
        }
        output_buses(dry,left,right,0,0);
        for(int i=0;i<48;i++){
            assert(isfinite(left[i]) && isfinite(right[i]));
            if(!j)assert(left[i]==0 && right[i]==0);
            if(j>150)assert(right[i]<-.05f);
            peak=fmax(peak,stereo_peak(left[i],right[i]));
        }
    }
    assert(peak<=.89126 && peak>.88);
    printf("PocketStack Pro   address map and 500 mixer blocks, peak %.6f\n",peak);
}
static void check_parametric(void){
    Knob k={0};
    GainBuffer dst={0};
    for(int i=0;i<6;i++){
        if(i<5)k.gain[i][0]=2;
        for(int j=0;j<121;j++) k.row[i][j]=i+1;
    }
    update_knob(&dst,&k,13);
    assert(dst.la0_w[0]==5 && dst.la0_w[1869]==2.5f);
    unsigned count=0;
    for(int i=0;i<1871;i++)count+=dst.la0_w[i]!=0;
    assert(count==121);
    float pos=11;
    for(int i=0;i<1000;i++){
        float before=pos;
        slide(&dst,&k,&pos,18);
        assert(pos>=before && pos-before<.02501f);
    }
    assert(pos==18 && dst.la0_w[0]==12 && dst.la0_w[1869]==6);
    for(int i=0;i<1000;i++){
        float before=pos;
        slide(&dst,&k,&pos,11);
        assert(pos<=before && before-pos<.02501f);
    }
    assert(pos==11 && dst.la0_w[0]==2 && dst.la0_w[1869]==1);
    const float anchors[]={11,12,14,15,17,18};
    for(int i=0;i<6;i++){
        update_knob(&dst,&k,anchors[i]);
        assert(dst.la0_w[0]==2*(i+1) && dst.la0_w[1869]==i+1);
    }
    puts("Parametric   121 fields, six anchors and bidirectional gain sweep");
}
static void check_tonex(void){
    float hist[79]={0},x[48],up2[96];
    for(int i=0;i<48;i++) x[i]=1;
    up32(hist,x,up2);up32(hist,x,up2);
    for(int i=0;i<96;i++)assert(fabsf(up2[i]-1)<.001);
    F6TremCtl ctl=f6tm_defaults(F6TM_BROWN61);
    assert(f6tm_valid(&ctl));
    ctl.rate=101;assert(!f6tm_valid(&ctl));
    Stack core={0};
    for(int i=0;i<48000;i++){
        float t=i/48000.f;
        float a=stack_sin(t);
        assert(fabsf(a-sinf(2*M_PI*t))<.000002f);
        assert(isfinite(stack_sample(&core,i==0?.5f:0,a)));
    }
    puts("Stack Six and core   half-band DC response, control limits and oscillator");
}
int main(void){
    check_tuner();
    check_pro();
    check_parametric();
    check_tonex();
    return 0;
}
