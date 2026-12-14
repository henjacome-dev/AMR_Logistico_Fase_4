// Reutiliza el banco host original. No sustituye ensayos físicos ni compilación Arduino.
#define main original_main
#include "test_rc25.cpp"
#undef main
static Plan baseline(){auto p=make();p.settings.hybridStopCenter=550;p.settings.turn90L=p.settings.turn90R=600;p.settings.acquireMax=2000;p.fuzzyStopMm=120;return p;}
static void center550(){auto p=baseline();onStraight(p,3);feed(7,200);feed(2,650);feed(7,20);assert(route.phase==CENTER);auto at=route.at;feed(7,50);assert(route.centerSettled);until(BEFORE_TURN,5);assert(route.at-at==550&&!pins[STBY]);}
static void toAcq550(){center550();until(TURN,3);feed(3,150);assert(!has(73));feed(6,40);assert(has(73));until(AFTER_TURN,2);until(ACQUIRE,7);assert(!pins[STBY]);}
int main(){assert(init());
  for(int initial:{3,6}){AdtTiming::Departure d;assert(!d.sample(initial,false));assert(!d.sample(initial,true));int opposite=initial==3?6:3;assert(!d.sample(opposite,true));assert(d.sample(opposite,true));}
  {AdtTiming::Departure d;assert(!d.sample(3,false));assert(!d.sample(5,true));assert(d.sample(5,true));}
  {AdtTiming::Departure d;assert(!d.sample(5,false));for(int i=0;i<10;i++)assert(!d.sample(5,true));}
  {AdtTiming::Departure d;for(int i=0;i<10;i++)assert(!d.sample(2,true));}
  toAcq550();feed(7,110);assert(route.acquireDriving&&has(91)&&!has(93));assert(route.index==2&&nodes.count==2);feed(7,100);until(MissionRoute::FOLLOW,2);assert(has(93)&&route.turns==1&&route.index==2&&nodes.count==2);
  toAcq550();feed(7,500);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]&&!has(93));
  toAcq550();feed(7,110);x.frontCbfMm=110;tick(7);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);
  toAcq550();feed(4,1600);assert(active.load()&&route.phase==ACQUIRE&&!has(93));until(MissionRoute::FOLLOW,2,390);assert(has(93));
  toAcq550();feed(4,2000);assert(st.result==ROUTE_ACQUIRE_FAIL&&!pins[STBY]);
  std::cout<<"PASS TRANSFERENCIA: centrado 550 con 101, salida 111 acotada, CBF, evidencia cruzada y adquisicion 2000\n";
}
