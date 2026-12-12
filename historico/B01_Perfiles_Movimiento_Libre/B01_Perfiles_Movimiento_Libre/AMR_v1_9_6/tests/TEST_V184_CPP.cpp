#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;using namespace MissionRoute;
static LineFollower::Sample raw;static uint32_t seq=0;
static LineFollower::Sample reader(){return LineFollower::openSpace(raw);}
static void feed(uint8_t bits,uint32_t ms,bool hb=true){raw.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;raw.irSeq=++seq;if(hb&&t%100==0)heartbeat(1);checkLocked(clockUs);}}
static Plan make(bool allow){Plan p;p.points[0]=13;p.points[1]=12;p.size=2;p.heading=0;p.exterior=p.dynamic=p.turnTest=p.openSpace=true;p.allowSideFault=allow;p.settings.dynamicCenterMs=730;p.settings.dynamic90L=600;p.settings.centerBoostHold=100;return p;}
static bool go(Plan p){stop(MANUAL);raw={2,true,true,500,++seq,true,true,500,500};raw.frontEcho=raw.leftEcho=raw.rightEcho=EchoState::VALID;raw.frontLastMm=raw.leftLastMm=raw.rightLastMm=500;auto c=NavProfile::factory(1);return startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,1,false,false,false,&c,1,1,&p);}
static void turn(bool allow){assert(go(make(allow)));feed(2,650);feed(7,20);assert(route.phase==CENTER);feed(2,730);assert(route.phase==TURN);}
static void faultLeft(){raw.leftEcho=EchoState::FAULT;raw.leftFresh=false;raw.leftMm=0;}
int main(){assert(init());auto p=make(true);assert(valid(p));p.openSpace=false;assert(!valid(p));p=make(true);p.turnTest=false;assert(!valid(p));p=make(true);p.centerOnly=true;p.size=1;p.turnTest=false;assert(valid(p));
 turn(false);faultLeft();feed(2,10);assert(st.result==ROUTE_SIDE_BLOCKED&&!pins[STBY]);
 turn(true);faultLeft();feed(2,200);assert(active.load()&&route.sideFaultSeen==1&&route.sideFaultActive==1);bool logged=false;for(int i=0;i<route.events;i++)if(routeEvents[i].code==65)logged=true;assert(logged);raw.leftEcho=EchoState::VALID;raw.leftFresh=true;raw.leftMm=500;feed(2,10);assert(route.sideFaultActive==0);raw.rightEcho=EchoState::FAULT;raw.rightFresh=false;raw.rightMm=0;feed(2,400);assert(st.result==ROUTE_TURN_TEST_DONE&&!pins[STBY]&&route.sideFaultSeen==3);
 for(int k=0;k<7;k++){turn(true);faultLeft();switch(k){case 0:raw.leftLastMm=200;break;case 1:raw.leftLastMm=0;break;case 2:raw.leftAgeMs=351;break;case 3:raw.rightMm=190;break;case 4:raw.frontMm=190;break;case 5:raw.frontEcho=EchoState::FAULT;raw.frontFresh=false;break;case 6:raw.leftEcho=EchoState::STALE;break;}feed(2,10);assert(!active.load()&&!pins[STBY]);assert(st.result==(k==4?LINE_OBSTACLE:k==5?LINE_STALE:ROUTE_SIDE_BLOCKED));}
 turn(true);faultLeft();feed(2,510,false);assert(st.result==LEASE_LOST&&!pins[STBY]);
 std::cout<<"PASS V184: optional calibration side FAULT, logged, default blocked, near/stale/front/lease preserved.\n";
}
