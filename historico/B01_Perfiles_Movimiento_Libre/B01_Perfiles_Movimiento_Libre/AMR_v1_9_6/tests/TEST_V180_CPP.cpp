#include "MotorBench.h"
#include "ProfileStore.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
static LineFollower::Sample sample;static uint32_t seq=0;
static LineFollower::Sample reader(){return sample;}
static void feed(uint8_t bits,uint32_t ms,bool hb=true,bool fresh=true){sample.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(hb&&t%100==0)heartbeat(1);checkLocked(clockUs);}}
static MissionRoute::Plan make(std::initializer_list<uint8_t> r,uint8_t h=0){MissionRoute::Plan p;p.heading=h;p.size=r.size();uint8_t i=0;for(auto n:r)p.points[i++]=n;p.settings.centerMs=400;return p;}
static bool go(MissionRoute::Plan p,NavProfile::Config cfg=NavProfile::factory(1)){stop(MANUAL);sample={7,true,true,500,++seq,true,true,500,500};return startLoc(1,routeCounts(cfg.launchD),routeCounts(cfg.launchI),true,false,true,51,20,true,200,cfg.duration,false,reader,25,p.centerOnly?1:p.size-1,true,false,false,&cfg,1,1,&p);}
static void node(){feed(2,300);feed(7,30);}
static void until(MissionRoute::Phase phase,uint8_t bits){for(int i=0;i<400&&route.phase!=phase&&active.load();i++)feed(bits,10);assert(route.phase==phase);}
static void turn(uint8_t d){assert(route.phase==MissionRoute::BEFORE_CENTER);until(MissionRoute::CENTER,7);until(MissionRoute::BEFORE_TURN,2);assert(!pins[STBY]);until(MissionRoute::TURN,2);bool left=MissionRoute::turnLeft(route.plan,d);assert(st.reverseA==left&&st.reverseB==left);auto start=clockUs;until(MissionRoute::AFTER_TURN,0);assert(clockUs-start==MissionRoute::turnMs(route.plan,d)*1000);assert(!pins[STBY]);until(MissionRoute::ACQUIRE,0);until(MissionRoute::FOLLOW,2);assert(!pins[STBY]&&nodes.exiting);}
int main(){assert(init());ProfileStore::load();
 for(int a=0;a<16;a++)for(int b=0;b<16;b++)for(int h=0;h<4;h++)for(bool horizontal:{true,false}){MissionRoute::Plan p;p.heading=h;p.settings.centerMs=400;bool ok=MissionRoute::deterministic(p,a,b,horizontal);assert(ok==(a!=b));if(ok){assert(MissionRoute::valid(p));assert(p.size==1+abs(a%4-b%4)+abs(a/4-b/4));assert(p.points[0]==a&&p.points[p.size-1]==b);}}
 auto p=make({13,9,10,6,5,1});assert(MissionRoute::valid(p));auto bad=make({3,4});assert(!MissionRoute::valid(bad));bad=p;bad.settings.centerMs=0;assert(!MissionRoute::valid(bad));bad=p;bad.settings.turnI=61;assert(!MissionRoute::valid(bad));assert(go(p));feed(7,200);node();assert(route.index==1&&nodes.count==1);turn(1);node();assert(nodes.count==2);turn(3);node();assert(nodes.count==3);turn(3);node();assert(nodes.count==4);turn(1);node();assert(st.result==LINE_JUNCTION&&route.phase==MissionRoute::FINISHED&&nodes.count==5&&route.turns==4&&!pins[STBY]);assert(route.events>20);MissionRoute::Event e;assert(routeEventGet(1,route.events-1,e)&&e.code==100+LINE_JUNCTION);
 // Initial turn and return to same origin (not an additional initial count).
 p=make({13,9,13},1);assert(go(p));turn(3);node();turn(2);node();assert(st.result==LINE_JUNCTION&&nodes.count==2&&route.turns==2);
 p=make({13,9,13});p.left180=true;assert(go(p));feed(7,200);node();turn(2);node();assert(st.result==LINE_JUNCTION);
 // Center-only does not count an intersection or execute a turn.
 p=make({13});p.centerOnly=true;assert(go(p));until(MissionRoute::CENTER,7);feed(2,410);assert(st.result==ROUTE_CENTER_DONE&&nodes.count==0&&!pins[STBY]);
 // Stale, front/side obstacle, STOP and lease loss in every maneuver phase.
 p=make({13,9},1);for(auto ph:{MissionRoute::BEFORE_CENTER,MissionRoute::CENTER,MissionRoute::BEFORE_TURN,MissionRoute::TURN,MissionRoute::AFTER_TURN,MissionRoute::ACQUIRE}){
  auto reach=[&]{assert(go(p));if(ph>=MissionRoute::CENTER)until(MissionRoute::CENTER,7);if(ph>=MissionRoute::BEFORE_TURN)until(MissionRoute::BEFORE_TURN,2);if(ph>=MissionRoute::TURN)until(MissionRoute::TURN,2);if(ph>=MissionRoute::AFTER_TURN)until(MissionRoute::AFTER_TURN,0);if(ph>=MissionRoute::ACQUIRE)until(MissionRoute::ACQUIRE,0);};
  reach();sample.frontMm=200;feed(2,10);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);reach();sample.leftMm=200;feed(2,10);assert(st.result==ROUTE_SIDE_BLOCKED&&!pins[STBY]);reach();sample.irFresh=false;feed(2,10);assert(st.result==LINE_STALE&&!pins[STBY]);reach();stop(MANUAL);assert(st.result==MANUAL&&!pins[STBY]);reach();clockUs+=500000;checkLocked(clockUs);assert(st.result==LEASE_LOST&&!pins[STBY]);
 }
 assert(go(p));until(MissionRoute::CENTER,7);until(MissionRoute::BEFORE_TURN,2);until(MissionRoute::TURN,2);until(MissionRoute::AFTER_TURN,0);until(MissionRoute::ACQUIRE,0);feed(2,1100,true,false);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 // No direct count from 101/111 during rotation, no duplicate node after a turn.
 assert(go(p));until(MissionRoute::CENTER,7);until(MissionRoute::BEFORE_TURN,2);until(MissionRoute::TURN,2);until(MissionRoute::AFTER_TURN,7);assert(nodes.count==0);until(MissionRoute::ACQUIRE,7);feed(7,1000);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 // Optional correction uses visible line only; stops on centered 010, never counts.
 p=make({13,9},1);p.settings.acquireMoveMs=250;assert(go(p));until(MissionRoute::CENTER,7);until(MissionRoute::BEFORE_TURN,2);until(MissionRoute::TURN,2);until(MissionRoute::AFTER_TURN,0);until(MissionRoute::ACQUIRE,0);feed(1,50);assert(route.acquireDriving&&pins[STBY]&&nodes.count==0);feed(2,20);assert(!route.acquireDriving&&!pins[STBY]);until(MissionRoute::FOLLOW,2);node();assert(st.result==LINE_JUNCTION);
 assert(go(p));until(MissionRoute::CENTER,7);until(MissionRoute::BEFORE_TURN,2);until(MissionRoute::TURN,2);until(MissionRoute::AFTER_TURN,0);until(MissionRoute::ACQUIRE,0);feed(1,40);feed(1,260,true,false);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
 // Segment and mission deadlines, no successful result on a global route timeout.
 p=make({13,9});auto c=NavProfile::factory(1);c.duration=1000;assert(go(p,c));feed(7,200);feed(2,1000);assert(st.result==ROUTE_TIMEOUT&&!pins[STBY]);c.duration=0;assert(go(p,c));feed(7,200);feed(2,15100);assert(st.result==LINE_SEGMENT_TIMEOUT&&!pins[STBY]);
 // Recovery may regain a line but cannot certify the intended branch; abort at next node.
 assert(go(p,c));feed(7,200);feed(2,300);feed(1,40);feed(0,140);assert(nodes.phase==NodeTracker::SEARCH);feed(2,180);assert(route.uncertain&&nodes.phase==NodeTracker::FOLLOW);feed(7,30);assert(st.result==ROUTE_UNCERTAIN&&!pins[STBY]);
 std::cout<<"PASS V180: 1920 route/heading/order combinations, five-edge route with four turns, origin turn, both 180 directions, centering, 30 phase safety checks, duplicate samples, no count during turn, global/segment deadlines, contextual recovery uncertainty.\n";
}
