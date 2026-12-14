// Este programa compila tanto con RC24 como con RC25. Los tiempos son simulados.
#include "MotorBench.h"
#include <cassert>
#include <iostream>
#include <algorithm>
#include <vector>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
using namespace MissionRoute;
static LineFollower::Sample sample{};
static LineFollower::Sample rd(){return sample;}
static void step(int bits,int us){
  sample.bits=bits;clockUs+=us;sample.irSeq++;sample.frontSeq++;
  if(clockUs-lastLeaseUs>=95000)heartbeat(st.id);else checkLocked(clockUs);
}
static int run(unsigned seed,bool uniform){
  stop(MANUAL);sample.bits=7;sample.frontMm=sample.frontCbfMm=800;
  sample.frontEcho=EchoState::VALID;sample.frontFresh=sample.irFresh=true;
  Plan p;p.points[0]=3;p.points[1]=2;p.points[2]=6;p.heading=WEST;p.size=3;
  p.hybrid=p.openSpace=true;p.fuzzyAlpha10=12;p.fuzzyStopMm=200;
  p.settings.adtMode=1;p.settings.acquireMax=1500;p.settings.hybridStopCenter=742;p.settings.pauseMs=500;
  auto lo=NavProfile::factory(1),md=NavProfile::factory(2),hi=NavProfile::factory(3);
  assert(startLoc(1,358,358,true,false,true,51,20,true,200,0,false,rd,25,2,true,false,false,&md,2,1,&p,false,&lo,&md,&hi));
  for(int i=0;i<100;i++)step(i<30?7:2,10000);
  for(int i=0;i<160&&route.phase!=TURN;i++)step(i<20?7:3,10000);
  assert(route.phase==TURN);
  int64_t began=clockUs;int peak=0;
  while(route.phase==TURN){
    seed=1664525u*seed+1013904223u;
    step(0,uniform?10000:9500+int(seed%1001u));
    if(!peak&&st.appliedB==563&&st.appliedA==512)peak=int((clockUs-began)/1000);
  }
  assert(peak>0&&route.phase==AFTER_TURN&&!pins[STBY]);
  return peak;
}
int main(){
  assert(init());assert(run(1,true)==130);std::vector<int> a;
  for(unsigned i=1;i<=500;i++)a.push_back(run(i,false));
  std::sort(a.begin(),a.end());
  std::cout<<"500 secuencias simuladas. Tiempo al pico en ms (min, mediana, max): "<<a.front()<<", "<<(a[249]+a[250])/2.<<", "<<a.back()<<"\n";
}
