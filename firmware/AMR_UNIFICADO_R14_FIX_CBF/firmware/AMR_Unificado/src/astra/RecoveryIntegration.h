// Unidad privada astra / RecoveryIntegration.h
// Included inside MotorBench namespace, after routeDrive/routePivotWheel.
static NavProfile::Config fuzzyProfiles[3];
static bool fuzzyMode(){return route.enabled&&route.plan.fuzzyAlpha10!=0;}
static uint16_t fuzzyLimit(){return fuzzyMode()?route.plan.fuzzyStopMm:missionConfig.frontMm;}
// CBF uses the same sample, base and mode as filteredUS[0].
// Legacy missions retain the original raw guard; approved open-space no-echo
// keeps its existing internal sentinel, never recorded as a measured distance.
static uint16_t fuzzyFrontMm(){
 if(!fuzzyMode())return lastLine.frontMm;
 if(lastLine.frontEcho==EchoState::VALID)return lastLine.frontCbfMm;
 if((lastLine.frontEcho==EchoState::NO_ECHO||lastLine.frontEcho==EchoState::FAULT)&&lastLine.frontFresh&&lastLine.frontAgeMs<=missionConfig.usAge)return 4001;
 return 0;
}
static void fuzzyRecord(){
 if(!fuzzyMode())return;
 auto& f=route.fuzzy;
 f.filteredMm=0;
 if(lastLine.frontEcho==EchoState::VALID&&lastLine.frontFresh&&lastLine.frontMm>=20){
  if(!f.minRawMm||lastLine.frontMm<f.minRawMm)f.minRawMm=lastLine.frontMm;
  f.filteredMm=lastLine.frontCbfMm;
  if(f.filteredMm&&(!f.minCbfMm||f.filteredMm<f.minCbfMm))f.minCbfMm=f.filteredMm;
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
  // CBF already uses min(current normalized sample, moving average).
  if(lastLine.frontEcho==EchoState::VALID){if(lastLine.frontCbfMm<=325.0f*route.plan.fuzzyAlpha10/10.0f)cap=1;else if(lastLine.frontCbfMm<=625.0f*route.plan.fuzzyAlpha10/10.0f&&cap>2)cap=2;}
  const uint8_t p=ObstacleV2::select(f.profile,f.requested,cap,d,route.plan.fuzzyAlpha10);
  if(f.profile!=p)++f.changes;f.profile=p;f.lastSeq=lastLine.frontSeq;f.seen=true;
 }
 return true;
}
// RC16: revalidate a previously confirmed segment while stopped. A stable
// 010 establishes alignment, not absolute location: only accept an existing
// clean departure or RC13's explicitly recoverable line-loss latch.
static bool recoveryRecheckEligible(){
 if(!route.originConfirmed||route.index+1>=route.plan.size||!nodes.trackSeen||
    nodes.junctionRun||nodes.entryPending||nodes.entryAmbiguous||nodes.exitAmbiguous)return false;
 if(nodes.phase==NodeTracker::RECOVERY_ALIGN)
  return nodes.checkpointTransient&&nodes.positionUncertain&&route.uncertain;
 return nodes.phase==NodeTracker::ALIGN&&nodes.exiting&&
  !nodes.positionUncertain&&!route.uncertain;
}
// RC21: same valid tracking alphabet as the original follower.
// A powered search still needs centered confirmation.
static bool recoveryStoppedTrack(uint8_t b){
 return MissionRoute::adtTrack(b)&&(!nodes.recoverySearched||b==2);
}
static void recoveryObserveStoppedIR(uint32_t ms){
 auto& f=route.fuzzy;
 if(!recoveryStoppedTrack(lastLine.bits)){f.settleRun=0;f.irSeen=true;f.irSeq=lastLine.irSeq;return;}
 if(f.irSeen&&f.irSeq==lastLine.irSeq)return;
 f.irSeen=true;f.irSeq=lastLine.irSeq;
 if(!f.settleRun)route.centerAt=ms;
 if(f.settleRun<255)++f.settleRun;
}
static bool recoveryRevalidateStoppedPose(uint32_t ms){
 auto& f=route.fuzzy;
 if(f.canReturn)return true; // Original authorization remains unchanged.
 if(!recoveryRecheckEligible()||!recoveryStoppedTrack(lastLine.bits)||f.settleRun<3||ms-route.centerAt<100)return false;
 // Finish the same alignment transition as RC13, with no extra node count.
 // Called only on a conclusive evaluation, while both motors are stopped.
 if(st.appliedA||st.appliedB||st.targetA||st.targetB)return false;
 nodes.phase=NodeTracker::FOLLOW;nodes.exiting=false;nodes.badRun=nodes.junctionRun=0;
 nodes.lastBad=255;nodes.lastSide=nodes.searchSide=0;NodeTracker::resetCenter(nodes);
 nodes.trackSeen=true;nodes.trackAt=ms;nodes.seqSeen=false;
 nodes.positionUncertain=false;route.uncertain=false;nodes.checkpointTransient=false;
 f.canReturn=true;return true;
}
static bool fuzzyStartObstacle(int64_t now,uint32_t ms){
 auto& f=route.fuzzy;++f.stops;
 f.canReturn=route.originConfirmed&&!route.uncertain&&!nodes.positionUncertain&&!nodes.exiting&&nodes.phase==NodeTracker::FOLLOW&&nodes.trackSeen&&!nodes.junctionRun&&!nodes.entryPending&&MissionRoute::adtTrack(lastLine.bits)&&route.index+1<route.plan.size;
 f.blockedNode=255;f.checkpoint=false;f.settleRun=0;f.irSeen=false;f.eval.begin(ms);f.eval.step(ms,lastLine.frontSeq,lastLine.frontFresh&&lastLine.frontEcho==EchoState::VALID,lastLine.frontCbfMm,fuzzyLimit());
 if(!routeCoast(now))return false;
 routePhase(MissionRoute::OBSTACLE_CONFIRM,ms);return true;
}
// RC7: use the original saved MEDIUM commands, without offsets or floors.
// Reverse tracking swaps the original left/right magnitudes; forward centering
// uses the saved crossing matrix. Straight is 35/35 as saved in profile 2.
static bool recoveryMediumTargets(uint8_t bits,bool reverse){
 uint32_t i=fuzzyProfiles[1].follow2I,d=fuzzyProfiles[1].follow2D;
 if(bits!=7){
  if(!MissionRoute::adtTrack(bits))return false;
  const auto c=NavProfile::command(fuzzyProfiles[1],bits,reverse?0:1);
  if(c.decision!=LineFollower::TRACK)return false;
  i=reverse?c.right:c.left;d=reverse?c.left:c.right;
 }
 st.targetA=routeCounts(d);st.targetB=routeCounts(i);return true;
}
// RC19: preserve the saved MEDIUM matrix from the first reverse command.
static bool recoveryReverseDrive(int64_t now){
 if(!recoveryMediumTargets(lastLine.bits,true)){stopLocked(ROUTE_UNCERTAIN);return false;}
 return routeDrive(now,st.targetA,st.targetB,false,true);
}
// No powered motion on 000. The episode deadline starts at the first loss,
// and is not reset by a repeated dropout or a brief valid sample.
static void recoveryReverseTrackTick(int64_t now,uint32_t ms){
 using namespace MissionRoute;auto& f=route.fuzzy;
 if(f.reverseMs>=ObstacleV2::REVERSE_MAX_MS){stopLocked(ROUTE_UNCERTAIN);return;}
 if(f.reverseRecovering&&ms-f.reverseLossAt>=700){stopLocked(LINE_LOST);return;}
 const uint8_t b=lastLine.bits;
 if(b==7){
  if(f.reverseMs<100||f.reverseRecovering){stopLocked(ROUTE_UNCERTAIN);return;}
  if(!routeCoast(now))return;f.settleRun=0;f.irSeen=false;f.centerFrontSeq=lastLine.frontSeq;routePhase(REVERSE_SETTLE,ms);return;
 }
 if(b==0){
  if(!f.reverseRecovering){f.reverseRecovering=true;f.reverseLossAt=ms;}
  if(!f.reversePaused){if(!routeCoast(now))return;f.reversePaused=true;f.reversePauseAt=ms;}
  f.reversePrecision=true;f.reverseRun=0;f.reverseSeen=true;f.reverseSeq=lastLine.irSeq;return;
 }
 if(!adtTrack(b)){stopLocked(LINE_LOST);return;}
 if(f.reverseRecovering){
  if(!f.reverseSeen||f.reverseSeq!=lastLine.irSeq){
   f.reverseSeen=true;f.reverseSeq=lastLine.irSeq;
   if(!f.reverseRun)f.reverseValidAt=ms;
   if(f.reverseRun<255)++f.reverseRun;
  }
  if(f.reversePaused){
   if(f.reverseRun<3||ms-f.reverseValidAt<100||!routePauseReady(now,ms-f.reversePauseAt,100))return;
   if(!recoveryReverseDrive(now))return;
   f.reversePaused=false;f.reverseRun=0;return;
  }
  if(f.reverseRun>=3&&ms-f.reverseValidAt>=150)f.reverseRecovering=false;
 }
 if(!recoveryMediumTargets(b,true)){stopLocked(ROUTE_UNCERTAIN);return;}
 // Keep calibrated symmetric boost only on an uninterrupted centered start.
 // Once off-center, use the existing differential precision ramp (no boost).
 if(b!=2)f.reversePrecision=true;
 if(f.reversePrecision)routeDynamicWheel(now);
 else routeSoft(now,routeCounts(55),routeCounts(55),100);
}
// A fresh NO_ECHO is a far input in supervised open-space operation, not a measurement.
static bool recoveryFrontAvailable(){
 return lastLine.frontFresh&&lastLine.frontAgeMs<=missionConfig.usAge&&
  (lastLine.frontEcho==EchoState::NO_ECHO||lastLine.frontEcho==EchoState::FAULT||(lastLine.frontEcho==EchoState::VALID&&lastLine.frontCbfMm>0));
}
static void fuzzyRecoveryTick(int64_t now,uint32_t ms){
 using namespace MissionRoute;auto& f=route.fuzzy;
 // IR and acquisition fault are checked separately; no reverse on an unverified pose.
 if(!lastLine.irFresh||lastLine.irAgeMs>missionConfig.irAge||lastLine.bits>7){stopLocked(LINE_STALE);return;}
 if(route.phase==OBSTACLE_CONFIRM){
  f.evalMs=ms-route.at;
  recoveryObserveStoppedIR(ms);
  const bool valid=recoveryFrontAvailable()&&lastLine.frontEcho!=EchoState::FAULT;
  auto verdict=f.eval.step(ms,lastLine.frontSeq,valid,fuzzyFrontMm(),fuzzyLimit());
  if(verdict==ObstacleV2::PENDING)return;
  if(verdict==ObstacleV2::CLEARED||verdict==ObstacleV2::PERSISTENT)recoveryRevalidateStoppedPose(ms);
  if(verdict==ObstacleV2::CLEARED){
   if(!f.canReturn||!adtTrack(lastLine.bits)){stopLocked(ROUTE_UNCERTAIN);return;}
   ++f.clears;nodes.lastNodeMs+=ms-route.at;nodes.trackAt=ms;nodes.seqSeen=false;f.profile=1;f.seen=false;lastLineUs=now;routePhase(FOLLOW,ms);return;
  }
  if(verdict!=ObstacleV2::PERSISTENT||!f.canReturn||!route.plan.reverseAllowed||!adtTrack(lastLine.bits)){stopLocked(LINE_OBSTACLE);return;}
  f.blockedNode=route.plan.points[route.index+1];
  if(f.blockedNode==route.plan.points[route.plan.size-1]){stopLocked(LINE_OBSTACLE);return;}
  if(!recoveryReverseDrive(now))return;
  f.reversePrecision=lastLine.bits!=2;f.reverseRecovering=f.reversePaused=f.reverseSeen=false;f.reverseRun=0;
  f.reverseStart=ms;f.settleRun=0;f.irSeen=false;routePhase(REVERSE_TRACK,ms);return;
 }
 if(route.phase==REVERSE_TRACK||route.phase==REVERSE_SETTLE)f.reverseMs=ms-f.reverseStart;
 // Rearward motion is supervised by fresh IR and the existing watchdog;
 // forward ultrasound does not measure the rear corridor.
 if(route.phase==REVERSE_TRACK){recoveryReverseTrackTick(now,ms);return;}
 if(route.phase==REVERSE_SETTLE){
  if(ms-route.at>ObstacleV2::SETTLE_MAX_MS){stopLocked(ROUTE_UNCERTAIN);return;}
  // Stopped: wait for fresh continuous 111; do not move on 000 or 101.
  if(lastLine.bits!=7){f.settleRun=0;f.irSeen=true;f.irSeq=lastLine.irSeq;return;}
  if(!f.irSeen||f.irSeq!=lastLine.irSeq){f.irSeen=true;f.irSeq=lastLine.irSeq;if(!f.settleRun)route.centerAt=ms;if(f.settleRun<255)++f.settleRun;}
  if(f.settleRun>=3&&ms-route.centerAt>=100&&routePauseReady(now,ms-route.at,100)){
   // Forward centering uses the same CBF stop threshold; NO_ECHO is admitted.
   if(!recoveryFrontAvailable()){stopLocked(LINE_STALE);return;}
   if(fuzzyFrontMm()<=fuzzyLimit()){stopLocked(LINE_OBSTACLE);return;}
   if(route.plan.recoveryCenterMs<200||route.plan.recoveryCenterMs>800){stopLocked(ROUTE_UNCERTAIN);return;}
   if(!routeDrive(now,routeCounts(35),routeCounts(35),true,false))return;
   f.centerLeft=false;routePhase(REVERSE_CENTER,ms);
  }
  return;
 }
 if(route.phase==REVERSE_CENTER||route.phase==REVERSE_CENTER_SETTLE){
  if(!recoveryFrontAvailable()){stopLocked(LINE_STALE);return;}
  if(fuzzyFrontMm()<=fuzzyLimit()){stopLocked(LINE_OBSTACLE);return;}
  if(route.phase==REVERSE_CENTER&&lastLine.bits!=7&&!adtTrack(lastLine.bits)){stopLocked(ROUTE_UNCERTAIN);return;}
  // RC8: a transient track->111 transition inside the same intersection
  // is not proof of a wrong node. Motion remains bounded; final tracking must be stable.
  if(adtTrack(lastLine.bits))f.centerLeft=true;
  if(route.phase==REVERSE_CENTER){
   if(ms-route.at>=route.plan.recoveryCenterMs){
    if(!routeCoast(now))return;f.settleRun=0;f.irSeen=false;routePhase(REVERSE_CENTER_SETTLE,ms);return;
   }
   if(!recoveryMediumTargets(lastLine.bits,false)){stopLocked(ROUTE_UNCERTAIN);return;}
   routeSoft(now,routeCounts(55),routeCounts(55),200);return;
  }
  if(ms-route.at>ObstacleV2::SETTLE_MAX_MS){stopLocked(ROUTE_UNCERTAIN);return;}
  // RC21: after the measured center interval, all five valid track
  // patterns may certify a candidate. Invalid patterns reset the run
  // while stopped, never extend the existing settlement deadline.
  if(!adtTrack(lastLine.bits)){f.settleRun=0;f.irSeen=true;f.irSeq=lastLine.irSeq;return;}
  if(!f.irSeen||f.irSeq!=lastLine.irSeq){
   f.irSeen=true;f.irSeq=lastLine.irSeq;
   if(!f.settleRun)route.centerAt=ms;
   if(f.settleRun<255)++f.settleRun;
  }
  if(f.settleRun>=3&&ms-route.centerAt>=100&&!st.appliedA&&!st.appliedB&&!st.targetA&&!st.targetB){
   // Timing and IR establish a candidate only. No odometry, no geometric proof.
   // Keep pose uncertain so legacy graph.checkpoint cannot authorize a restart.
   f.checkpoint=true;route.uncertain=true;nodes.positionUncertain=true;stopLocked(OBSTACLE_CHECKPOINT);
  }
  return;
 }
 stopLocked(ROUTE_UNCERTAIN);
}
