#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;using namespace MissionRoute;
static LineFollower::Sample raw;static uint32_t seq=0;
static LineFollower::Sample reader(){return raw;}
static void feed(uint8_t bits,uint32_t ms,bool hb=true){raw.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;raw.irSeq=++seq;if(hb&&t%100==0)heartbeat(1);checkLocked(clockUs);}}
static Plan make(std::initializer_list<uint8_t> r){Plan p;p.heading=0;p.size=r.size();uint8_t i=0;for(auto n:r)p.points[i++]=n;p.exterior=p.hybrid=true;p.settings.centerBoostHold=100;p.settings.pauseMs=100;p.settings.hybridCorrection=250;p.settings.hybridCorrectionPWM=35;p.settings.hybridCorrectionBoost=35;return p;}
static bool go(Plan p){stop(MANUAL);raw={uint8_t(p.exterior?2:7),true,true,500,++seq,true,true,500,500};auto c=NavProfile::factory(1);return startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,p.centerOnly?1:p.size-1,!p.exterior,false,false,&c,1,1,&p);}
static void until(MissionRoute::Phase phase,uint8_t bits){for(int i=0;i<400&&route.phase!=phase&&active.load();i++)feed(bits,10);if(route.phase!=phase)std::cerr<<"expected "<<int(phase)<<" got "<<int(route.phase)<<" result "<<int(st.result)<<" index "<<int(route.index)<<" PWM "<<st.appliedB<<","<<st.appliedA<<"\n";assert(route.phase==phase);}
static void origin(){feed(2,650);feed(7,20);assert(route.originConfirmed&&nodes.count==0);}
static void node(){feed(2,800);feed(7,30);}
static void dynamicTurn(uint8_t d){assert(route.phase==CENTER&&route.dynamicRun&&route.centerMoving);auto t=clockUs;until(TURN,2);assert(clockUs-t<=450000&&clockUs-t>=440000);t=clockUs;until(AFTER_TURN,0);assert(clockUs-t==hybridTurnMs(route.plan,d)*1000);assert(!pins[STBY]);until(ACQUIRE,0);}
static void staticTurn(uint8_t d){assert(route.phase==CENTER&&!route.dynamicRun&&route.centerMoving);auto t=clockUs;until(BEFORE_TURN,2);assert(clockUs-t<=730000&&clockUs-t>=700000);assert(!pins[STBY]);until(TURN,2);t=clockUs;until(AFTER_TURN,0);assert(clockUs-t==turnMs(route.plan,d)*1000);until(ACQUIRE,0);}
int main(){assert(init());
 auto p=make({13,12,8});assert(valid(p)&&hybridExit(p,1,3)&&!hybridExit(p,2,1)&&!hybridExit(p,1,2));assert(go(p));origin();dynamicTurn(3);until(FOLLOW,2);assert(route.turns==1&&route.heading==3);node();assert(route.index==1&&nodes.count==1);staticTurn(1);until(FOLLOW,2);assert(route.turns==2&&route.heading==0);node();assert(st.result==LINE_JUNCTION&&nodes.count==2&&!pins[STBY]);
 p=make({13,9,13});p.turnTest=true;for(bool left:{true,false}){p.left180=left;assert(valid(p));assert(go(p));origin();assert(route.phase==FOLLOW);node();staticTurn(2);feed(2,150);assert(st.result==ROUTE_TURN_TEST_DONE&&route.turns==1&&route.heading==2&&nodes.count==1);}
 p=make({13,14});p.turnTest=true;assert(go(p));origin();dynamicTurn(1);feed(4,40);assert(route.acquireDriving&&st.targetB>0&&st.targetA==0);feed(2,20);assert(!route.acquireDriving&&!pins[STBY]);feed(2,220);assert(st.result==ROUTE_TURN_TEST_DONE&&route.turns==1);
 assert(go(p));origin();dynamicTurn(1);feed(1,50);assert(route.acquireDriving&&st.targetA>0&&st.targetB==0);feed(0,10);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 assert(go(p));origin();dynamicTurn(1);feed(0,1100);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 assert(go(p));origin();until(TURN,2);feed(2,650);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 assert(go(p));origin();dynamicTurn(1);feed(4,300);assert(st.result==RUNNING&&!route.acquireDriving&&!pins[STBY]);feed(4,800);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 assert(go(p));origin();dynamicTurn(1);feed(1,50);raw.frontMm=190;feed(1,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
 p=make({13,9});p.centerOnly=true;p.size=1;assert(go(p));origin();feed(2,750);assert(st.result==ROUTE_CENTER_DONE&&nodes.count==0);
 p=make({13,12});p.exterior=false;assert(!valid(p));p.settings.centerMs=500;assert(valid(p));p.dynamic=true;assert(!valid(p));
 std::cout<<"PASS V185: mixed route, both static 180 directions, dynamic 90, bounded visible IR correction, departure/timeout/front guards, isolated center, plan gates. Host only.\n";
}
