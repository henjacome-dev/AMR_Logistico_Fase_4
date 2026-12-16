// Unidad privada astra / AdtTiming.h
#pragma once
// dependencia global: stdint.h

// Subida ADT a 50/50. Solo en misiones Mamdani de 90 grados.
// En el diagnostico ideal el primer ciclo inicia boost a 10 ms y los
// seis incrementos de PWM se aplican a 30, 50, 70, 90, 110 y 130 ms.
// Fijar hitos evita acumular el retraso de cada ciclo. No se alarga TURN.
namespace AdtTiming {
struct Rise {
  uint8_t steps=0;
  uint32_t previous=0;
  bool due(uint32_t elapsed){
    if(steps>=6||elapsed<30u+20u*steps||(steps&&elapsed-previous<10u))return false;
    previous=elapsed;++steps;return true; // nunca dos incrementos en una llamada
  }
};
struct Departure {
  uint8_t seen=0,initial=255;
  static uint8_t side(uint8_t b){
    return (b==1||b==3)?1:(b==4||b==6)?2:0;
  }
  bool sample(uint8_t bits, bool driven){
    if(initial==255)initial=bits;
    // Evidence only: an opposite lateral pattern or an inter-line crossing.
    // Neither confirms heading; ACQUIRE remains responsible for alignment.
    const bool opposite=side(initial)!=0&&side(bits)!=0&&side(initial)!=side(bits);
    const bool crossing=bits==5&&initial!=5;
    if(!driven||!(bits==0||bits==1||bits==4||opposite||crossing)){seen=0;return false;}
    if(seen<2)++seen;
    return seen>=2;
  }
};
}
