#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
LineFollower::Sample sample{7,true,true,500,1,true,true,500,500};
LineFollower::Sample reader(){return sample;}
uint32_t seq=1;uint16_t peakA=0,peakB=0;
uint16_t counts(uint8_t p){return (p*1023+50)/100;}
void feed(uint8_t bits,int ms,uint32_t id,bool lease=true){sample.bits=bits;for(int t=0;t<ms;t+=10){clockUs+=10000;sample.irSeq=++seq;if(lease&&t%100==0)heartbeat(id);checkLocked(clockUs);if(st.appliedA>peakA)peakA=st.appliedA;if(st.appliedB>peakB)peakB=st.appliedB;}}
bool go(uint32_t id,uint8_t base=50,bool atNode=true){stop(MANUAL);sample={uint8_t(atNode?7:2),true,true,500,++seq,true,true,500,500};peakA=peakB=0;return startLoc(id,counts(base),counts(base),true,false,true,51,20,true,200,15000,false,reader,base,3,atNode);}
int main(){assert(init());for(uint8_t base:{25,40,50}){assert(go(1,base));feed(7,180,1);assert(peakA==BOOST_BOTH&&peakB==BOOST_BOTH&&nodes.count==0);feed(2,190,1);assert(!initialNodeLaunch&&nodes.phase==NodeTracker::FOLLOW);feed(2,400,1);feed(7,50,1);assert(nodes.count==1&&!initialNodeLaunch);feed(7,200,1);assert(st.appliedA==counts(base)&&st.appliedB==counts(base));feed(2,190,1);assert(nodes.phase==NodeTracker::FOLLOW);assert(go(2,base));feed(7,520,2);assert(!initialNodeLaunch&&st.appliedA==counts(base)&&st.appliedB==counts(base));feed(7,1050,2);assert(st.result==LINE_EXIT_TIMEOUT&&!pins[STBY]);}
assert(go(3));feed(7,70,3);feed(2,20,3);assert(!initialNodeLaunch);feed(7,240,3);assert(st.appliedA==counts(50)&&st.appliedB==counts(50));
assert(go(4));feed(7,100,4);sample.frontMm=200;feed(7,20,4);assert(st.result==LINE_OBSTACLE&&!pins[STBY]&&!initialNodeLaunch);
assert(go(5));feed(7,100,5);feed(0,10,5);assert(!initialNodeLaunch&&!pins[STBY]);
assert(go(6));feed(7,600,6,false);assert(st.result==LEASE_LOST&&!pins[STBY]&&!initialNodeLaunch);
assert(go(7));feed(7,100,7);stop(MANUAL);assert(!pins[STBY]&&!initialNodeLaunch);
std::cout<<"PASS V177 launch: initial 55% launch all profiles, origin excluded, cancel on first non-111, no intermediate boost, selected PWM return, timeout, frontal, 000, watchdog, STOP.\n";}
