// Unidad privada v110 / RecoveryIntegration.h
// Included inside MotorBench namespace, after routeDrive/routePivotWheel.
static NavProfile::Config fuzzyProfiles[3];
static bool fuzzyMode(){return route.enabled&&route.plan.fuzzyAlpha10!=0;}
static uint16_t fuzzyLimit(){return fuzzyMode()?route.plan.fuzzyStopMm:missionConfig.frontMm;}
static void fuzzyRecord(){
 if(!fuzzyMode())return;
 auto& f=route.fuzzy;
 if(lastLine.frontEcho==EchoState::VALID&&lastLine.frontFresh&&lastLine.frontMm>=20){
  if(!f.minRawMm||lastLine.frontMm<f.minRawMm)f.minRawMm=lastLine.frontMm;
 }
}
static bool fuzzySpeed(){
 auto& f=route.fuzzy;
 if(!fuzzyMode())return true;
 // Unknown range is not free space: conservative LOW without a synthetic distance.
 if(!lastLine.frontFresh||lastLine.frontEcho!=EchoState::VALID||lastLine.frontCbfMm==0||lastLine.frontAgeMs>missionConfig.usAge){
  if(f.profile!=1)++f.changes;f.profile=1;f.requested=1;f.filteredMm=0;f.centroid=0;f.seen=false;return true;
 }
 if(!f.seen||f.lastSeq!=lastLine.frontSeq){
  const float d=lastLine.frontCbfMm;
  if(d<=0)return false;
  f.centroid=MamdaniV2::evaluate(d,route.plan.fuzzyAlpha10);
  if(!isfinite(f.centroid)||f.centroid<8.0f||f.centroid>21.0f)return false;
  f.requested=ObstacleV2::quantize(f.centroid);
  f.filteredMm=lastLine.frontEcho==EchoState::VALID?lastLine.frontCbfMm:0;
  uint8_t cap=missionSlot;
  // Independent conservative cap on raw range: do not wait for median to decelerate.
  if(lastLine.frontEcho==EchoState::VALID){if(lastLine.frontCbfMm<=325.0f*route.plan.fuzzyAlpha10/10.0f)cap=1;else if(lastLine.frontCbfMm<=625.0f*route.plan.fuzzyAlpha10/10.0f&&cap>2)cap=2;}
  const uint8_t p=ObstacleV2::select(f.profile,f.requested,cap,d,route.plan.fuzzyAlpha10);
  if(f.profile!=p)++f.changes;f.profile=p;f.lastSeq=lastLine.frontSeq;f.seen=true;
 }
 return true;
}
static bool fuzzyStartObstacle(int64_t now,uint32_t ms){
 auto& f=route.fuzzy;++f.stops;
 f.canReturn=route.originConfirmed&&!route.uncertain&&!nodes.positionUncertain&&!nodes.exiting&&nodes.phase==NodeTracker::FOLLOW&&nodes.trackSeen&&!nodes.junctionRun&&!nodes.entryPending&&MissionRoute::adtTrack(lastLine.bits)&&route.index+1<route.plan.size;
 f.blockedNode=255;f.checkpoint=false;f.eval.begin(ms);f.eval.step(ms,lastLine.frontSeq,true,lastLine.frontCbfMm,fuzzyLimit());
 if(!routeCoast(now))return false;
 routePhase(MissionRoute::OBSTACLE_CONFIRM,ms);return true;
}
static void fuzzyRecoveryTick(int64_t now,uint32_t ms){
 using namespace MissionRoute;auto& f=route.fuzzy;
 // IR and acquisition fault are checked separately; no reverse on an unverified pose.
 if(!lastLine.irFresh||lastLine.irAgeMs>missionConfig.irAge||lastLine.bits>7){stopLocked(LINE_STALE);return;}
 if(route.phase==OBSTACLE_CONFIRM){
  f.evalMs=ms-route.at;
  const bool valid=lastLine.frontFresh&&lastLine.frontEcho==EchoState::VALID&&lastLine.frontAgeMs<=missionConfig.usAge;
  auto verdict=f.eval.step(ms,lastLine.frontSeq,valid,lastLine.frontCbfMm,fuzzyLimit());
  if(verdict==ObstacleV2::PENDING)return;
  if(verdict==ObstacleV2::CLEARED){
   if(!f.canReturn||!adtTrack(lastLine.bits)){stopLocked(ROUTE_UNCERTAIN);return;}
   ++f.clears;nodes.lastNodeMs+=ms-route.at;nodes.trackAt=ms;nodes.seqSeen=false;f.profile=1;f.seen=false;lastLineUs=now;routePhase(FOLLOW,ms);return;
  }
  if(verdict!=ObstacleV2::PERSISTENT||!f.canReturn||!route.plan.reverseAllowed||!adtTrack(lastLine.bits)||!routeCalibrationSideClear(lastLine,ms)){stopLocked(LINE_OBSTACLE);return;}
  f.blockedNode=route.plan.points[route.index+1];
  if(f.blockedNode==route.plan.points[route.plan.size-1]){stopLocked(LINE_OBSTACLE);return;}
  if(!routeDrive(now,routeCounts(30),routeCounts(30),false,true))return;
  f.reverseStart=ms;f.settleRun=0;f.irSeen=false;routePhase(REVERSE_TRACK,ms);return;
 }
 f.reverseMs=ms-f.reverseStart;
 if(lastLine.frontEcho==EchoState::FAULT||lastLine.frontEcho==EchoState::STALE||lastLine.frontEcho==EchoState::UNKNOWN||lastLine.frontAgeMs>missionConfig.usAge||!routeCalibrationSideClear(lastLine,ms)){stopLocked(LINE_STALE);return;}
 if(route.phase==REVERSE_TRACK){
  if(f.reverseMs>=ObstacleV2::REVERSE_MAX_MS){stopLocked(ROUTE_UNCERTAIN);return;}
  if(lastLine.bits==7){
   if(f.reverseMs<100){stopLocked(ROUTE_UNCERTAIN);return;}
   if(!routeCoast(now))return;f.settleRun=0;f.irSeen=false;routePhase(REVERSE_SETTLE,ms);return;
  }
  if(!adtTrack(lastLine.bits)){stopLocked(LINE_LOST);return;}
  // Experimental rearward tracking, front-mounted IR: invert steering differential.
  const uint8_t b=lastLine.bits;uint16_t i=routeCounts(30),d=routeCounts(30);
  if(b==1||b==3)d=routeCounts(b==1?25:28);else if(b==4||b==6)i=routeCounts(b==4?25:28);
  st.targetA=d;st.targetB=i;routePivotWheel(now);return;
 }
 if(route.phase==REVERSE_SETTLE){
  if(ms-route.at>ObstacleV2::SETTLE_MAX_MS||lastLine.bits!=7){stopLocked(ROUTE_UNCERTAIN);return;}
  if(!f.irSeen||f.irSeq!=lastLine.irSeq){f.irSeen=true;f.irSeq=lastLine.irSeq;if(f.settleRun<255)++f.settleRun;}
  if(f.settleRun>=3&&ms-route.at>=100){f.checkpoint=true;route.uncertain=false;nodes.positionUncertain=false;stopLocked(OBSTACLE_CHECKPOINT);}
  return;
 }
 stopLocked(ROUTE_UNCERTAIN);
}
