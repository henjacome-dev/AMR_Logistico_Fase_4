// Unidad privada astra / LineFollower.h
#pragma once
// dependencia global: stdint.h
#include "EchoState.h"
namespace LineFollower {
// Bit 0=I, 1=C, 2=D. HIGH=negro.
constexpr uint16_t PERIOD_MS=20, SLOW_PERIOD_MS=10, IR_MAX_AGE_MS=100, FRONT_MAX_AGE_MS=350, FRONT_STOP_MM=200;
constexpr uint8_t BAD_LIMIT=2, SLOW_BASE=25, MIN_LEFT=25, MIN_RIGHT=20;
constexpr uint16_t SLOW_RAMP_STEP=102, SLOW_RAMP_MS=10; // cuentas LEDC, ~10 pp
inline uint16_t periodMs(uint8_t base){return base==SLOW_BASE?SLOW_PERIOD_MS:PERIOD_MS;}
struct Sample { uint8_t bits; bool irFresh, frontFresh; uint16_t frontMm; uint32_t irSeq; bool leftFresh,rightFresh; uint16_t leftMm,rightMm; uint32_t irAgeMs,frontAgeMs,leftAgeMs,rightAgeMs; EchoState::Status frontEcho,leftEcho,rightEcho; uint16_t frontLastMm,leftLastMm,rightLastMm; uint32_t frontSeq; uint16_t frontMedianMm; uint16_t frontCbfMm; };
inline Sample openSpace(Sample x){
 EchoState::openChannel(x.frontEcho,x.frontLastMm,x.frontFresh,x.frontMm);
 EchoState::openChannel(x.leftEcho,x.leftLastMm,x.leftFresh,x.leftMm);
 EchoState::openChannel(x.rightEcho,x.rightLastMm,x.rightFresh,x.rightMm);
 return x;
}
using Reader=Sample(*)();
enum Decision : uint8_t { TRACK, LOST, AMBIGUOUS, JUNCTION, STALE, OBSTACLE };
struct Command { Decision decision; uint8_t left,right; };
inline bool validBase(uint8_t b){return b==SLOW_BASE||b==40||b==50;}
inline Command patternCommand(uint8_t bits,uint8_t base){
  if(!validBase(base))return {STALE,0,0};
  int delta=0;
  switch(bits){
    case 0:return {LOST,0,0};
    case 1:delta=-10;break; // 100 izquierda fuerte
    case 2:break; // 010 recto
    case 3:delta=-5;break; // 110 izquierda suave
    case 4:delta=10;break; // 001 derecha fuerte
    case 5:return {AMBIGUOUS,0,0}; // 101 indeterminado
    case 6:delta=5;break; // 011 derecha suave
    case 7:return {JUNCTION,0,0};
    default:return {STALE,0,0};
  }
  // Slow: conservar pisos individuales y diferencias de 10/15 pp.
  if(base==SLOW_BASE){
    switch(bits){
      case 1:return {TRACK,25,40};
      case 3:return {TRACK,25,35};
      case 4:return {TRACK,35,20};
      case 6:return {TRACK,30,20};
      default:return {TRACK,25,25};
    }
  }
  return {TRACK,uint8_t(base+delta),uint8_t(base-delta)};
}
inline Command decide(Sample s,uint8_t base,bool irOnly=false){
  if(!s.irFresh||(!irOnly&&!s.frontFresh)||!validBase(base))return {STALE,0,0};
  if(!irOnly&&s.frontMm<=FRONT_STOP_MM)return {OBSTACLE,0,0};
  return patternCommand(s.bits,base);
}
inline bool canStart(Sample s,uint8_t base){return s.bits==2&&decide(s,base).decision==TRACK;}
inline const char* actionLabel(uint8_t bits){
  switch(bits){
    case 0:return "Linea perdida - parada";
    case 1:return "Izquierda fuerte";
    case 2:return "Avance recto";
    case 3:return "Izquierda suave";
    case 4:return "Derecha fuerte";
    case 5:return "Indeterminado - parada";
    case 6:return "Derecha suave";
    case 7:return "Posible interseccion - segun objetivo";
    default:return "Sin lectura IR valida";
  }
}
inline const char* safetyLabel(Sample s){
  if(!s.irFresh)return "PARADA: IR no valido";
  if(!s.frontFresh)return "PARADA: frontal no valido";
  if(s.frontMm<=FRONT_STOP_MM)return "PARADA: obstaculo frontal";
  return "Frontal e IR validos";
}
} // namespace LineFollower
