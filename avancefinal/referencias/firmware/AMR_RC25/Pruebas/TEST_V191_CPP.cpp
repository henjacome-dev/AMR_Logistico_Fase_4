#define main previous_v190_main
#include "TEST_V190_CPP.cpp"
#undef main
#include "fixtures/trace_v191.h"
static void replayStart(){
 auto p=make();p.settings.pivotCoarsePWM=50;p.settings.pivotFinePWM=35;
 assert(valid(p)&&go(p,2));feed(2,650);feed(7,20);assert(route.originConfirmed);feed(2,1500);feed(7,30);until(BEFORE_TURN,2);until(TURN,2);assert(event(80));
}
static void incoming(bool left){feed(left?1:4,40);feed(left?3:6,40);feed(2,40);}
static void depart(bool left){feed(left?4:1,40);}
int main(){assert(init());
 // Actual recorded prefix, with zero-order hold between sparse events. No samples after 510ms exist in source.
 replayStart();for(unsigned i=0;i<sizeof(realTrace)/sizeof(realTrace[0]);++i){unsigned end=i+1<sizeof(realTrace)/sizeof(realTrace[0])?realTrace[i+1][0]:realTrace[i][0]+10;feed(realTrace[i][1],end-realTrace[i][0]);}
 assert(active.load()&&route.phase==TURN&&event(81)&&event(88)&&!event(87)&&!event(84)&&route.pivotState.branches==0);
 // Synthetic continuation (not a physical result): ambiguous 111 and bare center cannot qualify.
 feed(7,30);feed(2,40);assert(active.load()&&route.pivotState.branches==0&&!event(84));incoming(true);assert(route.phase==AFTER_TURN);settled(2);assert(event(40));
 for(uint8_t slot:{1,2,3})for(bool left:{false,true}){
  // No 000 required. 101 and 111 don't count as a branch.
  toTurn(slot,left?3:1);depart(left);feed(5,40);feed(7,40);assert(active.load()&&route.pivotState.armed&&route.pivotState.branches==0);incoming(left);settled(2);assert(event(88)&&event(89));
  // Ambiguity after a partial candidate discards it and requires renewed directional evidence.
  toTurn(slot,left?3:1);depart(left);feed(left?1:4,40);feed(left?3:6,10);assert(route.pivotState.candidate);feed(5,20);feed(2,40);assert(active.load()&&!event(84));incoming(left);settled(2);
  // A clear gap alone, followed by the original center, is insufficient.
  toTurn(slot,left?3:1);feed(0,40);feed(2,50);assert(active.load()&&!event(84));incoming(left);settled(2);
  // 180: first branch counted exactly once; lingering incoming side cannot arm second branch.
  toTurn(slot,2,left);depart(left);feed(5,40);feed(7,40);incoming(left);assert(route.phase==TURN&&route.pivotState.branches==1&&!event(84));
  feed(left?1:4,60);feed(left?3:6,60);feed(5,40);feed(7,40);feed(2,40);assert(route.pivotState.branches==1&&!route.pivotState.armed&&!event(84));
  depart(left);feed(5,40);feed(7,40);incoming(left);assert(route.phase==AFTER_TURN&&route.pivotState.branches==2);settled(2);
  // Persisting ambiguity is bounded by the existing search timeout, never authorizes another node.
  toTurn(slot,left?3:1);depart(left);feed(5,1500);assert(st.result==ROUTE_ACQUIRE_FAIL&&event(85)&&!event(84)&&!pins[STBY]);
 }
 // Protections remain active during ambiguous patterns.
 toTurn(2,3);depart(true);feed(5,20);raw.frontMm=190;feed(5,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
 toTurn(2,3);depart(true);feed(7,20);raw.irFresh=false;feed(7,10);assert(st.result==LINE_STALE&&!pins[STBY]);
 toTurn(2,3);depart(true);feed(5,20);clockUs=lastLeaseUs+500000;assert(!heartbeat(1)&&st.result==LEASE_LOST&&!pins[STBY]);
 toTurn(2,3);depart(true);feed(5,20);stop(MANUAL);assert(st.result==MANUAL&&!pins[STBY]);
 std::cout<<"PASS V191: actual sparse trace replay, synthetic continuation, directional entry, transient 101/111, no 000 required, no duplicate 180 branch, bounded ambiguity, both directions and 3 profiles, safety.\n";
}
