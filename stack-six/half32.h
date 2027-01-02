#pragma once
static inline float phase32(const float *p,unsigned step){
 static const float h[16]={2.8499627483e-19f,8.2357935218e-05f,-3.6873173147e-04f,9.5245304649e-04f,-1.9780797996e-03f,3.6465157472e-03f,-6.2203428529e-03f,1.0034449022e-02f,-1.5522295412e-02f,2.3279671716e-02f,-3.4217114382e-02f,4.9939398966e-02f,-7.3801896835e-02f,1.1452681329e-01f,-2.0429804103e-01f,6.3394484232e-01f};
 float y=0;
 for(unsigned k=0;k<16;k++)y+=h[k]*(p[k*step]+p[(31-k)*step]);
 return y;
}
static inline void up32(float *hist,const float *x,float *out){
 for(unsigned i=0;i<48;i++)hist[31+i]=x[i];
 for(unsigned i=0;i<48;i++){
  out[2*i]=phase32(hist+i,1);
  out[2*i+1]=hist[16+i];
 }
 for(unsigned i=0;i<31;i++)hist[i]=hist[48+i];
}
