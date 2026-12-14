#include "MotorBench.h"
#include <cassert>
#include <iostream>
#include <cmath>
#include <vector>
#include <algorithm>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;using namespace MissionRoute;
static LineFollower::Sample x{};
static uint32_t counter=0;
static LineFollower::Sample readSim(){return x;}
static bool has(int code){
  for(unsigned i=0;i<route.events;++i)if(routeEvents[i].code==code)return true;
  return false;
}
static void tick(int bits,int dt=10,bool fresh=true){
  x.bits=bits;clockUs+=dt*1000;
  if(fresh)x.irSeq=++counter;
  ++x.frontSeq;
  if(clockUs-lastLeaseUs>=95000)heartbeat(st.id);else checkLocked(clockUs);
}
static void feed(int bits,int duration){
  for(int t=0;t<duration&&active.load();t+=10)tick(bits);
}
static void until(MissionRoute::Phase phase,int bits,int maxMs=2200){
  for(int i=0;route.phase!=phase&&active.load()&&i<maxMs;i+=10)tick(bits);
  if(route.phase!=phase)std::cerr<<"phase="<<int(route.phase)<<" expected="<<int(phase)<<" result="<<labels[st.result]<<" at "<<(clockUs-startedUs)/1000<<" ms\n";
  assert(route.phase==phase);
}
static Plan make(bool left=true,bool measure=false,bool smooth=true){
  Plan p;p.points[0]=3;p.points[1]=2;p.points[2]=1;p.points[3]=5;p.heading=WEST;
  if(!left){p.points[0]=15;p.points[1]=14;p.points[2]=13;p.points[3]=9;}
  p.size=4;p.openSpace=p.hybrid=true;p.fuzzyAlpha10=12;p.fuzzyStopMm=200;
  p.settings.adtMode=1;p.settings.pauseMs=500;p.settings.acquireMax=1500;
  p.settings.hybridStopCenter=742;p.settings.turn90R=610;p.settings.hybridCorrection=0;
  p.settings.centerBoostHold=100;p.turnTest=measure;p.smoothFollow=smooth;
  return p;
}
static bool startP(Plan p,int slot=2,uint32_t id=1){
  stop(MANUAL);x={};x.bits=p.resumeCheckpoint?2:7;x.irFresh=x.frontFresh=x.leftFresh=x.rightFresh=true;
  x.frontMm=x.frontCbfMm=x.leftMm=x.rightMm=1000;
  x.frontEcho=x.leftEcho=x.rightEcho=EchoState::VALID;x.irSeq=++counter;
  auto low=NavProfile::factory(1),med=NavProfile::factory(2),hi=NavProfile::factory(3);
  auto c=NavProfile::factory(slot);testCentroid=17.254f;
  return startLoc(id,routeCounts(c.launchD),routeCounts(c.launchI),true,false,true,51,20,true,200,0,
     false,readSim,25,p.size-1,true,false,false,&c,slot,1,&p,false,&low,&med,&hi);
}
static void onStraight(Plan p,int slot=2){
  assert(valid(p)&&startP(p,slot));
  feed(7,300);feed(2,700);
  assert(route.phase==MissionRoute::FOLLOW&&nodes.phase==NodeTracker::FOLLOW&&!nodes.exiting);
  assert(active.load()&&!initialNodeLaunch);
}
static void reachTurn(Plan p,int slot=2){
  onStraight(p,slot);feed(7,200);feed(2,650);
  assert(nodes.count==1&&route.index==1);
  feed(7,20);assert(route.phase==CENTER&&route.index==2);auto at=route.at;
  feed(7,50);until(BEFORE_TURN,0);
  assert(route.at-at>=742&&route.at-at<752&&!pins[STBY]);
  until(TURN,3);assert(!st.appliedA&&!st.appliedB);
  assert(st.reverseA==st.reverseB&&st.reverseA==(p.points[0]==3));
}
static void toAcq(bool left,bool measure=false,int slot=2){
  auto p=make(left,measure);reachTurn(p,slot);
  auto at=route.at;feed(3,50);assert(!has(73));
  feed(0,80);assert(st.appliedA==512&&st.appliedB==563&&has(73));
  feed(0,220);assert(st.appliedA==512&&st.appliedB==512);
  until(AFTER_TURN,0);
  assert(route.at-at==(left?600:610)&&!pins[STBY]);until(ACQUIRE,left?1:4);
}
static void checkTiming(){
  for(bool left:{true,false}){
    for(int skew=0;skew<11;skew++){
      auto p=make(left);reachTurn(p);uint32_t at=route.at;
      int k=0;
      while(route.phase==TURN){
        auto a=st.appliedA,b=st.appliedB;
        tick(0,10+((k++ +skew)%4));
        if(route.phase==TURN){
          assert(st.appliedA<=a+102&&st.appliedB<=b+102);
          assert(st.appliedA<=512&&st.appliedB<=563);
        }
        assert(k<80);
      }
      assert(route.phase==AFTER_TURN&&!pins[STBY]&&route.rise.steps==6);
      auto duration=route.at-at;
      assert(duration>=(left?600:610)&&duration<(left?613:623));
    }
  }
  for(unsigned t:{560,600,640,650}){
    auto p=make(t!=650);p.settings.turn90L=p.settings.turn90R=t;
    reachTurn(p);uint32_t at=route.at;until(AFTER_TURN,0);assert(route.at-at==t);
  }
}
static void checkTurns(){
  for(int slot:{2,3})for(bool left:{false,true})for(int ir:{1,3,2,6,4}){
    toAcq(left,false,slot);
    feed(ir,110);
    assert(route.phase==ACQUIRE&&route.acquireDriving&&has(90)&&has(91)&&!has(93));
    assert(route.heading==WEST&&!route.turns);
    auto c=NavProfile::command(NavProfile::factory(2),ir,1);
    assert(st.targetA==routeCounts(c.right)&&st.targetB==routeCounts(c.left));
    feed(ir,200);
    assert(route.phase==ACQUIRE&&nodes.count==2);
    until(MissionRoute::FOLLOW,2);assert(has(93)&&route.heading==(left?SOUTH:NORTH));
    assert(nodes.count==2&&route.turns==1);feed(2,650);feed(7,30);
    assert(st.result==LINE_JUNCTION&&route.index==3&&nodes.count==3&&!pins[STBY]);
  }
  for(bool left:{false,true}){
    toAcq(left,true);feed(left?1:4,200);
    assert(st.result==ROUTE_TURN_TEST_DONE&&!pins[STBY]&&has(90)&&has(123)&&!has(91)&&!has(93));
    assert(route.index==2&&route.turns==1&&!st.appliedA&&!st.appliedB);
  }
  for(bool left:{false,true}){
    auto ct=make(left,true);ct.testCenterStop=true;ct.settings.hybridStopCenter=752;
    onStraight(ct);feed(7,200);feed(2,650);feed(7,20);assert(route.phase==CENTER);
    feed(7,50);feed(2,800);
    assert(st.result==ROUTE_CENTER_DONE&&has(121)&&!has(4)&&!has(5)&&!pins[STBY]);
    assert(!route.turns&&route.index==2&&route.heading==WEST);
    ct.turnTest=false;assert(!valid(ct));
  }
  auto p=make(true,true);p.reverseAllowed=true;assert(!valid(p));
  p=make(true,true);p.points[2]=6;assert(!valid(p));
  assert(!startP(make(true,true),3));
  reachTurn(make());feed(3,600);assert(st.result==ROUTE_ACQUIRE_FAIL&&!has(73));
  reachTurn(make());feed(2,160);tick(0);for(int i=0;i<6;i++)tick(0,10,false);
  assert(!has(73));tick(0);assert(has(73));stop(MANUAL);
  toAcq(true);feed(0,1490);assert(!pins[STBY]&&!has(90));tick(0);
  assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
  toAcq(true);feed(1,1500);assert(st.result==ROUTE_ACQUIRE_FAIL&&!route.turns&&!pins[STBY]);
  toAcq(true);tick(2);for(int i=0;i<8;++i)tick(2,10,false);
  assert(!has(90)&&!pins[STBY]);feed(2,20);assert(has(90));feed(2,160);
  for(int i=0;i<8;++i)tick(2,10,false);
  assert(!has(93));feed(2,50);assert(has(93));
  for(int ir:{0,5,7}){
    toAcq(false);feed(4,200);assert(st.appliedA&&st.appliedB);tick(ir);
    assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]&&!has(93));
  }
}
static void checkLine(){
  auto p=make();onStraight(p,3);
  assert(st.targetA==routeCounts(40));tick(3);assert(st.targetA==routeCounts(44)&&st.targetB==routeCounts(40));
  auto n=route.steering.samples;tick(3,10,false);assert(route.steering.samples==n);
  tick(2);assert(st.targetA==st.targetB);tick(6);assert(st.targetA==routeCounts(39)&&st.targetB==routeCounts(41));
  assert(route.steering.reversals==1);feed(6,150);assert(st.targetA==routeCounts(35)&&st.targetB==routeCounts(45));
  tick(4);assert(st.targetA==routeCounts(35)&&st.targetB==routeCounts(50));
  tick(1);assert(st.targetA==routeCounts(55)&&st.targetB==routeCounts(40));
  tick(2);testCentroid=11.12f;tick(2);assert(st.targetA==routeCounts(30)&&st.targetB==routeCounts(30));
  tick(0);assert(!pins[STBY]&&nodes.phase==NodeTracker::LOST_WAIT);
  onStraight(make(true,false,false));tick(3);assert(st.targetA==routeCounts(45)&&st.targetB==routeCounts(35));
  onStraight(make());tick(5);assert(!pins[STBY]);tick(5);assert(st.result==LINE_AMBIGUOUS);
  for(int slot:{1,2,3}){
    const auto cfg=NavProfile::factory(slot);auto center=NavProfile::command(cfg,2,0);
    LineDamping::Memory m; LineDamping::Stats t;
    unsigned seq=0;
    for(int i=0;i<20;i++)for(int b:{2,3,3,2,6,6,2}){
      ++seq;auto raw=NavProfile::command(cfg,b,0);
      auto out=LineDamping::update(m,t,b,seq,seq*10,center,raw,true);
      assert(out.left>=cfg.minI&&out.right>=cfg.minD);
      assert(b!=2||out.left==out.right);
    }
    assert(t.samples==140&&t.reversals==39&&t.variationOut<t.variationRaw);
    if(slot==2)std::cout<<"Synthetic MEDIUM 140 samples: differential variation "<<t.variationRaw<<" -> "<<t.variationOut<<" pp\n";
  }
}
static void checkStops(){
  reachTurn(make());x.frontCbfMm=200;tick(2);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
  reachTurn(make());x.irFresh=false;tick(2);assert(st.result==LINE_STALE&&!pins[STBY]);
  reachTurn(make());clockUs=lastLeaseUs+500000;assert(!heartbeat(st.id)&&st.result==LEASE_LOST&&!pins[STBY]);
  reachTurn(make());feed(0,20);fail=true;tick(0);assert(st.result==PWM_ERROR&&!pins[STBY]);
  fail=false;assert(init());
  toAcq(false);feed(4,200);x.frontCbfMm=190;tick(4);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
  toAcq(false);feed(4,200);stop(MANUAL);assert(st.result==MANUAL&&!pins[STBY]);
  onStraight(make());x.frontCbfMm=150;tick(2);assert(!pins[STBY]&&route.phase==OBSTACLE_CONFIRM);
  feed(2,5100);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
}
static void checkResume(){
  auto p=make();p.fuzzyStopMm=120;p.reverseAllowed=true;p.recoveryCenterMs=500;
  onStraight(p);x.frontCbfMm=100;tick(2);assert(route.phase==OBSTACLE_CONFIRM);
  feed(2,5300);assert(route.phase==REVERSE_TRACK);
  until(REVERSE_SETTLE,7);x.frontCbfMm=800;until(REVERSE_CENTER,7);
  until(REVERSE_CENTER_SETTLE,2);feed(2,200);
  assert(st.result==OBSTACLE_CHECKPOINT&&route.fuzzy.checkpoint&&!pins[STBY]);
  p.points[1]=7;p.points[2]=6;p.points[3]=5;p.blockedMask=1u<<2;p.resumeCheckpoint=1;
  assert(valid(p));p.settings.turn90L=610;assert(!startP(p,2,2));
  p.settings.turn90L=600;assert(startP(p,2,2));
  assert(route.phase==BEFORE_TURN);until(TURN,2);until(AFTER_TURN,0);until(ACQUIRE,1);
  feed(1,300);assert(route.phase==ACQUIRE&&!route.turns&&!has(93));
  until(MissionRoute::FOLLOW,2);assert(has(93)&&route.turns==1&&route.index==0&&nodes.count==0);
}
int main(){
  assert(init());checkTiming();checkTurns();checkLine();checkStops();checkResume();
  std::cout<<"PASS RC25: turns, measurement, ramps, full routes, line damping, guards and checkpoint\n";
}
