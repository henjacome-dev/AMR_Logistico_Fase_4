#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace NodeTracker;
using LineFollower::Sample;
static Sample x{5,true,true,500,0,true,true,500,500};
static Output tick(State& s,uint8_t base,uint32_t ms,uint8_t bits,bool fresh=true){x.bits=bits;if(fresh)++x.irSeq;return step(s,x,base,ms);}
int main(){
 static_assert(ENTRY_101_MS==120&&EXIT_101_MS==120,"HF1 budgets");
 static_assert(EXP_CONFIRM_MS==60&&EXP_CONFIRM_SAMPLES==4&&MIN_EXIT_MS==150&&EXP_EXIT_MS==200&&EXIT_TIMEOUT_MS==1500,"unchanged confirmation and timeout");
 for(uint8_t b:{25,40,50})for(bool exp:{false,true}){
  if(exp&&b==25)continue;
  const uint8_t target=exp?(b==50?40:35):b;
  // Exact exit boundary, duplicate samples cannot extend it.
  auto s=initial(3,true,exp);auto o=tick(s,b,10,5);assert(o.outcome==APPLY&&o.command.left==target&&o.command.right==target&&s.count==0);
  assert(tick(s,b,129,5,false).outcome==APPLY);assert(tick(s,b,130,5,false).outcome==AMBIGUOUS);
  // Exact entry boundary near nominal arrival, no direct counting.
  const uint32_t t=segmentMs(b);
  s=initial(3,true,exp);s.exiting=false;s.phase=FOLLOW;tick(s,b,t-10,2);
  o=tick(s,b,t,5);assert(o.outcome==APPLY&&o.command.left==target&&s.count==0&&s.entryPending);
  assert(tick(s,b,t+119,5,false).outcome==APPLY);assert(tick(s,b,t+120,5,false).outcome==AMBIGUOUS&&s.count==0);
  // Valid transition after old limit, before new limit, confirms only with 111.
  s=initial(3,true,exp);s.exiting=false;s.phase=FOLLOW;tick(s,b,t-10,2);tick(s,b,t,5);assert(tick(s,b,t+90,5).outcome==APPLY);
  assert(!tick(s,b,t+100,7).counted);assert(tick(s,b,t+120,7).counted==!exp);
  if(exp){assert(!tick(s,b,t+140,7).counted);assert(tick(s,b,t+160,7).counted);}
  assert(s.count==1&&s.entryConfirmed==1);
  // Cumulative exposure remains bounded across valid samples.
  s=initial(3,true,exp);s.exiting=false;s.phase=FOLLOW;tick(s,b,t-10,2);tick(s,b,t,5);tick(s,b,t+70,2);tick(s,b,t+80,5);assert(tick(s,b,t+129,5).outcome==APPLY);assert(tick(s,b,t+130,5).outcome==AMBIGUOUS);
  s=initial(3,true,exp);tick(s,b,10,5);tick(s,b,80,7);tick(s,b,90,5);assert(tick(s,b,139,5).outcome==APPLY);assert(tick(s,b,140,5).outcome==AMBIGUOUS);
  // Unjustified 101 and recovery are still fail closed.
  s=initial(3,false,exp);tick(s,b,10,2);assert(tick(s,b,20,5).outcome==PAUSE);assert(tick(s,b,40,5).outcome==AMBIGUOUS);
  s=initial(3,false,exp);s.phase=SEARCH;s.lostAt=10;s.searchAt=10;assert(tick(s,b,20,5).outcome==RECOVERY_UNCERTAIN);
 }
 std::cout<<"PASS HF1: both 120ms boundaries, all 5 profile/mode combinations, duplicates, accumulated exposure, no direct count, valid 111 after 90ms, unchanged fail-closed and experimental confirmation.\n";
}
