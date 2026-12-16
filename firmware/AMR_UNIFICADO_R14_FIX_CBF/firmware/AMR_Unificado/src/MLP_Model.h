#pragma once
#include <stdint.h>
#include <math.h>
namespace MLP {
static constexpr float mean[3]={3.414871594e-01f,3.016212770e-01f,3.996809045e-01f};
static constexpr float scale[3]={1.214459347e-01f,8.227390799e-02f,7.000100516e-02f};
static constexpr float w1[3][8]={{-2.987396445e-01f,6.672565746e-01f,1.139693247e+00f,5.878605236e-01f,-1.138085952e+00f,-1.772259686e-01f,7.775442829e-02f,7.917816006e-01f},{-2.024715846e+00f,1.201392581e+00f,-1.184934040e+00f,1.257169634e+00f,1.459958904e+00f,3.738158933e-01f,-1.222670946e+00f,-6.831440455e-02f},{1.668035291e+00f,-3.272146110e-01f,-8.796779208e-01f,-1.419869866e+00f,5.159347545e-01f,-1.609217206e+00f,-8.081653688e-01f,-6.840089977e-01f}};
static constexpr float bias1[8]={1.206621146e-01f,3.146491063e-01f,-2.135789559e-01f,1.046464458e-01f,-2.818543019e-01f,-1.555201474e-01f,9.466192939e-02f,-8.285877750e-01f};
static constexpr float w2[8][4]={{-1.535352833e+00f,1.407434804e+00f,1.360454619e+00f,-1.213945620e-01f},{5.394664672e-01f,-1.324193091e+00f,-5.092906195e-01f,6.265582977e-01f},{-1.679612130e+00f,1.180572104e+00f,-2.047999933e+00f,1.927882020e+00f},{2.008490021e+00f,-1.789103855e+00f,-2.329512478e+00f,1.761936801e+00f},{1.264205753e+00f,-1.830338028e+00f,2.066169537e+00f,-8.284133465e-01f},{6.762304538e-01f,-1.227353437e-01f,-7.527748335e-01f,2.108749175e+00f},{-1.310551626e+00f,5.252988537e-01f,-1.058193241e+00f,-5.314395113e-02f},{-1.065365791e+00f,-3.966578993e-01f,-3.843185308e-01f,1.628499995e+00f}};
static constexpr float bias2[4]={-1.997142622e-01f,3.004949465e-01f,-4.488851502e-01f,1.824169614e-02f};
static constexpr unsigned PARAM_BYTES=sizeof(w1)+sizeof(w2)+sizeof(bias1)+sizeof(bias2);
static constexpr unsigned SCALER_BYTES=sizeof(mean)+sizeof(scale);
struct Result { int cls; float prob[4]; };
inline bool valid(uint16_t R,uint16_t G,uint16_t B,uint16_t C){return C>=60 && C<16128 && R<21504 && G<21504 && B<21504 && (uint32_t(R)+G+B)>0;}
inline Result infer(uint16_t R,uint16_t G,uint16_t B,uint16_t C){
 Result r={-1,{0,0,0,0}};
 if(!valid(R,G,B,C)) return r;
 float t=float(uint32_t(R)+G+B); float x[3]={R/t,B/t,float(G)/C};
 for(int i=0;i<3;i++) x[i]=(x[i]-mean[i])/scale[i];
 float h[8]; for(int j=0;j<8;j++){float z=bias1[j];for(int i=0;i<3;i++)z+=x[i]*w1[i][j];h[j]=tanhf(z);}
 float z[4]; int k=0; for(int j=0;j<4;j++){z[j]=bias2[j];for(int i=0;i<8;i++)z[j]+=h[i]*w2[i][j];if(z[j]>z[k])k=j;}
 float sum=0;for(int j=0;j<4;j++){r.prob[j]=expf(z[j]-z[k]);sum+=r.prob[j];}for(int j=0;j<4;j++)r.prob[j]/=sum;r.cls=k;return r;
}
inline const char* label(int i){static const char* names[]={"E1","E2","E3","E4"};return i>=0&&i<4?names[i]:"INVALID";}
}
