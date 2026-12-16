// Unidad privada astra / FreeMotionProfiles.h
#pragma once
// dependencia global: cmath
#include "GroundKinematics.h"
#include "MotorModel.h"
namespace FreeMotionProfiles {
// Independent feedforward trim for future B06 free forward motion only.
// Provisional endpoint geometry, constant curvature + local proportional wheel response.
// Never use for line tracking, reverse, or intentional turns. No measured RPM.
// I=left/channel B; D=right/channel A. Right drift => reduce I, increase D.
constexpr float TRIM_LOW=0.0f; // inconsistent signed observations; neutral
constexpr float TRIM_MED=0.777160983f;
constexpr float TRIM_HIGH=1.075304725f;
constexpr float MAX_TRIM=1.1f; // bound on magnitude of initial correction (percentage points)
constexpr float MIN_WHEEL_PWM=25.0f, MAX_WHEEL_PWM=42.0f; // separate experimental bounds
struct Command { float nominalPct, trimPct, pwmI, pwmD; uint16_t a,b; bool reverseA,reverseB; };
// true means a valid command, including zero stop. false leaves zeroed output.
inline bool byPwm(float p,Command& c){
  c=Command{}; if(!std::isfinite(p))return false; if(p==0)return true;
  if(p<30.0f||p>40.0f)return false;
  const float d=p<=35.0f?TRIM_LOW+(p-30.0f)/5.0f*(TRIM_MED-TRIM_LOW):TRIM_MED+(p-35.0f)/5.0f*(TRIM_HIGH-TRIM_MED);
  const float i=p-d, r=p+d;
  if(std::fabs(d)>MAX_TRIM||i<MIN_WHEEL_PWM||r<MIN_WHEEL_PWM||i>MAX_WHEEL_PWM||r>MAX_WHEEL_PWM)return false;
  c={p,d,i,r,MotorModel::counts(r),MotorModel::counts(i),true,false};
  return true;
}
// v is nominal equivalent reference from guided calibration, NOT measured free speed.
// No extrapolation. No control of actual angular velocity; not a general v/omega solver.
inline bool byNominalSpeed(float v,Command& c){
  c=Command{}; float p=0; if(!GroundKinematics::inverse(v,p))return false;
  return byPwm(p,c);
}
}
