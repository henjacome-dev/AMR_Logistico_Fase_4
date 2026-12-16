// Unidad privada astra / GroundKinematics.h
#pragma once
// dependencia global: cmath
namespace GroundKinematics {
// Fit from 13 rectilinear runs on 45 cm grid, nominal 0.90 m between C2 and A2.
// This is a center-speed estimate, not independent wheel calibration.
constexpr float SLOPE=0.006132249963f, OFFSET=-0.072750013287f;
constexpr float MIN_PWM=30.0f, MAX_PWM=40.0f;
constexpr float VMIN=SLOPE*MIN_PWM+OFFSET, VMAX=SLOPE*MAX_PWM+OFFSET;
inline bool speed(float pwm,float& v){v=0; if(!std::isfinite(pwm))return false; if(pwm==0)return true; if(pwm<MIN_PWM||pwm>MAX_PWM)return false;v=SLOPE*pwm+OFFSET;return true;}
inline bool inverse(float v,float& pwm){pwm=0;if(!std::isfinite(v))return false;if(v==0)return true;if(v<VMIN-1e-6f||v>VMAX+1e-6f)return false;pwm=(v-OFFSET)/SLOPE;if(pwm<MIN_PWM)pwm=MIN_PWM;if(pwm>MAX_PWM)pwm=MAX_PWM;return true;}
}
