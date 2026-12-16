// Unidad privada astra / MotorModel.h
#pragma once
// dependencia global: cmath
// dependencia global: cstdint
namespace MotorModel {
constexpr float D=0.065f, L=0.140f, PI_VALUE=3.14159265358979323846f;
constexpr float MAX_RPM=96.0f, MAX_PWM=60.0f;
// I = canal B; D = canal A. Datos sin carga, sentido de avance pendiente de recalibrar.
constexpr float PWM_I[]={35,40,45,50,55,60};
constexpr float RPM_I[]={52,56,68,76,84,96};
constexpr float PWM_D[]={25,30,35,40,45,50,55,60};
constexpr float RPM_D[]={32,40,52,56,68,76,88,96};
// Modelo provisional de magnitud sin carga; no validado en ambos sentidos. Magnitud cero = sin orden de marcha.
inline bool inverse(float rpm,bool right,float &pct){
  pct=0; if(!std::isfinite(rpm))return false;
  const float n=std::fabs(rpm); if(n<0.001f)return true;
  const float *x=right?RPM_D:RPM_I,*y=right?PWM_D:PWM_I;
  const unsigned count=right?sizeof(RPM_D)/sizeof(RPM_D[0]):sizeof(RPM_I)/sizeof(RPM_I[0]);
  if(n<x[0]-0.001f||n>MAX_RPM+0.001f)return false;
  if(n<=x[0]){pct=y[0];return true;}
  if(n>=MAX_RPM){pct=MAX_PWM;return true;}
  unsigned i=0;while(i+1<count-1&&n>x[i+1])++i;
  pct=y[i]+(n-x[i])*(y[i+1]-y[i])/(x[i+1]-x[i]);return true;
}
inline uint16_t counts(float pct){return static_cast<uint16_t>(std::lround(pct*1023.0f/100.0f));}
}
