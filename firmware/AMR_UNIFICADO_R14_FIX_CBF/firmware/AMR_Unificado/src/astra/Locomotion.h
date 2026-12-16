// Unidad privada astra / Locomotion.h
#pragma once
#include "MotorModel.h"
namespace Locomotion {
struct Command {float rpmI,rpmD,pwmI,pwmD,scale,v,w;};
enum Result {OK,INVALID,BELOW_MIN,STOP};
// Contrato: A = derecha, avance IN2 alto; B = izquierda, avance IN1 alto.
// Los comandos cinemáticos siempre se expresan en coordenadas físicas I/D.
struct ElectricalCommand {uint16_t a,b;bool reverseA,reverseB;};
inline ElectricalCommand electrical(const Command &c){
  return {MotorModel::counts(c.pwmD),MotorModel::counts(c.pwmI),c.rpmD>=0.0f,c.rpmI<0.0f};
}
inline Result solve(float v,float w,Command &c){
  c=Command{};if(!std::isfinite(v)||!std::isfinite(w)||std::fabs(v)>0.4f||std::fabs(w)>5.0f)return INVALID;
  const float k=60.0f/(MotorModel::PI_VALUE*MotorModel::D);
  c.rpmI=k*(v-w*MotorModel::L/2);c.rpmD=k*(v+w*MotorModel::L/2);
  float peak=std::fmax(std::fabs(c.rpmI),std::fabs(c.rpmD));
  if(peak<0.001f)return STOP;
  c.scale=peak>MotorModel::MAX_RPM?MotorModel::MAX_RPM/peak:1.0f;
  c.rpmI*=c.scale;c.rpmD*=c.scale;
  if(!MotorModel::inverse(c.rpmI,false,c.pwmI)||!MotorModel::inverse(c.rpmD,true,c.pwmD))return BELOW_MIN;
  c.v=v*c.scale;c.w=w*c.scale;return OK;
}
}
