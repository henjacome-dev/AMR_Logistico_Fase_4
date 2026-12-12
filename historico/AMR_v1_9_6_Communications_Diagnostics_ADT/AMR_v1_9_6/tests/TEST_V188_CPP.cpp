#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;using namespace MissionRoute;
static LineFollower::Sample raw;static uint32_t seq=0;
static LineFollower::Sample reader(){return raw;}
static void feed(uint8_t bits,uint32_t ms){raw.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;raw.irSeq=++seq;if(t%100==0)heartbeat(1);checkLocked(clockUs);}}
static Plan make(){Plan p;p.heading=0;p.size=3;p.points[0]=13;p.points[1]=9;p.points[2]=8;p.exterior=p.hybrid=p.turnTest=true;p.settings.centerBoostHold=100;return p;}
static bool go(Plan p,uint8_t slot){stop(MANUAL);raw={2,true,true,500,++seq,true,true,500,500};auto c=NavProfile::factory(slot);return startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,p.size-1,false,false,false,&c,slot,1,&p);}
static void until(MissionRoute::Phase phase,uint8_t bits){for(int i=0;i<400&&route.phase!=phase&&active.load();i++)feed(bits,10);if(route.phase!=phase)std::cerr<<"phase expected="<<int(phase)<<" actual="<<int(route.phase)<<" result="<<int(st.result)<<" index="<<int(route.index)<<"\n";assert(route.phase==phase);}
static bool event(uint8_t code){for(unsigned i=0;i<route.events;i++)if(routeEvents[i].code==code)return true;return false;}
static void toAcquire(uint8_t slot,uint32_t budget=350,bool test=true){auto p=make();p.settings.hybridCorrection=budget;p.turnTest=test;assert(go(p,slot));feed(2,650);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30));feed(7,20);assert(route.originConfirmed&&nodes.count==0);feed(2,1500);assert(st.appliedA==routeCounts(25+5*slot)&&st.appliedB==routeCounts(25+5*slot));feed(7,30);assert(route.phase==CENTER&&route.index==1&&!route.dynamicRun);if(slot>1)assert(event(74));feed(2,40);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30)&&event(75));until(BEFORE_TURN,2);assert(!pins[STBY]);until(TURN,2);until(AFTER_TURN,0);until(ACQUIRE,4);}
int main(){assert(init());static_assert(LOC_LEASE_MS==500,"watchdog unchanged");
 auto p=make();p.settings.hybridCorrection=500;assert(valid(p));p.settings.hybridCorrection=501;assert(!valid(p));p.settings.hybridCorrection=500;p.settings.acquireMax=800;assert(!valid(p));
 for(uint32_t budget:{350u,500u}){for(uint8_t slot:{1,2,3}){
  toAcquire(slot,budget);feed(4,10);assert(route.acquireDriving);auto start=route.acquireDriveAt;
  while(uint32_t((clockUs-startedUs)/1000)-start<budget-10){feed(4,10);assert(route.acquireDriving);}feed(6,10);
  assert(st.result==RUNNING&&!route.acquireDriving&&route.acquireMoved&&event(43)&&!pins[STBY]&&!st.appliedA&&!st.appliedB);assert(uint32_t((clockUs-startedUs)/1000)-start==budget);
  feed(2,140);assert(st.result==RUNNING&&!pins[STBY]&&!route.centerRun&&!event(44));feed(2,10);assert(route.centerRun==1&&event(44));feed(2,90);assert(st.result==RUNNING&&!pins[STBY]);feed(2,10);assert(st.result==ROUTE_TURN_TEST_DONE&&route.turns==1&&route.heading==3&&event(40)&&!pins[STBY]);
 }}
 // Budget expires, side pattern remains; no second correction, then total deadline failure.
 toAcquire(2,500);feed(4,510);assert(event(43)&&!pins[STBY]);feed(4,200);assert(st.result==RUNNING&&!pins[STBY]);feed(1,100);assert(st.result==RUNNING&&!pins[STBY]);feed(4,200);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]&&!event(40));
 // 010 is not stable: reset on new non-center sample, no re-drive.
 toAcquire(2);feed(4,360);feed(2,200);assert(st.result==RUNNING);feed(6,10);assert(!route.centerRun&&!pins[STBY]);feed(2,90);assert(st.result==RUNNING);feed(2,20);assert(st.result==ROUTE_TURN_TEST_DONE);
 // Stationary sample still subject to front obstacle, stale, STOP and watchdog.
 toAcquire(2);feed(4,360);raw.frontMm=190;feed(2,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
 toAcquire(2);feed(4,360);raw.irFresh=false;feed(2,10);assert(st.result==LINE_STALE&&!pins[STBY]);
 toAcquire(2);feed(4,360);stop(MANUAL);assert(st.result==MANUAL&&!pins[STBY]);
 toAcquire(2);feed(4,360);clockUs=lastLeaseUs+500000;assert(!heartbeat(1)&&st.result==LEASE_LOST&&!pins[STBY]);
 // Zero correction permits stationary confirmation but never actuates.
 toAcquire(2,0);feed(4,200);assert(!route.acquireMoved&&!pins[STBY]);feed(2,150);assert(st.result==ROUTE_TURN_TEST_DONE);
 // Normal route resumes only after delayed stable alignment.
 toAcquire(2,500,false);feed(4,510);feed(2,260);assert(route.phase==FOLLOW&&route.turns==1&&route.heading==3);
 std::cout<<"PASS V188: 350/500ms across all profiles, exact motor cap, coast/dwell/fresh stable 010, no re-drive, total timeout, unstable samples, zero correction, normal continuation, STOP/watchdog/front/stale.\n";
}
