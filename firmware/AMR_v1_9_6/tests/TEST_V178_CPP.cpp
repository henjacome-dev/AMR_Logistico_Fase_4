#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
LineFollower::Sample sample{2,true,true,500,1,true,true,500,500};
LineFollower::Sample reader(){return sample;}
uint32_t seq=1;
uint16_t counts(uint8_t p){return (p*1023+50)/100;}
void feed(uint8_t bits,int ms,bool fresh=true,bool lease=true){sample.bits=bits;for(int t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(lease&&t%100==0)heartbeat(1);checkLocked(clockUs);}}
bool go(uint8_t base,bool exp=false,bool origin=true){stop(MANUAL);sample={uint8_t(origin?7:2),true,true,500,++seq,true,true,500,500};return startLoc(1,counts(base),counts(base),true,false,true,51,20,true,200,15000,false,reader,base,3,origin,false,exp);}
void approach(uint8_t base,bool exp=false){assert(go(base,exp));feed(7,200);feed(2,base==50?1700:2300);assert(!nodes.exiting&&nodes.count==0);}
int main(){assert(init());assert(!go(25,true));
 for(uint8_t base:{40,50}){
  // Normal: temporal gate, fresh 101, two 111; never count 101 itself.
  approach(base);feed(5,20);assert(nodes.phase==NodeTracker::NODE_CANDIDATE&&nodes.count==0&&nodes.entryCandidates==1&&pins[STBY]);feed(7,40);assert(nodes.count==1&&nodes.entryConfirmed==1&&nodes.exiting);
  // Persistent 101, including duplicate sequence, must stop after <=120ms + evaluation cadence.
  approach(base);feed(5,20);feed(5,140,false);assert(st.result==LINE_AMBIGUOUS&&!pins[STBY]&&nodes.entryRejected==1&&nodes.count==0);
  // Valid line rejects candidate; repeated appearances consume cumulative budget.
  approach(base);feed(5,20);feed(2,20);assert(nodes.entryRejected==1&&nodes.count==0);feed(5,20);feed(2,20);feed(5,140);assert(st.result==LINE_AMBIGUOUS&&!pins[STBY]&&nodes.count==0);
  // Too early, unknown origin without preceding 111 -> original fail-closed.
  assert(go(base));feed(7,200);feed(2,250);feed(5,20);assert(!pins[STBY]);feed(5,40);assert(st.result==LINE_AMBIGUOUS);
  assert(go(base,false,false));feed(2,1000);feed(5,40);assert(st.result==LINE_AMBIGUOUS);
  // Prior fresh 111 permits candidate even with unknown virtual origin; no count until fresh confirmations.
  assert(go(base,false,false));feed(2,300);feed(7,20);assert(nodes.count==0);feed(5,20);assert(nodes.entryPending);feed(7,40);assert(nodes.count==1);
  // Candidate -> 000: no blind directional search. Candidate -> valid: no node.
  approach(base);feed(5,20);feed(0,40);assert(st.result==LINE_LOST&&!pins[STBY]);
  approach(base);feed(5,20);feed(2,100);assert(nodes.count==0&&!nodes.entryPending&&nodes.entryRejected==1);
  // Safety precedence.
  approach(base);feed(5,20);sample.frontMm=200;feed(5,20);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
  approach(base);feed(5,20);sample.irFresh=false;feed(5,20);assert(st.result==LINE_STALE&&!pins[STBY]);
  approach(base);feed(5,20);clockUs+=500000;checkLocked(clockUs);assert(st.result==LEASE_LOST&&!pins[STBY]);
  approach(base);feed(5,20);stop(MANUAL);assert(!pins[STBY]);
  // Experimental: preserve normal tracking, reduce only in candidate/confirmed crossing, >=4 fresh and >=60 ms.
  const uint8_t reduced=base==50?40:35;
  approach(base,true);assert(st.targetA==counts(base));feed(5,20);assert(st.targetA==counts(reduced)&&st.targetB==counts(reduced));feed(7,20);assert(nodes.count==0);feed(7,40,false);assert(nodes.count==0);feed(7,60);assert(nodes.count==1&&nodes.entryConfirmed==1&&st.targetA==counts(reduced));
  feed(3,180);assert(nodes.exiting&&st.targetA==counts(reduced+5)&&st.targetB==counts(reduced-5));feed(6,60);assert(!nodes.exiting);feed(2,40);assert(st.targetA==counts(base));
  // Consecutive fresh 111 time and count, no new boost, final node stops.
  feed(7,60);assert(nodes.count==1);feed(7,20);assert(nodes.count==2);feed(2,240);assert(!nodes.exiting);feed(7,80);assert(nodes.count==3&&st.result==LINE_JUNCTION&&!pins[STBY]);
 }
 std::cout<<"PASS V178 entry eligibility, 101 cumulative budget, duplicate samples, no 101 count, candidate loss, safety, experimental 40/50 reduction, fresh/time confirmation, exit rearm, three nodes.\n";
}
