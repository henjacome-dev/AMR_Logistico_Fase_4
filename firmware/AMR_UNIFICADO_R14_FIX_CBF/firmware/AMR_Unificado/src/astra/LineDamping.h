// Unidad privada astra / LineDamping.h
#pragma once
// dependencia global: stdint.h
#include "LineFollower.h"

// RC25. Datos I,C,D en bits 0,1,2. Solo seguimiento regular hacia delante.
// No hay parametros NVS nuevos. No escribe en el puente de motores.
namespace LineDamping {
using LineFollower::Command;
struct Stats {
  uint32_t samples=0, centered=0, edge=0, reversals=0, variationRaw=0, variationOut=0;
};
struct Memory {
  uint32_t seq=0, time=0, sideAt=0, began=0;
  int8_t side=0, lastSide=0, rawDiff=0, outDiff=0;
  bool valid=false, returning=false;
  uint8_t gain=0, bits=0;
};
inline unsigned mag(int x){return unsigned(x<0?-x:x);}
inline uint8_t blend(uint8_t neutral,uint8_t demand,unsigned pct){
  // Combinacion convexa entre dos consignas ya validadas del mismo perfil.
  return uint8_t((unsigned(neutral)*(100-pct)+unsigned(demand)*pct+50)/100);
}
inline Command update(Memory& s, Stats& totals, uint8_t bits, uint32_t seq, uint32_t ms,
                      Command neutral, Command raw, bool enabled){
  if(raw.decision!=LineFollower::TRACK||neutral.decision!=LineFollower::TRACK||
     !(bits==1||bits==2||bits==3||bits==4||bits==6)){
    s=Memory{}; return raw;
  }
  if(s.valid && ms-s.time>100u)s=Memory{};
  const bool fresh=!s.valid||seq!=s.seq;
  const int8_t side=(bits==1||bits==3)?-1:(bits==4||bits==6)?1:0;
  const bool edge=bits==1||bits==4;
  if(fresh){
    ++totals.samples;
    if(side==0)++totals.centered;
    if(edge)++totals.edge;
    const bool flipped=side&&s.lastSide&&side!=s.lastSide;
    if(flipped&&ms-s.sideAt<=250u)++totals.reversals;
    if(!s.valid||side!=s.side){
      s.returning=flipped&&ms-s.sideAt<=100u;
      s.began=ms;
    }
    if(side){s.lastSide=side;s.sideAt=ms;}
    s.side=side;s.bits=bits;
    // Centro inmediato, sin inercia del filtro. Sensor extremo: autoridad
    // completa. Doble deteccion: atenuar el primer impulso, recuperar si persiste.
    const uint32_t age=ms-s.began;
    s.gain=(!side||edge)?100:(age>=140?100:age>=70?75:age>=30?55:s.returning?20:35);
  }
  // Recalcular incluso con IR repetido si Mamdani ha bajado la velocidad.
  // El tiempo, el recuento y la ganancia solo avanzan con una muestra IR nueva.
  Command out=raw;
  if(enabled && side && !edge && s.bits==bits){
    out.left=blend(neutral.left,raw.left,s.gain);
    out.right=blend(neutral.right,raw.right,s.gain);
  }
  if(fresh){
    const int a=int(raw.right)-raw.left, b=int(out.right)-out.left;
    if(s.valid){totals.variationRaw+=mag(a-s.rawDiff);totals.variationOut+=mag(b-s.outDiff);}
    s.rawDiff=int8_t(a);s.outDiff=int8_t(b);
    s.seq=seq;s.time=ms;s.valid=true;
  }
  return out;
}
}
