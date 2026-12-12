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
static void toAcquire(uint8_t slot,uint32_t budget=350,bool test=true,uint32_t boost=40){auto p=make();p.settings.hybridCorrectionBoost=boost;p.settings.hybridCorrection=budget;p.turnTest=test;assert(go(p,slot));feed(2,650);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30));feed(7,20);assert(route.originConfirmed&&nodes.count==0);feed(2,1500);assert(st.appliedA==routeCounts(25+5*slot)&&st.appliedB==routeCounts(25+5*slot));feed(7,30);assert(route.phase==CENTER&&route.index==1&&!route.dynamicRun);if(slot>1)assert(event(74));feed(2,40);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30)&&event(75));until(BEFORE_TURN,2);assert(!pins[STBY]);until(TURN,2);until(AFTER_TURN,0);until(ACQUIRE,0);}
int main(){assert(init());static_assert(LOC_LEASE_MS==500,"watchdog unchanged");
 auto p=make();assert(p.settings.hybridCorrectionPWM==40&&p.settings.hybridCorrectionFinePWM==30&&p.settings.hybridCorrectionBoost==40&&valid(p));
 p.settings.hybridCorrectionFinePWM=41;assert(!valid(p));p.settings.hybridCorrectionFinePWM=24;assert(!valid(p));p.settings.hybridCorrectionFinePWM=40;assert(valid(p));
 for(uint8_t slot:{1,2,3})for(uint8_t coarse:{1,4}){
  const uint8_t fine=coarse|2;const bool leftWheel=coarse==4;
  auto applied=[&](){return leftWheel?st.appliedB:st.appliedA;};auto target=[&](){return leftWheel?st.targetB:st.targetA;};auto phase=[&](){return leftWheel?profB.phase:profA.phase;};
  toAcquire(slot,500,true,55);feed(coarse,170);assert(route.acquireDriving&&target()==routeCounts(40)&&applied()==routeCounts(55)&&phase()==BOOST_HOLD&&event(46));auto t=route.acquireDriveAt;
  auto before=applied();feed(fine,10);assert(target()==routeCounts(30)&&phase()==REGIME&&route.acquireDriveAt==t&&event(45));assert(applied()<=before&&before-applied()<=LOC_STEP);feed(fine,110);assert(applied()==routeCounts(30));
  feed(coarse,60);assert(target()==routeCounts(40)&&applied()==routeCounts(40)&&phase()==REGIME&&route.acquireDriveAt==t);
  feed(fine,60);assert(applied()==routeCounts(30)&&phase()==REGIME);feed(2,10);assert(!pins[STBY]&&!route.acquireDriving);feed(2,280);assert(st.result==ROUTE_TURN_TEST_DONE&&event(40));
  // Starting fine: no 40/55 impulse on a near-center sample, no new boost on return to coarse.
  toAcquire(slot,500,true,55);feed(fine,200);assert(route.acquireDriving&&applied()==routeCounts(30)&&target()==routeCounts(30));for(unsigned i=0;i<route.events;i++)if(routeEvents[i].ms>=route.acquireDriveAt)assert((leftWheel?routeEvents[i].appliedI:routeEvents[i].appliedD)<=routeCounts(30));
  feed(coarse,60);assert(applied()==routeCounts(40)&&phase()==REGIME);feed(2,10);feed(2,280);assert(st.result==ROUTE_TURN_TEST_DONE);
 }
 // Change pattern before first boost step: no impulse restart, no extension.
 toAcquire(2,500,true,55);feed(4,10);auto at=route.acquireDriveAt;feed(6,10);assert(profB.phase==REGIME&&st.targetB==routeCounts(30));feed(6,120);assert(st.appliedB==routeCounts(30));feed(4,60);assert(profB.phase==REGIME&&route.acquireDriveAt==at);feed(6,310);assert(!pins[STBY]&&event(43)&&!route.acquireDriving);feed(2,280);assert(st.result==ROUTE_TURN_TEST_DONE);
 // No blind search, no side reversal, front/STOP/watchdog remain effective.
 for(uint8_t invalid:{0,5,7,3}){toAcquire(2);feed(4,60);feed(invalid,10);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);}
 toAcquire(2);feed(6,100);raw.frontMm=190;feed(6,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
 toAcquire(2);feed(6,100);raw.irFresh=false;feed(6,10);assert(st.result==LINE_STALE&&!pins[STBY]);
 toAcquire(2);feed(6,100);stop(MANUAL);assert(st.result==MANUAL&&!pins[STBY]);
 toAcquire(2);feed(6,100);clockUs=lastLeaseUs+500000;assert(!heartbeat(1)&&st.result==LEASE_LOST&&!pins[STBY]);
 std::cout<<"PASS V189: both sides, three profiles, coarse/fine targets, canceled boost, gradual ramp, no reboost, initial fine cap, same deadline, STOP/watchdog/front/stale/invalid pattern guards.\n";
}
