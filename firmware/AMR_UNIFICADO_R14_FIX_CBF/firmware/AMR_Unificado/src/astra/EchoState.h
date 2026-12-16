// Unidad privada astra / EchoState.h
#pragma once
// dependencia global: stdint.h
namespace EchoState {
enum Status:uint8_t { UNKNOWN=0, VALID, NO_ECHO, FAULT, STALE };
constexpr uint32_t TIMEOUT_US=45000;
inline uint32_t mm(uint32_t pulse){return (pulse*343UL+1000)/2000;}
inline Status classify(uint32_t pulse,bool captured,bool sawRise,bool pinHigh){
 if(pinHigh)return FAULT;
 if(!captured)return sawRise?FAULT:NO_ECHO;
 if(!sawRise||pulse>TIMEOUT_US||mm(pulse)<20)return FAULT;
 return mm(pulse)>4000?NO_ECHO:VALID;
}
inline Status freshStatus(Status s,uint32_t count,uint32_t age,bool available,uint32_t limit=350){return !available||!count||age>limit?STALE:s;}
inline const char* label(Status s){switch(s){case VALID:return "VALID";case NO_ECHO:return "NO_ECHO";case FAULT:return "FAULT";case STALE:return "STALE";default:return "UNKNOWN";}}
// Internal controller value only. A close reading cannot be cleared by silence.
inline void openChannel(Status s,uint16_t lastValid,bool& fresh,uint16_t& distance){if(s==NO_ECHO&&lastValid){fresh=true;distance=lastValid;}}
}
