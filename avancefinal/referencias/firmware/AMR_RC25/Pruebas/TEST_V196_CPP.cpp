#define main previous_v190_main
#include "TEST_V190_CPP.cpp"
#undef main
#include "NavWire.h"
int main(){
 using D=NavWire::HeartbeatDiag;
 NavWire::Lease l;l.begin(1,42,100,true);auto& d=l.diag;
 d.poll(0xffffff00u,0);d.poll(0x100u,1);assert(d.pollGapMax==512);
 d.poll(600000u,601);assert(d.pollGapMax==599744&&d.pollGapAt==601);
 d.mutex(400,1);d.mutex(550000,601);assert(d.mutexMax==550000&&d.mutexAt==601);
 for(unsigned i=1;i<=80;i++){d.rx(i*95,i,D::ACCEPTED);l.accept(i,100+i*95);d.ack(i*95,i,true);}
 d.rx(8200,81,D::MOTOR_REJECT);d.rx(8201,0,D::MALFORMED);d.ack(8202,81,false);
 assert(d.received==82&&d.denied==2&&d.malformed==1&&d.ackSent==80&&d.ackFailed==1);
 assert(d.count()==64&&d.total==83&&d.at(0).seq==20&&d.at(63).outcome==D::ACK_FAILED);
 d.finish(8106,506,8210);d.poll(3000000,3000);d.mutex(1000000,3000);assert(d.finished&&d.terminalMs==8106&&d.terminalLeaseAge==506&&d.observedStopMs==8210&&d.mutexMax==550000&&d.pollGapAt==601);
 l.release();assert(d.total==83);l.begin(2,43,10000,true);assert(d.tracking&&!d.finished&&!d.total&&!d.pollGapMax&&!d.mutexMax);
 // Actual event logger: 512 slots, no memory overrun, final event preserved.
 assert(init());auto p=make();assert(go(p,2));route.events=0;route.eventsTruncated=false;
 static_assert(MissionRoute::EVENT_CAP==512,"capacity");for(unsigned i=0;i<512;i++)routeEvent(i,70);assert(route.events==512&&!route.eventsTruncated&&routeEvents[511].ms==511);
 routeEvent(512,70);assert(route.eventsTruncated&&routeEvents[511].ms==511);routeEvent(513,104);assert(route.events==512&&routeEvents[511].code==104&&routeEvents[511].ms==513);
 stop(MANUAL);std::cout<<"PASS V196: session timing wrap, mutex/poll gap, ring chronology, outcome counters, terminal freeze, new-session reset, 512 route events and terminal preservation.\n";
}
