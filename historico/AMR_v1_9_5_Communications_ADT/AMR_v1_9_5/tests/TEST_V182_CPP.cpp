#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
using namespace MissionRoute;
static LineFollower::Sample sample;static uint32_t seq=0;
static LineFollower::Sample reader(){return sample;}
static void feed(uint8_t bits,uint32_t ms,bool hb=true,bool fresh=true){sample.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(hb&&t%100==0)heartbeat(1);checkLocked(clockUs);}}
static Plan make(std::initializer_list<uint8_t> r,uint8_t h=0){Plan p;p.settings.pauseMs=100;p.heading=h;p.size=r.size();uint8_t i=0;for(auto n:r)p.points[i++]=n;return p;}
static bool go(Plan p, uint8_t slot=1){stop(MANUAL);sample={uint8_t(p.exterior?2:7),true,true,500,++seq,true,true,500,500};auto c=NavProfile::factory(slot);return startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,p.centerOnly?1:p.size-1,!p.exterior,false,false,&c,slot,1,&p);}
static void settled(){feed(2,650);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30)&&profA.phase==REGIME&&profB.phase==REGIME);}
int main(){assert(init());
 // Static isolated centering uses configurable boost and reaches 25% regime.
 auto p=make({9});p.centerOnly=true;p.settings.centerMs=750;assert(go(p));feed(7,110);assert(route.phase==CENTER);uint16_t peak=0;for(int i=0;i<60;i++){feed(2,10);peak=std::max(peak,st.appliedA);}assert(peak==routeCounts(55));assert(st.appliedA==routeCounts(25));feed(2,200);assert(st.result==ROUTE_CENTER_DONE&&!pins[STBY]);
 bool hasPwm=false;for(int i=0;i<route.events;i++)if(routeEvents[i].code==70&&routeEvents[i].appliedI==routeCounts(55))hasPwm=true;assert(hasPwm);
 // Exterior probe: same origin, 010 start, two distinct 111 readings, no increment.
 p=make({13});p.exterior=true;p.centerOnly=true;assert(go(p));assert(route.phase==APPROACH&&!route.originConfirmed);settled();feed(7,10);feed(7,80,true,false);assert(route.phase==APPROACH);feed(7,10);assert(st.result==ROUTE_APPROACH_DONE&&route.originConfirmed&&route.approachSettled&&nodes.count==0&&!pins[STBY]);
 assert(go(p));feed(7,20);assert(st.result==ROUTE_APPROACH_DONE&&!route.approachSettled);auto bad=p;bad.heading=2;assert(!valid(bad));assert(!go(p,2));
 // No motion after front/side/IR/lease failures, approach timeout.
 assert(go(p));sample.frontMm=200;feed(2,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);assert(go(p));sample.leftMm=200;feed(2,10);assert(st.result==ROUTE_SIDE_BLOCKED&&!pins[STBY]);assert(go(p));sample.irFresh=false;feed(2,10);assert(st.result==LINE_STALE&&!pins[STBY]);assert(go(p));feed(0,10);assert(st.result==ROUTE_UNCERTAIN&&!pins[STBY]);assert(go(p));feed(2,600,false);assert(st.result==LEASE_LOST&&!pins[STBY]);assert(go(p));feed(2,2100);assert(st.result==ROUTE_TIMEOUT&&!pins[STBY]);
 // Exterior dynamic center stops if not at regime; preserves PWM with settled arrival.
 p.dynamic=true;assert(!valid(p));p.settings.dynamicCenterMs=400;assert(go(p));feed(7,20);assert(st.result==ROUTE_UNCERTAIN&&!pins[STBY]);assert(go(p));settled();feed(7,20);assert(route.phase==CENTER&&route.dynamicRun&&pins[STBY]);feed(2,410);assert(st.result==ROUTE_CENTER_DONE&&nodes.count==0&&!pins[STBY]);
 // All exterior headings and legal border geometry. Straight origin excluded from count.
 for(int n=0;n<16;n++)for(int h=0;h<4;h++){auto q=make({uint8_t(n)},h);q.exterior=q.centerOnly=true;assert(valid(q)==inward(n,h));}
 p=make({13,9});p.exterior=true;assert(go(p));settled();feed(7,20);assert(route.phase==FOLLOW&&nodes.count==0&&route.originConfirmed);feed(7,200);feed(2,300);feed(7,30);assert(st.result==LINE_JUNCTION&&nodes.count==1);
 // Right/left from exterior. Motor that reverses must have zero duty for >=100 ms.
 for(bool left:{false,true}){p=make({13,uint8_t(left?12:14)});p.exterior=p.dynamic=p.turnTest=true;p.settings.dynamicCenterMs=300;assert(!valid(p));p.settings.dynamic90L=p.settings.dynamic90R=650;assert(go(p));settled();feed(7,20);feed(2,300);assert(route.phase==MissionRoute::TURN&&pins[STBY]);auto start=clockUs;int64_t zero=-1,rev=-1;bool old=left?st.reverseB:st.reverseA;for(int i=0;i<65;i++){feed(0,10);auto applied=left?st.appliedB:st.appliedA;auto other=left?st.appliedA:st.appliedB;auto direction=left?st.reverseB:st.reverseA;if(!applied&&zero<0)zero=clockUs;if(direction!=old&&rev<0){rev=clockUs;assert(zero>=0&&rev-zero>=100000);}if(active.load())assert(other>0&&pins[STBY]);}assert(clockUs-start==650000&&rev>0&&st.result==ROUTE_TURN_TEST_DONE&&!pins[STBY]&&nodes.count==0);}
 // Dynamic 180 calibration from interior after one straight segment, both directions.
 for(bool left:{false,true}){p=make({13,9,13});p.dynamic=p.turnTest=true;p.left180=left;p.settings.dynamicCenterMs=300;p.settings.dynamic180L=p.settings.dynamic180R=1000;assert(go(p));feed(7,200);feed(2,350);feed(7,30);assert(route.phase==CENTER&&nodes.count==1);feed(2,300);assert(route.phase==MissionRoute::TURN);feed(0,1000);assert(st.result==ROUTE_TURN_TEST_DONE&&!pins[STBY]);}
 // Dynamic route, not test: stationary readquisition and compensated resume.
 p=make({13,14});p.dynamic=p.exterior=true;p.settings.dynamicCenterMs=300;p.settings.dynamic90R=650;assert(go(p));settled();feed(7,20);feed(2,300);feed(0,650);assert(route.phase==AFTER_TURN&&!pins[STBY]);feed(0,100);feed(2,150);assert(route.phase==FOLLOW);feed(2,200);assert(st.appliedA>routeCounts(30)||st.appliedB>routeCounts(30));feed(2,300);feed(7,30);assert(st.result==LINE_JUNCTION&&nodes.count==1);
 std::cout<<"PASS V182: static boost, approach probe settled/unsettled, no duplicate samples, border validation, safety/deadline, dynamic center, straight first node excluded, both 90 and 180 test directions, 100ms polarity dwell, readquisition and restart. Host PWM commands only.\n";
}
