// SPDX-License-Identifier: GPL-3.0-or-later
// Gain interpolation from 60032. The host supplies a flat scratch array.
#pragma once
typedef struct { float la0_w[1871]; } GainBuffer;
typedef struct {float row[6][121],gain[5][7];} Knob;
_Static_assert(sizeof(Knob)==3044,"table");
static void update_knob(GainBuffer *dst,const Knob *k,float g){
    int i=g<12.f?0:g<14.f?1:g<15.f?2:g<17.f?3:4;
    static const float pos[5]={11,12,14,15,17},inv[5]={1,.5,1,.5,1};
    float t=(g-pos[i])*inv[i];
    const float *a=k->row[i],*b=k->row[i+1],*pol=k->gain[i];
    float s=pol[6];for(int j=5;j>=0;j--)s=s*t+pol[j];
    float *p=dst->la0_w;
    for(int j=0;j<3;j++)p[j]=(a[j]+t*(b[j]-a[j]))*s;
    for(int l=0,q=3;l<23;l++){
        q+=(l==14||l==15)?138:57;
        int in=3+3*l;
        for(int j=0;j<3;j++)p[q+j]=(a[in+j]+t*(b[in+j]-a[in+j]))*s;
        q+=15;
    }
    for(int j=0;j<49;j++)p[1821+j]=a[72+j]+t*(b[72+j]-a[72+j]);
}

static void slide(GainBuffer *dst,const Knob *k,float *position,float target){
    float current=*position;
    if(current==target)return;
    float d=target-current;
    if(d<.00005f&&d>-.00005f)current=target;
    else{
        float step=d*.095f;
        current+=step>.025f?.025f:step<-.025f?-.025f:step;
    }
    *position=current;update_knob(dst,k,current);
}
