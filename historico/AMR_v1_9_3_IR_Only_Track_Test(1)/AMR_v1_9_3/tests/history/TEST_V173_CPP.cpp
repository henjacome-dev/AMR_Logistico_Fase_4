#include "MotorBench.h"
#include "NavWire.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
LineFollower::Sample sample{7,true,true,500,1};
LineFollower::Sample reader(){return sample;}
uint32_t seq=1;
void feed(uint8_t b,int ms,uint32_t id,bool fresh=true,bool lease=true){sample.bits=b;for(int t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(lease&&t%100==0)heartbeat(id);checkLocked(clockUs);}}
bool go(uint32_t id,uint8_t base){stop(MANUAL);sample={7,true,true,500,++seq};uint16_t p=(base*1023+50)/100;return startLoc(id,p,p,true,false,true,51,20,true,200,15000,false,reader,base,2,true);}
int main(){assert(init());
 for(uint8_t base:{25,40,50})for(uint8_t pattern:{1,2,3,4,6}){assert(go(1,base));feed(7,200,1);feed(pattern,100,1);assert(nodes.phase==NodeTracker::FOLLOW&&nodes.count==0);feed(7,40,1);assert(nodes.count==1&&nodes.phase==NodeTracker::EXIT);feed(7,200,1);assert(nodes.count==1);feed(pattern,100,1);assert(nodes.phase==NodeTracker::FOLLOW);feed(7,40,1);assert(nodes.count==2&&st.result==LINE_JUNCTION&&!pins[STBY]);}
 // Sequence of different valid patterns; resetting upon 111 or invalid samples.
 assert(go(2,50));feed(7,160,2);feed(3,20,2);feed(7,40,2);assert(nodes.phase==NodeTracker::EXIT);sample.irSeq=++seq;feed(6,100,2,false);assert(nodes.phase==NodeTracker::EXIT);feed(1,20,2);feed(3,20,2);feed(6,40,2);assert(nodes.phase==NodeTracker::FOLLOW);feed(7,40,2);assert(nodes.count==1);stop(MANUAL);
 assert(go(3,50));feed(7,1600,3);assert(st.result==LINE_EXIT_TIMEOUT&&!pins[STBY]);assert(go(4,50));feed(5,40,4);assert(st.result==LINE_AMBIGUOUS&&!pins[STBY]);
 uint32_t a[6];auto parse=[&](const char* t,const char* verb,size_t n){return NavWire::args((const uint8_t*)t,strlen(t),verb,a,n);};
 assert(parse("start 4294967295 2 50 15000 3 1","start",6)&&a[0]==UINT32_MAX&&a[5]==1);assert(!parse("start 4294967296 2 50 15000 3 1","start",6));assert(!parse("hb 2 3 4 extra","hb",3));assert(!parse("hb 2 -3 4","hb",3));assert(!parse("hb 2 3","hb",3));assert(!parse("hb 2 3  4","hb",3));assert(parse("hb 2 3 4","hb",3));
 NavWire::Lease lease;lease.begin(4,99,100);assert(!lease.eligible(5,99,1));assert(!lease.eligible(4,98,1));assert(!lease.eligible(4,99,0));assert(lease.eligible(4,99,1));lease.accept(1,200);assert(!lease.eligible(4,99,1));assert(lease.eligible(4,99,2));lease.accept(2,350);assert(lease.maxGap==150&&lease.accepted==2);lease.release();assert(!lease.eligible(4,99,3));
 assert(go(5,50));feed(7,500,5,true,false);assert(st.result==LEASE_LOST&&!heartbeat(5)&&!pins[STBY]);
 std::cout<<"PASS V173: 15 profile/pattern combinations, duplicate sample, reset, timeout, ambiguous, strict wire parser, client/id/sequence ownership, gap metrics and late watchdog renewal rejected.\n";
}
