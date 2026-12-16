// Unidad privada astra / RuntimeOpt.h
#pragma once
// dependencia global: stdint.h
// dependencia global: stddef.h
// dependencia global: string.h
// dependencia global: atomic
#include "LineFollower.h"
namespace RuntimeOpt {
enum Mode : uint8_t { IDLE, PREPARING, NAVIGATION, MANUAL, MAINTENANCE, ROS, OTA, RESTART };
inline Mode mode(bool ota,bool restart,bool ros,bool moving,bool line,bool preparing,bool calibration) {
 return ota?OTA:restart?RESTART:ros?ROS:moving?(line?NAVIGATION:MANUAL):preparing?PREPARING:calibration?MAINTENANCE:IDLE;
}
inline const char* label(Mode m) { const char* const names[]={"idle","preparing","navigation","manual","maintenance","ros","ota","restart"}; return names[m]; }
inline bool maintenanceAllowed(Mode m) { return m==IDLE||m==MAINTENANCE; }
struct SensorInputs {uint8_t ir;uint32_t irMs,irCount,frontMs,frontCount;uint16_t frontMm;bool frontValid;};
inline LineFollower::Sample lineSample(const SensorInputs& s,uint32_t now,bool available,bool polarityOK){
 return {uint8_t(s.ir&7),s.irCount!=0&&uint32_t(now-s.irMs)<=LineFollower::IR_MAX_AGE_MS&&available&&polarityOK,s.frontValid&&s.frontCount!=0&&uint32_t(now-s.frontMs)<=LineFollower::FRONT_MAX_AGE_MS&&available,s.frontMm,s.irCount};
}
struct Timing { uint32_t count=0,maxUs=0,lastUs=0; void observe(uint32_t us){lastUs=us;if(us>maxUs)maxUs=us;++count;} };
// One writer (HTTP task), readers in the app loop; no cross-task plain data races.
struct AtomicTiming {std::atomic<uint32_t> count{0},maxUs{0},lastUs{0};void observe(uint32_t us){lastUs.store(us);uint32_t prev=maxUs.load();while(us>prev&&!maxUs.compare_exchange_weak(prev,us)){}++count;}};
// Bounded timings, all arithmetic wraps safely for intervals < 2^32 us.
struct StartDiag { uint32_t prepares=0,prepared=0,commits=0,started=0,firstHb=0,rejected=0,sendFailed=0,disconnected=0,expired=0; uint32_t preparedAt=0,startedAt=0,prepareToCommit=0,startToHb=0; uint8_t reason=0; };
// Two-pass streaming: compute Content-Length, then emit bounded chunks.
constexpr size_t CSV_BLOCK=1024,CSV_ROW=256;
template<class Format> bool csvLength(const char* header,unsigned count,Format format,size_t& total){
  char row[CSV_ROW];total=strlen(header);if(total>CSV_BLOCK)return false;
  for(unsigned i=0;i<count;++i){const int n=format(i,row,sizeof(row));if(n<0||size_t(n)>=sizeof(row))return false;total+=size_t(n);}return true;
}
template<class Format,class Sink> bool csvWrite(const char* header,unsigned count,Format format,Sink sink){
  char block[CSV_BLOCK],row[CSV_ROW];size_t used=strlen(header);if(used>sizeof(block))return false;memcpy(block,header,used);
  for(unsigned i=0;i<count;++i){const int n=format(i,row,sizeof(row));if(n<0||size_t(n)>=sizeof(row))return false;
    if(used+size_t(n)>sizeof(block)){if(!sink(block,used))return false;used=0;}memcpy(block+used,row,size_t(n));used+=size_t(n);}
  return !used||sink(block,used);
}
}
