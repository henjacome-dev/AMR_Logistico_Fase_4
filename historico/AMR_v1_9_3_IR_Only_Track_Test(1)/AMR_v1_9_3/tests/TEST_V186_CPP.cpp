#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;using namespace MissionRoute;
static LineFollower::Sample raw;static uint32_t seq=0;
static LineFollower::Sample reader(){return raw;}
static void feed(uint8_t bits,uint32_t ms){raw.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;raw.irSeq=++seq;if(t%100==0)heartbeat(1);checkLocked(clockUs);}}
static Plan make(){Plan p;p.heading=0;p.size=3;p.points[0]=13;p.points[1]=9;p.points[2]=8;p.exterior=p.hybrid=p.turnTest=true;p.settings.centerBoostHold=100;p.settings.hybridCorrectionPWM=45;p.settings.hybridCorrectionBoost=55;return p;}
static bool go(Plan p,uint8_t slot){stop(MANUAL);raw={2,true,true,500,++seq,true,true,500,500};auto c=NavProfile::factory(slot);return startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,p.size-1,false,false,false,&c,slot,1,&p);}
static void until(MissionRoute::Phase phase,uint8_t bits){for(int i=0;i<400&&route.phase!=phase&&active.load();i++)feed(bits,10);if(route.phase!=phase)std::cerr<<"phase expected="<<int(phase)<<" actual="<<int(route.phase)<<" result="<<int(st.result)<<" index="<<int(route.index)<<"\n";assert(route.phase==phase);}
static bool event(uint8_t code){for(unsigned i=0;i<route.events;i++)if(routeEvents[i].code==code)return true;return false;}
static void toAcquire(uint8_t slot){auto p=make();assert(go(p,slot));feed(2,650);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30));feed(7,20);assert(route.originConfirmed&&nodes.count==0);feed(2,1500);assert(st.appliedA==routeCounts(25+5*slot)&&st.appliedB==routeCounts(25+5*slot));feed(7,30);assert(route.phase==CENTER&&route.index==1&&!route.dynamicRun);if(slot>1)assert(event(74));feed(2,40);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30)&&event(75));until(BEFORE_TURN,2);assert(!pins[STBY]);until(TURN,2);until(AFTER_TURN,0);until(ACQUIRE,4);}
int main(){assert(init());auto p=make();assert(!routeProfileAllowed(p,0,NavProfile::factory(0)));assert(!routeProfileAllowed(p,4,NavProfile::factory(4)));auto bad=NavProfile::factory(2);bad.follow2I=30;assert(!routeProfileAllowed(p,2,bad));p.settings.hybridCorrectionBoost=40;assert(!valid(p));p=make();assert(valid(p));
 for(uint8_t slot=1;slot<=3;slot++){toAcquire(slot);feed(4,300);assert(route.acquireDriving&&st.targetB==routeCounts(45)&&st.targetA==0);bool boosted=false;for(unsigned i=0;i<route.events;i++)if(routeEvents[i].ms>=route.acquireDriveAt&&routeEvents[i].appliedI==routeCounts(55))boosted=true;assert(boosted);feed(2,20);assert(!route.acquireDriving&&!pins[STBY]);feed(2,300);assert(st.result==ROUTE_TURN_TEST_DONE&&route.turns==1);}
 toAcquire(3);feed(4,30);feed(0,10);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 // Exterior left turn remains LOW with high cruise selected; no dynamic 180 required.
 p=make();p.size=2;p.points[1]=12;for(uint8_t slot:{2,3}){assert(go(p,slot));feed(2,650);feed(7,20);assert(route.phase==CENTER&&route.dynamicRun);until(TURN,2);until(AFTER_TURN,0);until(ACQUIRE,0);feed(2,150);assert(st.result==ROUTE_TURN_TEST_DONE&&route.heading==3);}
 // Reproduce millis boundary before true 100000us dwell: must wait, not PWM_ERROR.
 zeroAUs=zeroBUs=1000999;assert(!routePauseReady(1100000,100,100));assert(routePauseReady(1100999,100,100));
 std::cout<<"PASS V186: three nominal profiles, common exterior PWM, cruise selection, candidate deceleration, center ramp, boosted correction, no blind search, timing boundary. Host only.\n";
}
