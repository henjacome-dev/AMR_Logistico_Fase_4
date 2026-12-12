#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
LineFollower::Sample sample{2,true,true,500,1};
LineFollower::Sample reader(){return sample;}
uint16_t counts(uint8_t p){return (p*1023+50)/100;}
uint32_t seq=1;
void feed(uint8_t b,int ms,uint32_t id,bool fresh=true,bool lease=true){sample.bits=b;for(int t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(lease&&t%100==0)heartbeat(id);checkLocked(clockUs);}}
bool go(uint32_t id,uint8_t goal=3,bool atNode=false,uint8_t base=50,uint32_t ms=15000){return startLoc(id,counts(base),counts(base),true,false,true,51,20,true,200,ms,false,reader,base,goal,atNode);}
void reset(uint8_t b=2){stop(MANUAL);sample={b,true,true,500,++seq};}
int main(){assert(init());
 for(uint8_t base:{25,40,50}){
  reset();assert(go(1,3,false,base));feed(2,400,1);sample.irSeq=++seq;feed(7,20,1,false); // change simulated sample once below
  feed(7,100,1,false); // duplicate sample cannot confirm a new node
  assert(nodes.count==0);feed(7,40,1);assert(nodes.count==1&&nodes.phase==NodeTracker::EXIT);
  feed(7,300,1);assert(nodes.count==1&&active.load());
  feed(2,20,1);feed(7,60,1);assert(nodes.count==1&&nodes.phase==NodeTracker::EXIT); // brief center not enough
  feed(2,100,1);assert(nodes.phase==NodeTracker::FOLLOW);feed(7,40,1);assert(nodes.count==2);
  feed(7,200,1);feed(2,100,1);assert(nodes.phase==NodeTracker::FOLLOW);feed(7,40,1);assert(nodes.count==3&&st.result==LINE_JUNCTION&&!pins[STBY]);
  unsigned events=0;for(unsigned i=0;i<traceNext;i++)if(trace[i%TRACE_CAP].event==30)++events;assert(events==3);
  reset(7);assert(!go(2,3,false,base));assert(go(2,2,true,base));feed(7,200,2);assert(nodes.count==0&&nodes.phase==NodeTracker::EXIT);feed(2,100,2);assert(nodes.phase==NodeTracker::FOLLOW);feed(7,40,2);assert(nodes.count==1);feed(7,160,2);feed(2,100,2);feed(7,40,2);assert(nodes.count==2&&st.result==LINE_JUNCTION);
  reset(7);assert(go(3,2,true,base));feed(7,1600,3);assert(st.result==LINE_EXIT_TIMEOUT&&nodes.count==0&&!pins[STBY]);
  reset(7);assert(go(4,2,true,base));feed(5,40,4);assert(st.result==LINE_AMBIGUOUS&&!pins[STBY]);
  reset(7);assert(go(5,2,true,base));feed(0,40,5);assert(st.result==LINE_LOST&&!pins[STBY]);
  reset(7);assert(go(6,2,true,base));sample.frontMm=200;feed(7,40,6);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
  reset(7);assert(go(7,2,true,base));sample.irFresh=false;feed(7,40,7);assert(st.result==LINE_STALE&&!pins[STBY]);
  reset(7);assert(go(8,2,true,base));feed(7,500,8,true,false);assert(st.result==LEASE_LOST&&!pins[STBY]);
  reset(7);assert(go(9,2,true,base));stop(MANUAL);assert(st.result==MANUAL&&!pins[STBY]);
  reset(7);assert(go(10,2,true,base));stop(OTA_STOP);assert(st.result==OTA_STOP&&!pins[STBY]);
  reset(7);assert(go(11,2,true,base,1000));feed(7,1000,11);assert(st.result==COMPLETE&&!pins[STBY]&&nodes.count==0);
 }
 reset();assert(!go(12,0));assert(!go(12,4));assert(!go(12,2,false,50,15001));assert(!go(12,2,true));
 assert(go(13,2,false));feed(2,100,13);feed(7,20,13);assert(nodes.count==0);feed(5,20,13);assert(nodes.count==0);feed(7,20,13);assert(nodes.count==0);feed(7,20,13);assert(nodes.count==1);stop(MANUAL);
 std::cout<<"PASS V170: three profiles, fresh 111 confirmation, 3-node route, no duplicate count, initial 111 excluded, rearm, trace, exit timeout, lost/ambiguous, obstacle/stale, lease/STOP/OTA/deadline, bounds.\n";
}
