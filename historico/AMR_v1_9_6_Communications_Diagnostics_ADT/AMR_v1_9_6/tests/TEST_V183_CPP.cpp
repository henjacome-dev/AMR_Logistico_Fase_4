#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
using namespace MissionRoute;
static LineFollower::Sample sample;static uint32_t seq=0;
static LineFollower::Sample reader(){return sample;}
static void feed(uint8_t bits,uint32_t ms,bool hb=true,bool fresh=true){sample.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(hb&&t%100==0)heartbeat(1);checkLocked(clockUs);}}
static Plan make(std::initializer_list<uint8_t> r,uint8_t h=0){Plan p;p.heading=h;p.size=r.size();uint8_t i=0;for(auto n:r)p.points[i++]=n;return p;}
static bool go(Plan p, uint8_t slot=1){stop(MANUAL);sample={uint8_t(p.exterior?2:7),true,true,500,++seq,true,true,500,500};auto c=NavProfile::factory(slot);return startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,p.centerOnly?1:p.size-1,!p.exterior,false,false,&c,slot,1,&p);}
static void settled(){feed(2,650);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30)&&profA.phase==REGIME&&profB.phase==REGIME);}
int main(){assert(init());
 auto p=make({13});p.exterior=p.centerOnly=p.dynamic=true;p.settings.dynamicCenterMs=800;p.settings.centerBoostHold=100;
 // Replay both observed correction directions at the moment of origin confirmation.
 for(auto bits:{6,3}){assert(go(p));settled();feed(bits,100);assert(st.appliedA!=st.appliedB);feed(7,20);assert(route.phase==CENTER&&route.approachReady&&!route.approachSettled&&route.originConfirmed&&nodes.count==0&&pins[STBY]);
 bool accepted=false;for(int i=0;i<route.events;i++)if(routeEvents[i].code==63)accepted=true;assert(accepted);feed(7,30);assert(st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30));feed(2,780);assert(st.result==ROUTE_CENTER_DONE&&!pins[STBY]);}
 // Replay raw logged pairs, including non-rounded intermediate values.
 for(auto pair:{std::pair<int,int>{358,256},{358,257},{307,358}}){assert(go(p));settled();st.appliedB=pair.first;st.appliedA=pair.second;st.targetB=pair.first;st.targetA=pair.second;feed(7,20);assert(route.phase==CENTER&&route.approachReady&&!route.approachSettled);feed(2,810);assert(st.result==ROUTE_CENTER_DONE);}
 // No admission during actual boost, excessive differential, zero, reverse, paused,
 // pending reversal, unsafe target or outside LOW. Inject states before first 111.
 for(int k=0;k<8;k++){assert(go(p));settled();feed(7,10);switch(k){case 0:profA.phase=BOOST_HOLD;break;case 1:st.appliedB=routeCounts(55);break;case 2:st.appliedA=0;break;case 3:st.reverseA=false;break;case 4:drivePaused=true;break;case 5:desiredReverseA=false;break;case 6:st.targetA=routeCounts(60);break;case 7:st.appliedA=routeCounts(45);st.appliedB=routeCounts(25);break;}feed(7,10);assert(st.result==ROUTE_UNCERTAIN&&!pins[STBY]);}
 assert(go(p));feed(7,20);assert(st.result==ROUTE_UNCERTAIN&&!pins[STBY]);
 // Corrected approach does not override obstacle, stale data or watchdog.
 for(int k=0;k<4;k++){assert(go(p));settled();feed(6,100);feed(7,10);if(k==0)sample.frontMm=200;if(k==1)sample.leftMm=200;if(k==2)sample.irFresh=false;feed(7,k==3?600:10,k!=3);assert(!active.load()&&!pins[STBY]);assert(st.result==(k==0?LINE_OBSTACLE:k==1?ROUTE_SIDE_BLOCKED:k==2?LINE_STALE:LEASE_LOST));}
 // An exterior straight mission accepts the same valid correction without counting origin.
 p=make({13,9});p.exterior=true;p.settings.centerBoostHold=100;assert(go(p));settled();feed(6,100);feed(7,20);assert(route.phase==FOLLOW&&route.approachReady&&nodes.count==0);stop(MANUAL);
 std::cout<<"PASS V183: corrected entry both directions, raw logged PWM pairs, bounded guard, unsafe states rejected, safety and origin count. Host only.\n";
}
