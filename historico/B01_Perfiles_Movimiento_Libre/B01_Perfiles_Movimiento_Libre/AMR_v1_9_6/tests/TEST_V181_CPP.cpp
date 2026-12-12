#include "MotorBench.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
static LineFollower::Sample raw;static uint32_t seq=0;
static LineFollower::Sample reader(){return LineFollower::openSpace(raw);}
static void feed(uint8_t bits,uint32_t ms){raw.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;raw.irSeq=++seq;if(t%100==0)heartbeat(1);checkLocked(clockUs);}}
static MissionRoute::Plan make(){MissionRoute::Plan p;p.heading=1;p.size=2;p.points[0]=13;p.points[1]=9;p.settings.centerMs=400;p.openSpace=true;return p;}
static bool go(){stop(MANUAL);raw={7,true,false,0,++seq,false,false,0,0};raw.frontEcho=raw.leftEcho=raw.rightEcho=EchoState::NO_ECHO;raw.frontLastMm=raw.leftLastMm=raw.rightLastMm=500;auto p=make();auto cfg=NavProfile::factory(1);return startLoc(1,routeCounts(cfg.launchD),routeCounts(cfg.launchI),true,false,true,51,20,true,200,cfg.duration,false,reader,25,1,true,false,false,&cfg,1,1,&p);}
static void until(MissionRoute::Phase phase,uint8_t bits){for(int i=0;i<400&&route.phase!=phase&&active.load();i++)feed(bits,10);assert(route.phase==phase);}
static void reach(MissionRoute::Phase ph){assert(go());if(ph>=MissionRoute::CENTER)until(MissionRoute::CENTER,7);if(ph>=MissionRoute::BEFORE_TURN)until(MissionRoute::BEFORE_TURN,2);if(ph>=MissionRoute::TURN)until(MissionRoute::TURN,2);if(ph>=MissionRoute::AFTER_TURN)until(MissionRoute::AFTER_TURN,0);if(ph>=MissionRoute::ACQUIRE)until(MissionRoute::ACQUIRE,0);}
int main(){using namespace EchoState;assert(init());
 assert(classify(0,false,false,false)==NO_ECHO);assert(classify(0,false,false,true)==FAULT);assert(classify(0,false,true,true)==FAULT);assert(classify(0,false,true,false)==FAULT);assert(classify(38000,true,true,false)==NO_ECHO);assert(classify(46000,true,true,false)==FAULT);assert(classify(10,true,true,false)==FAULT);assert(classify(1000,true,true,false)==VALID);assert(classify(23000,true,true,false)==VALID);assert(freshStatus(NO_ECHO,1,350,true)==NO_ECHO&&freshStatus(NO_ECHO,1,351,true)==STALE&&freshStatus(NO_ECHO,0,0,true)==STALE&&freshStatus(NO_ECHO,1,0,false)==STALE);
 for(auto ph:{MissionRoute::BEFORE_CENTER,MissionRoute::CENTER,MissionRoute::BEFORE_TURN,MissionRoute::TURN,MissionRoute::AFTER_TURN,MissionRoute::ACQUIRE}){
  reach(ph);raw.frontEcho=VALID;raw.frontMm=190;raw.frontFresh=true;feed(2,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
  reach(ph);raw.frontLastMm=190;feed(2,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
  reach(ph);raw.leftEcho=FAULT;feed(2,10);assert(st.result==ROUTE_SIDE_BLOCKED&&!pins[STBY]);
  reach(ph);raw.rightEcho=STALE;feed(2,10);assert(st.result==ROUTE_SIDE_BLOCKED&&!pins[STBY]);
  reach(ph);raw.frontEcho=STALE;feed(2,10);assert(st.result==LINE_STALE&&!pins[STBY]);
  reach(ph);raw.frontAgeMs=351;feed(2,10);assert(st.result==LINE_STALE&&!pins[STBY]);
 }
 reach(MissionRoute::ACQUIRE);until(MissionRoute::FOLLOW,2);feed(2,300);feed(7,30);assert(st.result==LINE_JUNCTION&&!pins[STBY]&&route.turns==1&&nodes.count==1);
 reach(MissionRoute::ACQUIRE);until(MissionRoute::FOLLOW,2);raw.frontEcho=VALID;raw.frontFresh=true;raw.frontMm=150;feed(2,20);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
 std::cout<<"PASS V181: echo classification, 36 maneuver safety checks, full OPEN route, valid obstacle during follow.\n";
}
