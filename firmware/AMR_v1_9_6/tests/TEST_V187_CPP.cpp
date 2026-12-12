#include "MotorBench.h"
#include "NavWire.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
using namespace MissionRoute;
static LineFollower::Sample raw;static uint32_t seq=0;
static LineFollower::Sample reader(){return raw;}
static void feed(uint8_t bits,uint32_t ms){raw.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;raw.irSeq=++seq;if(t%100==0)heartbeat(1);checkLocked(clockUs);}}
static void go(){stop(MANUAL);raw={2,true,true,500,++seq,true,true,500,500};raw.frontEcho=raw.leftEcho=raw.rightEcho=EchoState::VALID;raw.frontLastMm=raw.leftLastMm=raw.rightLastMm=500;Plan p;p.heading=0;p.size=3;p.points[0]=13;p.points[1]=9;p.points[2]=8;p.exterior=p.hybrid=p.turnTest=true;p.settings.centerBoostHold=100;auto c=NavProfile::factory(2);assert(startLoc(1,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,c.duration,false,reader,25,p.size-1,false,false,false,&c,2,1,&p));assert(!route.failure.captured);feed(2,650);feed(7,20);feed(2,1500);feed(7,30);assert(route.phase==CENTER);}
static void stale(uint16_t mask){feed(raw.bits,10);assert(st.result==LINE_STALE&&!pins[STBY]);auto f=combined().missionRoute.failure;assert(f.captured&&f.evaluated&&f.result==LINE_STALE&&f.phase==CENTER&&f.node==9);assert(f.causes==mask);assert(f.sample.frontAgeMs==raw.frontAgeMs&&f.sample.irAgeMs==raw.irAgeMs&&f.sample.frontEcho==raw.frontEcho);assert(f.sample.irSeq==raw.irSeq&&f.irLimitMs==100&&f.usLimitMs==350);auto before=f.sample.irSeq;raw.frontAgeMs=0;raw.frontEcho=EchoState::VALID;raw.frontFresh=true;raw.irAgeMs=0;raw.irFresh=true;feed(2,20);assert(combined().missionRoute.failure.sample.irSeq==before);assert(!heartbeat(1));}
int main(){assert(init());static_assert(LOC_LEASE_MS==500,"Do not extend safety lease");
 go();raw.irAgeMs=101;raw.irFresh=false;stale(IR_AGE|IR_INVALID);
 go();raw.irFresh=false;stale(IR_INVALID);
 go();raw.frontEcho=EchoState::FAULT;raw.frontFresh=false;stale(FRONT_INVALID|FRONT_FAULT);
 go();raw.frontEcho=EchoState::STALE;raw.frontAgeMs=351;raw.frontFresh=false;stale(FRONT_AGE|FRONT_INVALID|FRONT_STALE);
 go();raw.frontEcho=EchoState::NO_ECHO;raw.frontFresh=false;stale(FRONT_INVALID|FRONT_NO_ECHO);
 go();raw.frontEcho=EchoState::NO_ECHO;raw.frontFresh=true;feed(2,10);assert(active.load()); // OPEN accepted sample remains accepted
 raw.leftEcho=EchoState::FAULT;raw.leftFresh=false;feed(2,10);assert(st.result==ROUTE_SIDE_BLOCKED&&route.failure.sample.leftEcho==EchoState::FAULT&&!pins[STBY]);
 go();raw.irAgeMs=100;raw.frontAgeMs=350;feed(2,10);assert(active.load());raw.irAgeMs=0;raw.frontAgeMs=0;clockUs=lastLeaseUs+500000;assert(!heartbeat(1));assert(st.result==LEASE_LOST&&!pins[STBY]);assert(route.failure.leaseAgeMs==500&&!route.failure.evaluated);assert(!heartbeat(1));
 go();stop(MANUAL);assert(st.result==MANUAL&&!pins[STBY]&&route.failure.captured);
 NavWire::Lease l;uint8_t c=255;l.begin(2,3,100,true);assert(l.eligible(2,3,1)&&!l.eligible(3,3,1));l.accept(1,120);l.requestStatus();l.requestStatus();assert(l.takeStatus(c)&&c==2&&!l.takeStatus(c));l.requestStatus();l.release();assert(!l.takeStatus(c));l.begin(5,4,140);assert(!l.routeMode&&!l.eligible(2,3,2));l.requestStatus();assert(!l.takeStatus(c));
 std::cout<<"PASS V187: exact fault snapshots, age boundaries, front fault/no echo/stale, side protection, 500ms expiry, no resurrection, STOP, coalesced route status.\n";
}
