#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
LineFollower::Sample sample{2,true,true,500,1,true,true,500,500};
LineFollower::Sample reader(){return sample;}
uint32_t seq=1;
uint16_t counts(uint8_t p){return (p*1023+50)/100;}
void feed(uint8_t bits,int ms,uint32_t id,bool fresh=true,bool lease=true){sample.bits=bits;for(int t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(lease&&t%100==0)heartbeat(id);checkLocked(clockUs);}}
void reset(uint8_t b=2){stop(MANUAL);sample={b,true,true,500,++seq,true,true,500,500};}
bool go(uint32_t id,uint8_t base=50,uint8_t goal=3,bool atNode=false,uint32_t ms=15000){reset(atNode?7:2);return startLoc(id,counts(base),counts(base),true,false,true,51,20,true,200,ms,false,reader,base,goal,atNode);}
void enter(uint32_t id,uint8_t bits){feed(2,500,id);feed(bits,60,id);feed(7,60,id);assert(nodes.count==1&&nodes.phase==NodeTracker::EXIT&&st.targetA==counts(50)&&st.targetB==counts(50));}
void seek(uint32_t id,uint8_t bits){enter(id,bits);feed(0,20,id);assert(nodes.phase==NodeTracker::LOST_WAIT&&!pins[STBY]&&!st.appliedA&&!st.appliedB);feed(0,120,id);assert(nodes.phase==NodeTracker::SEARCH&&pins[STBY]&&nodes.count==1);assert(st.reverseA&&!st.reverseB);assert((bits==1||bits==3)?(!st.targetB&&st.targetA==counts(40)):(!st.targetA&&st.targetB==counts(35)));assert(st.appliedA<=counts(40)&&st.appliedB<=counts(40));}
int main(){assert(init());
 for(uint8_t base:{25,40,50}){
   assert(go(1,base));feed(2,500,1);feed(3,60,1);sample.irSeq=++seq;feed(7,20,1,false);assert(nodes.count==0&&st.targetA==counts(base)&&st.targetB==counts(base));feed(7,50,1,false);assert(nodes.count==0);feed(7,40,1);assert(nodes.count==1&&nodes.phase==NodeTracker::EXIT);
   feed(7,150,1);assert(nodes.count==1);for(uint8_t b:{1,3,4,6}){feed(b,30,1);assert(nodes.phase==NodeTracker::ALIGN&&nodes.count==1);auto c=LineFollower::patternCommand(b,base);assert(st.targetB==counts(c.left)&&st.targetA==counts(c.right));}
   feed(7,40,1);assert(nodes.phase==NodeTracker::EXIT&&nodes.count==1);feed(3,20,1);feed(3,200,1,false);assert(nodes.phase==NodeTracker::ALIGN);feed(3,40,1); // fresh valid observations resume; stale protection is tested separately
   feed(3,180,1);assert(nodes.phase==NodeTracker::FOLLOW);feed(7,40,1);assert(nodes.count==2);feed(7,160,1);feed(6,190,1);assert(nodes.phase==NodeTracker::FOLLOW);feed(7,40,1);assert(nodes.count==3&&st.result==LINE_JUNCTION&&!pins[STBY]);
   assert(go(2,base,2,true));feed(7,200,2);assert(nodes.count==0&&st.targetA==counts(base)&&st.targetB==counts(base));feed(6,190,2);assert(nodes.phase==NodeTracker::FOLLOW);feed(7,40,2);assert(nodes.count==1);feed(7,180,2);feed(3,190,2);feed(7,40,2);assert(st.result==LINE_JUNCTION&&nodes.count==2);
   assert(go(3,base,2,true));feed(7,1600,3);assert(st.result==LINE_EXIT_TIMEOUT&&!pins[STBY]);
 }
 for(uint8_t b:{1,3,4,6}){assert(go(4));seek(4,b);feed(b,30,4);assert(nodes.phase==NodeTracker::RECOVERY_ALIGN&&nodes.count==1);feed(2,50,4);assert(nodes.phase==NodeTracker::RECOVERY_ALIGN);feed(2,80,4);assert(nodes.phase==NodeTracker::FOLLOW&&nodes.positionUncertain&&nodes.hadRecovery&&nodes.count==1);feed(7,40,4);assert(nodes.count==2&&!nodes.positionUncertain&&nodes.hadRecovery);stop(MANUAL);}
 // Branch, ambiguous pattern, repeated loss during recovery -> abort, no recount.
 for(uint8_t b:{7,5}){assert(go(5));seek(5,3);feed(b,20,5);assert(st.result==LINE_RECOVERY_UNCERTAIN&&!pins[STBY]&&nodes.count==1);}
 assert(go(6));seek(6,3);feed(3,20,6);feed(0,20,6);assert(st.result==LINE_RECOVERY_UNCERTAIN&&!pins[STBY]);
 assert(go(7));seek(7,3);feed(0,400,7);assert(st.result==LINE_RECOVERY_TIMEOUT&&!pins[STBY]&&nodes.count==1);
 // No evidence, stale side, obstacle side, side invalid mid-maneuver.
 assert(go(8));feed(2,500,8);feed(0,40,8);assert(st.result==LINE_LOST&&!pins[STBY]);
 assert(go(9));enter(9,3);sample.leftFresh=false;feed(0,150,9);assert(st.result==LINE_RECOVERY_BLOCKED&&!pins[STBY]);
 assert(go(10));enter(10,6);sample.rightMm=200;feed(0,150,10);assert(st.result==LINE_RECOVERY_BLOCKED&&!pins[STBY]);
 assert(go(11));seek(11,3);sample.rightFresh=false;feed(0,20,11,false);assert(st.result==LINE_RECOVERY_BLOCKED&&!pins[STBY]);
 // Safety precedence even when searching or paused.
 assert(go(12));seek(12,3);sample.frontMm=200;feed(0,20,12);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
 assert(go(13));seek(13,3);sample.irFresh=false;feed(0,20,13);assert(st.result==LINE_STALE&&!pins[STBY]);
 assert(go(14));seek(14,3);sample.frontFresh=false;feed(0,20,14);assert(st.result==LINE_STALE&&!pins[STBY]);
 assert(go(15));seek(15,3);stop(MANUAL);assert(!pins[STBY]&&st.result==MANUAL);feed(2,150,15);assert(!pins[STBY]);
 assert(go(16));seek(16,3);stop(OTA_STOP);assert(!pins[STBY]&&st.result==OTA_STOP);
 assert(go(17));enter(17,3);feed(0,10,17);clockUs+=500000;checkLocked(clockUs);assert(st.result==LEASE_LOST&&!pins[STBY]&&!heartbeat(17));
 assert(go(18,50,1,false,1000));feed(2,700,18);feed(3,60,18);feed(0,240,18);assert(st.result==COMPLETE&&!pins[STBY]);
 // 2 actual search starts per mission. Successful readquisition does not reset budget.
 assert(go(19));for(int i=0;i<2;++i){feed(3,40,19);feed(0,150,19);assert(nodes.phase==NodeTracker::SEARCH);feed(2,130,19);assert(nodes.phase==NodeTracker::FOLLOW);}feed(3,40,19);feed(0,150,19);assert(st.result==LINE_LOST&&!pins[STBY]&&nodes.recoveryCount==2);
 std::cout<<"PASS V177: 3 profiles, selected crossing PWM, fresh 111, valid 150ms rearm, 3 nodes, origin excluded, duplicate sample, four deviation directions, zero/STBY pause, forward arcs, recovery count and map uncertainty, no branch recount, bounded search, side freshness/clearance, frontal/IR/lease/deadline/STOP/OTA, two-search budget.\n";
}
