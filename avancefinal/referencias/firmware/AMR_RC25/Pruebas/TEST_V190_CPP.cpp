#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;using namespace MissionRoute;
static LineFollower::Sample raw;static uint32_t seq=0;
static LineFollower::Sample reader(){return raw;}
static void feed(uint8_t bits,uint32_t ms){raw.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;raw.irSeq=++seq;if(t%100==0)heartbeat(1);checkLocked(clockUs);}}
static Plan make(){Plan p;p.heading=0;p.size=3;p.points[0]=13;p.points[1]=9;p.points[2]=8;p.exterior=p.hybrid=p.turnTest=p.pivot=true;p.settings.centerBoostHold=100;return p;}
static bool go(Plan p,uint8_t slot){stop(MANUAL);raw={2,true,true,500,++seq,true,true,500,500};auto c=NavProfile::factory(slot);return startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,p.size-1,false,false,false,&c,slot,1,&p);}
static void until(MissionRoute::Phase phase,uint8_t bits){for(int i=0;i<400&&route.phase!=phase&&active.load();i++)feed(bits,10);if(route.phase!=phase)std::cerr<<"phase expected="<<int(phase)<<" actual="<<int(route.phase)<<" result="<<int(st.result)<<" index="<<int(route.index)<<"\n";assert(route.phase==phase);}
static bool event(uint8_t code){for(unsigned i=0;i<route.events;i++)if(routeEvents[i].code==code)return true;return false;}
static void toTurn(uint8_t slot,uint8_t delta,bool left180=false,bool test=true){auto p=make();p.points[2]=delta==3?8:delta==1?10:13;p.left180=left180;p.turnTest=test;assert(valid(p)&&go(p,slot));feed(2,650);feed(7,20);assert(route.originConfirmed);feed(2,1500);feed(7,30);assert(route.phase==CENTER&&route.index==1);until(BEFORE_TURN,2);until(TURN,2);assert(event(80));feed(2,200);assert(st.appliedA==routeCounts(40)&&st.appliedB==routeCounts(40));assert(st.reverseA==st.reverseB);assert(st.reverseA==(delta==3||(delta==2&&left180)));}
static void branch(bool left,bool central=true){feed(left?4:1,40);feed(0,40);feed(left?1:4,40);feed(left?3:6,40);if(central)feed(2,40);}
static void settled(uint8_t bits){until(ACQUIRE,bits);feed(bits,200);assert(st.result==ROUTE_TURN_TEST_DONE);assert(!pins[STBY]);}
int main(){assert(init());static_assert(LOC_LEASE_MS==500,"watchdog unchanged");auto p=make();assert(valid(p));p.settings.pivotFinePWM=41;assert(!valid(p));p.settings.pivotFinePWM=35;p.hybrid=false;assert(!valid(p));p=make();p.settings.pivotMax=3001;assert(!valid(p));p=make();p.points[0]=12;p.points[1]=8;p.points[2]=12;p.left180=true;assert(!valid(p));p.pivot=false;assert(valid(p));
 for(uint8_t slot:{1,2,3})for(bool left:{false,true}){
  toTurn(slot,left?3:1);feed(2,500);assert(route.phase==TURN&&!event(81)); // longer than old 600ms, original line cannot finish
  branch(left);assert(route.phase==AFTER_TURN&&event(81)&&event(83)&&event(84));assert(!pins[STBY]);settled(2);assert(event(40));
  toTurn(slot,left?3:1);feed(0,40);feed(left?1:4,40);feed(left?3:6,150);assert(route.phase==AFTER_TURN);settled(left?3:6);assert(event(86));
  toTurn(slot,2,left);branch(left);assert(route.phase==TURN&&route.pivotState.branches==1&&event(82)&&!event(84));feed(2,100);assert(route.phase==TURN);branch(left);assert(route.phase==AFTER_TURN&&route.pivotState.branches==2);settled(2);
 }
 // Full route continues with forward tracking after accepted adjacent pattern; no duplicate node.
 toTurn(2,3,false,false);feed(0,40);feed(1,40);feed(3,150);until(ACQUIRE,3);feed(3,150);assert(route.phase==FOLLOW&&route.heading==WEST&&nodes.count==1);feed(2,600);assert(active.load()&&nodes.count==1);feed(7,40);assert(st.result==LINE_JUNCTION&&nodes.count==2);
 toTurn(2,3);feed(2,1500);assert(st.result==ROUTE_ACQUIRE_FAIL&&event(85)&&!pins[STBY]);
 toTurn(2,3);feed(0,40);feed(7,10);assert(active.load()&&event(88)&&!event(84));feed(7,1500);assert(st.result==ROUTE_ACQUIRE_FAIL&&event(85));
 toTurn(2,2,true);feed(0,40);feed(3,10);feed(0,10);assert(st.result==ROUTE_ACQUIRE_FAIL&&event(87));
 toTurn(2,3);branch(true);until(ACQUIRE,0);feed(0,1000);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 toTurn(2,3);raw.frontMm=190;feed(0,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
 toTurn(2,3);raw.irFresh=false;feed(0,10);assert(st.result==LINE_STALE&&!pins[STBY]);
 toTurn(2,3);raw.leftMm=100;feed(0,10);assert(st.result==ROUTE_SIDE_BLOCKED&&!pins[STBY]);
 toTurn(2,3);stop(MANUAL);assert(st.result==MANUAL&&!pins[STBY]);
 toTurn(2,3);clockUs=lastLeaseUs+500000;assert(!heartbeat(1)&&st.result==LEASE_LOST&&!pins[STBY]);
 // Exterior 90 remains the calibrated dynamic maneuver, never enters pivot.
 p=make();p.size=2;p.points[1]=12;assert(go(p,2));feed(2,650);feed(7,20);assert(route.dynamicRun);until(TURN,2);assert(!event(80));
 std::cout<<"PASS V190: 90/180 both directions and 3 profiles, branch count, initial line rejection, fine/adjacent stationary acceptance, bounded search, bounded ambiguity/partial branch fail, route resume, dynamic exit and safety.\n";
 return 0;
}
