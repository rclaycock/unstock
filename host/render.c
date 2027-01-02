// SPDX-License-Identifier: GPL-3.0-or-later
// Internal pipe. One process owns the effect histories for one take.
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
typedef bool (*Processor)(float*,float*,const float*,unsigned);
#define ZOOM(name) bool name(float*,float*,const float*,unsigned)
ZOOM(valve); ZOOM(spring63); ZOOM(brown); ZOOM(tapeplus); ZOOM(verb);
ZOOM(trem); ZOOM(ht); ZOOM(spring42); ZOOM(harm42);
bool tonex_block(float*,float*,unsigned);
void pocket_brown(float*), pocket_echo(float*), pocket_plate(float*), spring_mono(float*);
bool spark_echo(float*,unsigned);

typedef struct { const char *name; Processor run; unsigned count; float p[10]; } Voice;
static const Voice zoom[]={
    {"valve",valve,9,{.35,.49,.40,.48,.16,.50,.75,.45,.40}},
    {"spring63",spring63,6,{.35,.80,.50,.50,.50,.50}},
    {"brown",brown,9,{.13,.80,.50,1,.50,.50,.50,.65,.50}},
    {"tape",tapeplus,9,{.32,.36,.25,.35,.24,0,.65,.45,.50}},
    {"verb",verb,7,{.35,.55,.55,.08,.50,.25,.55}},
    {"trem",trem,7,{.13,.55,1,.34,.50,.65,.50}},
    {"ht",ht,4,{.26,.55,1,.35}},
    {"spring42",spring42,6,{.35,.55,.55,.32,.80,.50}},
    {"harm42",harm42,7,{.26,.55,.50,.50,1,0,.50}}
};
static bool process(const char *name, float *l,float *r){
    if(!strcmp(name,"zoom-trio")){
        for(int i=0;i<3;i++)
            if(!zoom[i].run(l,r,zoom[i].p,zoom[i].count))return false;
        return true;
    }
    for(unsigned j=0;j<sizeof zoom/sizeof *zoom;j++)
        if(!strcmp(name,zoom[j].name))
            return zoom[j].run(l,r,zoom[j].p,zoom[j].count);
    const char *modes[]={"sine","harmonic","opto","original","brown61","black63"};
    for(unsigned j=0;j<6;j++) if(!strcmp(name,modes[j]))return tonex_block(l,r,j);

    for(int i=0;i<192;i+=64){
        float *x=l+i;
        for(int k=0;k<64;k++)x[k]=(x[k]+r[i+k])*.5f;
        if(!strcmp(name,"spring-first")) {spring_mono(x);pocket_brown(x);}
        else if(!strcmp(name,"brown-first")) {pocket_brown(x);spring_mono(x);}
        else if(!strcmp(name,"mini-spring"))spring_mono(x);
        else if(!strcmp(name,"pocket-brown"))pocket_brown(x);
        else if(!strcmp(name,"pocket-echo"))pocket_echo(x);
        else if(!strcmp(name,"pocket-plate"))pocket_plate(x);
        else if(!strcmp(name,"mini-drum")){if(!spark_echo(x,0))return false;}
        else if(!strcmp(name,"mini-oil")){if(!spark_echo(x,1))return false;}
        else if(!strcmp(name,"mini-pitch")){if(!spark_echo(x,2))return false;}
        else return false;
        memcpy(r+i,x,64*sizeof(float));
    }
    return true;
}
int main(int argc,char **argv){
    if(argc!=2)return 2;
    float data[384],l[192],r[192];
    for(;;){
        size_t n=fread(data,sizeof(float),384,stdin);
        if(!n)return ferror(stdin)?3:0;
        if(n!=384)return 4;
        for(unsigned i=0;i<192;i++){
            l[i]=data[2*i]; r[i]=data[2*i+1];
            if(!isfinite(l[i])||!isfinite(r[i])||fabsf(l[i])>1||fabsf(r[i])>1)return 5;
        }
        if(!process(argv[1],l,r))return 6;
        for(unsigned i=0;i<192;i++){
            if(!isfinite(l[i]) || !isfinite(r[i]))return 7;
            data[2*i]=l[i]; data[2*i+1]=r[i];
        }
        if(fwrite(data,sizeof(float),384,stdout)!=384)return 8;
    }
}
