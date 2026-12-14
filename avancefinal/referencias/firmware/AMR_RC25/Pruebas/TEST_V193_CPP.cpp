#define main previous_v190_main
#include "TEST_V190_CPP.cpp"
#undef main
static bool goRaw(Plan p,uint8_t slot){stop(MANUAL);auto c=NavProfile::factory(slot);return startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,p.size-1,!p.exterior,false,false,&c,slot,1,&p);}
static void badUS(){raw.frontFresh=raw.leftFresh=raw.rightFresh=false;raw.frontMm=raw.leftMm=raw.rightMm=0;raw.frontAgeMs=raw.leftAgeMs=raw.rightAgeMs=9999;raw.frontEcho=EchoState::FAULT;raw.leftEcho=EchoState::STALE;raw.rightEcho=EchoState::UNKNOWN;}
static void clearIR(){raw={2,true,true,500,++seq,true,true,500,500};}
int main(){assert(init());static_assert(LOC_LEASE_MS==500,"watchdog unchanged");auto p=make();p.turnTest=false;p.irOnly=true;assert(valid(p));p.openSpace=true;assert(!valid(p));p.openSpace=false;p.allowSideFault=true;assert(!valid(p));p.allowSideFault=false;
 for(uint8_t slot:{1,2,3})for(bool left:{false,true}){
  p.points[2]=left?8:10;clearIR();badUS();assert(goRaw(p,slot));feed(2,650);feed(7,20);assert(route.originConfirmed);feed(2,1500);feed(7,30);assert(route.phase==CENTER&&route.index==1);until(BEFORE_TURN,2);until(TURN,2);feed(2,200);branch(left);assert(route.phase==AFTER_TURN);until(ACQUIRE,2);feed(2,200);assert(route.phase==FOLLOW&&nodes.count==1);feed(2,600);feed(7,40);assert(st.result==LINE_JUNCTION&&nodes.count==2&&!pins[STBY]);assert(!lastLine.frontFresh&&lastLine.frontEcho==EchoState::FAULT);
 }
 // Valid near readings also ignored in SOLO IR, including side checks.
 clearIR();raw.frontMm=raw.leftMm=raw.rightMm=10;assert(goRaw(p,2));feed(2,100);assert(active.load());stop(MANUAL);assert(!pins[STBY]);
 // Fail closed on IR invalid or stale, and lease loss; strict still blocks US.
 clearIR();badUS();raw.irFresh=false;assert(!goRaw(p,2));clearIR();badUS();assert(goRaw(p,2));raw.irFresh=false;feed(2,10);assert(st.result==LINE_STALE&&!pins[STBY]&&!route.failure.sample.frontFresh&&route.failure.causes==MissionRoute::IR_INVALID);
 clearIR();badUS();assert(goRaw(p,2));clockUs=lastLeaseUs+500000;assert(!heartbeat(1)&&st.result==LEASE_LOST&&!pins[STBY]);
 p.irOnly=false;clearIR();badUS();assert(!goRaw(p,2));clearIR();assert(goRaw(p,2));badUS();feed(2,10);assert(st.result==LINE_STALE&&!pins[STBY]);
 // Recovery-side check remains strict by default; bypass only if explicitly requested.
 auto c=NavProfile::factory(2);auto n=NodeTracker::initial(2,false);n.phase=NodeTracker::SEARCH;n.searchSide=1;n.lostAt=n.searchAt=0;clearIR();badUS();raw.bits=0;assert(NodeTracker::step(n,raw,25,20,&c).outcome==NodeTracker::RECOVERY_BLOCKED);n=NodeTracker::initial(2,false);n.phase=NodeTracker::SEARCH;n.searchSide=1;n.lostAt=n.searchAt=0;assert(NodeTracker::step(n,raw,25,20,&c,true).outcome==NodeTracker::APPLY);
 std::cout<<"PASS V193: full sensor-guided routes with all ultrasound invalid across 3 profiles and both directions, near distance bypass, real telemetry, IR/STOP/watchdog retained, strict and recovery isolation.\n";
}
