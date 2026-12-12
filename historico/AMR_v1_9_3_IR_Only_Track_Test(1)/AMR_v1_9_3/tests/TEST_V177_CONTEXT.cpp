#include "MotorBench.h"
#include <cassert>
#include <cstring>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
LineFollower::Sample sample{2,true,true,500,1,true,true,500,500};
LineFollower::Sample reader(){return sample;}
uint32_t seq=1;
uint16_t counts(uint8_t p){return (p*1023+50)/100;}
void feed(uint8_t bits,int ms,uint32_t id,bool fresh=true,bool lease=true){sample.bits=bits;for(int t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(lease&&t%100==0)heartbeat(id);checkLocked(clockUs);}}
void go(uint8_t base,bool origin=false){stop(MANUAL);sample={uint8_t(origin?7:2),true,true,500,++seq,true,true,500,500};assert(startLoc(1,counts(base),counts(base),true,false,true,51,20,true,200,15000,false,reader,base,3,origin));}
void enter(uint8_t base){go(base);feed(2,500,1);feed(7,60,1);assert(nodes.count==1&&nodes.exiting&&st.targetA==counts(base)&&st.targetB==counts(base));}
int main(){assert(init());
 for(uint8_t base:{25,40,50}){
  // All 24 legacy pattern/profile combinations are unchanged outside contextual node logic.
  for(uint8_t b=0;b<8;++b){auto c=LineFollower::patternCommand(b,base);if(b==0||b==5||b==7)assert(!c.left&&!c.right);else {assert(c.decision==LineFollower::TRACK&&c.left<=60&&c.right<=60);if(base!=25){int delta[]={0,-10,0,-5,10,0,5,0};assert(c.left==base+delta[b]&&c.right==base-delta[b]);}else{const uint8_t a[8][2]={{0,0},{25,40},{25,25},{25,35},{35,20},{0,0},{30,20},{0,0}};assert(c.left==a[b][0]&&c.right==a[b][1]);}}}
  // Each valid pattern may independently rearm, mixed corrections also qualify.
  for(uint8_t bits:{1,2,3,4,6}){enter(base);feed(bits,100,1);assert(nodes.exiting);feed(bits,100,1);assert(!nodes.exiting&&nodes.count==1);feed(7,40,1);assert(nodes.count==2);}
  enter(base);feed(1,40,1);feed(3,40,1);feed(4,40,1);feed(6,40,1);feed(2,40,1);assert(!nodes.exiting&&nodes.count==1);
  // A brief 101 is tolerated without pausing or counting; confirmation restarts.
  enter(base);feed(3,100,1);feed(5,20,1);assert(nodes.exitAmbiguous&&nodes.exiting&&nodes.count==1&&pins[STBY]);assert(st.targetA==counts(base)&&st.targetB==counts(base));assert(!strcmp(NodeTracker::label(nodes),"exit_transition_101"));feed(6,100,1);assert(nodes.exiting&&!nodes.exitAmbiguous&&nodes.count==1);feed(6,100,1);assert(!nodes.exiting);feed(7,40,1);assert(nodes.count==2);
  // Persistent or repeated 101 cannot prolong its budget; duplicates do not reset deadline.
  enter(base);feed(5,20,1);feed(5,140,1,false);assert(st.result==LINE_AMBIGUOUS&&!pins[STBY]&&nodes.count==1);
  enter(base);for(int i=0;i<3&&active.load();++i){feed(5,20,1);feed(7,20,1);}feed(5,140,1);assert(st.result==LINE_AMBIGUOUS&&!pins[STBY]&&nodes.count==1);
  // Outside exit, first 101 pauses and second fresh aborts, unchanged.
  go(base);feed(2,500,1);feed(5,20,1);assert(!pins[STBY]);feed(5,40,1);assert(st.result==LINE_AMBIGUOUS&&!pins[STBY]);
  // Origin is excluded and launch is cancelled by contextual 101, without a second boost.
  go(base,true);feed(7,180,1);feed(5,20,1);assert(nodes.count==0&&nodes.exitAmbiguous&&!initialNodeLaunch);feed(2,200,1);assert(nodes.count==0&&!nodes.exiting);feed(7,40,1);assert(nodes.count==1);
  // Freshness/frontal safety precedence, STOP and watchdog remain in force during 101.
  enter(base);feed(5,20,1);sample.frontMm=200;feed(5,20,1);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
  enter(base);feed(5,20,1);sample.irFresh=false;feed(5,20,1);assert(st.result==LINE_STALE&&!pins[STBY]);
  enter(base);feed(5,20,1);stop(MANUAL);assert(!pins[STBY]);
  enter(base);feed(5,20,1);clockUs+=500000;checkLocked(clockUs);assert(st.result==LEASE_LOST&&!pins[STBY]);
  // 101 in recovery never receives the contextual exception.
  enter(base);feed(3,40,1);feed(0,150,1);assert(nodes.phase==NodeTracker::SEARCH);feed(5,20,1);assert(st.result==LINE_RECOVERY_UNCERTAIN&&!pins[STBY]);
 }
 // Explicit exact timing independent of the motor guard cadence, sequence-zero dedup too.
 for(uint8_t base:{25,40,50}){auto s=NodeTracker::initial(3,true);LineFollower::Sample x{5,true,true,500,0,true,true,500,500};auto o=NodeTracker::step(s,x,base,10);assert(o.outcome==NodeTracker::APPLY);o=NodeTracker::step(s,x,base,129);assert(o.outcome==NodeTracker::APPLY);o=NodeTracker::step(s,x,base,130);assert(o.outcome==NodeTracker::AMBIGUOUS);}
 std::cout<<"PASS V177 contextual: 24 legacy patterns, 15 individual exit cases, mixed exit, 101 transient/persistent/cumulative/duplicate, origin, no count, safety precedence and recovery exclusion.\n";
}
