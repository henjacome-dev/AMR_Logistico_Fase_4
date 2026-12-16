// Unidad privada astra / ObstacleV2.h
#pragma once
// dependencia global: stdint.h
namespace ObstacleV2 {
// Reverse timeout is an emergency watchdog; confirmed node detection ends nominal return.
constexpr uint32_t EVAL_MS=5000, REVERSE_MAX_MS=15000, SETTLE_MAX_MS=500;
// Evaluation only: +10% tolerance after a stop; braking remains unchanged.
inline uint16_t releaseLimit(uint16_t threshold){return uint16_t(uint32_t(threshold)*110u/100u);}
enum Verdict:uint8_t { PENDING, PERSISTENT, CLEARED, INCONCLUSIVE };
struct Evaluation {
 uint32_t began=0,lastSeq=0; uint8_t nearRun=0,clearRun=0; bool seen=false;
 void begin(uint32_t ms){began=ms;lastSeq=0;nearRun=clearRun=0;seen=false;}
 Verdict step(uint32_t ms,uint32_t seq,bool valid,uint16_t raw,uint16_t threshold){
  if(!seen||seq!=lastSeq){seen=true;lastSeq=seq;
   if(valid&&raw>=20&&raw<=releaseLimit(threshold)){if(nearRun<255)++nearRun;clearRun=0;}
   else if(valid&&raw>releaseLimit(threshold)){if(clearRun<255)++clearRun;nearRun=0;}
   else{nearRun=clearRun=0;}
  }
  if(ms-began<EVAL_MS)return PENDING;
  if(!valid)return INCONCLUSIVE;
  if(nearRun>=5&&raw<=releaseLimit(threshold))return PERSISTENT;
  if(clearRun>=5&&raw>releaseLimit(threshold))return CLEARED;
  return INCONCLUSIVE;
 }
};
// Values used only inside control, not measurements published to CSV or dashboard.
inline bool openClear(bool noEcho,uint16_t last,uint16_t limit){return noEcho&&last>limit;}
inline uint8_t quantize(float v){return v<=12.6548115f?1:v<=15.7209365f?2:3;}
inline uint8_t select(uint8_t previous,uint8_t requested,uint8_t cap,float mm,uint8_t alpha10){
 if(requested>cap)requested=cap;
 if(!previous||requested<=previous)return requested;
 // Asymmetric hysteresis: 40 physical mm only on upward transitions.
 if(previous<2&&mm<325.0f*alpha10/10.0f+40.0f)return previous;
 if(requested==3&&mm<625.0f*alpha10/10.0f+40.0f)return previous<2?2:previous;
 return requested;
}
}
