// Unidad privada astra / NodeTracker.h
#pragma once
#include "LineFollower.h"
#include "NavProfile.h"
namespace NodeTracker {
constexpr uint8_t MAX_NODES=3, REARM_SAMPLES=3, MAX_RECOVERIES=2;
constexpr uint32_t EXIT_TIMEOUT_MS=1500, MIN_EXIT_MS=150, ALIGN_MS=100, EXIT_101_MS=120;
constexpr uint32_t RECOVERY_MAX_MS=700, PAUSE_MS=100, SEARCH_MS=350, RECENT_MS=400;
constexpr uint16_t SIDE_STOP_MM=200;
constexpr uint32_t ENTRY_101_MS=120, EXP_CONFIRM_MS=60, EXP_EXIT_MS=200;
constexpr uint8_t EXP_CONFIRM_SAMPLES=4;
// Nominal 45 cm segment travel, not odometry. Broad temporal gate for entry 101.
inline uint32_t segmentMs(uint8_t base){return base==50?1966:base==40?2613:3000;}
inline bool experimentalAllowed(uint8_t base){return base==40||base==50;}
// FOLLOW, EXIT and ARRIVED retain their old numeric values.
enum Phase : uint8_t { FOLLOW, EXIT, ARRIVED, ALIGN, LOST_WAIT, SEARCH, RECOVERY_ALIGN, NODE_CANDIDATE };
enum Outcome : uint8_t { APPLY, HOLD, DONE, LOST, AMBIGUOUS, TIMEOUT, PAUSE, RECOVERY_TIMEOUT, RECOVERY_UNCERTAIN, RECOVERY_BLOCKED };
struct State {
  uint8_t count,goal,junctionRun,badRun,lastBad,centerRun;
  Phase phase;
  uint32_t exitAt,lastNodeMs,lastSeq;
  bool seqSeen;
  bool exiting,hadRecovery,positionUncertain,centerSeen,exitAmbiguous;
  bool checkpointTransient; bool recoverySearched; // initialized by State{}; RC13 recoverable line-loss evidence
  uint32_t ambiguousAt,ambiguousUsed;
  bool experimental,originNode,trackSeen,entryPending,entryAmbiguous;
  uint32_t trackAt,entryAt,entryUsed,junctionAt;
  uint16_t entryCandidates,entryConfirmed,entryRejected;
  uint32_t maxEntry101,maxExit101,maxExitDuration;
  int8_t lastSide,searchSide; // -1 left, +1 right; inferred from IR, not measured heading
  uint8_t recoveryCount;
  uint32_t deviationAt,centerAt,lostAt,searchAt,recoveryMs;
  Outcome previousOutcome; LineFollower::Command previousCommand;
};
struct Output { Outcome outcome; LineFollower::Command command; bool counted; };
inline State initial(uint8_t goal,bool atNode,bool experimental=false){State s{};s.goal=goal;s.lastBad=255;s.phase=atNode?EXIT:FOLLOW;s.exiting=atNode;s.originNode=atNode;s.experimental=experimental;return s;}
inline bool canStart(LineFollower::Sample s,uint8_t base,bool atNode,bool irOnly=false){
  return LineFollower::validBase(base)&&s.irFresh&&(irOnly||(s.frontFresh&&s.frontMm>LineFollower::FRONT_STOP_MM))&&s.bits==(atNode?7:2);
}
inline bool recoveryPhase(Phase p){return p==LOST_WAIT||p==SEARCH||p==RECOVERY_ALIGN;}
inline bool precision(const State& s){return s.phase!=FOLLOW||s.junctionRun!=0;}
inline uint8_t effectiveBase(const State& s,uint8_t base){
  if(recoveryPhase(s.phase))return LineFollower::SLOW_BASE;
  if(s.experimental&&experimentalAllowed(base)&&precision(s))return base==50?40:35;
  return base;
}
inline LineFollower::Command tracking(uint8_t bits,uint8_t base){
  if(base!=35)return LineFollower::patternCommand(bits,base);
  // Internal experimental target only, never a selectable mission base.
  auto c=LineFollower::patternCommand(bits,40);
  if(c.decision==LineFollower::TRACK){c.left-=5;c.right-=5;}
  return c;
}
inline bool entryEligible(const State& s,uint8_t base,uint32_t ms,const NavProfile::Config* cfg=nullptr){
  if(s.positionUncertain||s.badRun||s.entryUsed>=(cfg?cfg->entry101:ENTRY_101_MS))return false;
  if(s.junctionRun||s.entryPending)return true;
  if(!s.trackSeen||ms-s.trackAt>(cfg?cfg->trackAge:100)||(!s.originNode&&!s.count))return false;
  const uint32_t age=ms-s.lastNodeMs,nominal=cfg?cfg->segment:segmentMs(base);
  return age>=nominal*(cfg?cfg->gateMin:55)/100&&age<=nominal*(cfg?cfg->gateMax:180)/100;
}
inline void rejectEntry(State& s){if(s.entryPending){++s.entryRejected;s.entryPending=false;}s.entryAmbiguous=false;if(s.phase==NODE_CANDIDATE)s.phase=FOLLOW;}

inline bool sideClear(const LineFollower::Sample& x,const NavProfile::Config* cfg=nullptr){return x.leftFresh&&x.rightFresh&&(!cfg||(x.leftAgeMs<=cfg->usAge&&x.rightAgeMs<=cfg->usAge))&&x.leftMm>(cfg?cfg->sideMm:SIDE_STOP_MM)&&x.rightMm>(cfg?cfg->sideMm:SIDE_STOP_MM);}
inline void resetCenter(State& s){s.centerRun=0;s.centerSeen=false;}
inline void remember(State& s,uint8_t bits,uint32_t ms){
  if(bits==1||bits==3){s.lastSide=-1;s.deviationAt=ms;}
  else if(bits==4||bits==6){s.lastSide=1;s.deviationAt=ms;}
}
inline bool centered(State& s,uint8_t bits,uint32_t ms,const NavProfile::Config* cfg=nullptr){
  if(bits!=2){resetCenter(s);return false;}
  if(!s.centerSeen){s.centerSeen=true;s.centerAt=ms;s.centerRun=0;}
  if(s.centerRun<255)++s.centerRun;
  return s.centerRun>=(cfg?cfg->alignSamples:REARM_SAMPLES)&&ms-s.centerAt>=(cfg?cfg->alignMs:ALIGN_MS);
}
// A continuous run of valid tracking patterns, not necessarily centered.
// Reuse centerRun/centerAt only outside recoveryPhase (reset on transitions).
inline bool exitClear(State& s,uint8_t bits,uint8_t base,uint32_t ms,const NavProfile::Config* cfg=nullptr){
  if(LineFollower::patternCommand(bits,base).decision!=LineFollower::TRACK){resetCenter(s);return false;}
  if(!s.centerSeen){s.centerSeen=true;s.centerAt=ms;s.centerRun=0;}
  if(s.centerRun<255)++s.centerRun;
  return s.centerRun>=(cfg?cfg->rearmSamples:REARM_SAMPLES)&&ms-s.centerAt>=(cfg?cfg->rearmMs:(s.experimental?EXP_EXIT_MS:MIN_EXIT_MS));
}
inline LineFollower::Command arc(int8_t side){return side<0?LineFollower::Command{LineFollower::TRACK,0,40}:LineFollower::Command{LineFollower::TRACK,35,0};}
inline Output emit(State& s,Outcome o,LineFollower::Command c,bool counted=false){s.previousOutcome=o;s.previousCommand=c;return {o,c,counted};}
// Only MotorBench may actuate. It checks freshness, frontal, deadline and lease first.
inline Output step(State& s,LineFollower::Sample x,uint8_t base,uint32_t ms,const NavProfile::Config* cfg=nullptr,bool irOnly=false){
  using namespace LineFollower;
  const Command zero{TRACK,0,0};
  const uint8_t crossing=s.experimental&&experimentalAllowed(base)?(base==50?40:35):base;
  const Command straight{TRACK,uint8_t(cfg?cfg->nodeI:crossing),uint8_t(cfg?cfg->nodeD:crossing)};
  if(s.entryAmbiguous&&ms-s.entryAt>s.maxEntry101)s.maxEntry101=ms-s.entryAt;
  if(s.exitAmbiguous&&ms-s.ambiguousAt>s.maxExit101)s.maxExit101=ms-s.ambiguousAt;
  if(s.exiting&&ms-s.exitAt>s.maxExitDuration)s.maxExitDuration=ms-s.exitAt;
  if(s.phase==ARRIVED)return emit(s,DONE,zero);
  if(s.exiting&&ms-s.exitAt>=(cfg?cfg->maxExit:EXIT_TIMEOUT_MS))return emit(s,TIMEOUT,zero);
  // Bound actual elapsed exposure, even for repeated samples. No fresh 101 can
  // extend the 120 ms total budget for this departure (including declared origin).
  if(s.exitAmbiguous&&ms-s.ambiguousAt>=(cfg?cfg->exit101:EXIT_101_MS)-s.ambiguousUsed)return emit(s,NodeTracker::AMBIGUOUS,zero);
  if(s.entryAmbiguous&&ms-s.entryAt>=(cfg?cfg->entry101:ENTRY_101_MS)-s.entryUsed){rejectEntry(s);return emit(s,NodeTracker::AMBIGUOUS,zero);}
  if(recoveryPhase(s.phase)){
    s.recoveryMs=ms-s.lostAt;
    if(s.recoveryMs>=(cfg?cfg->recoveryMs:RECOVERY_MAX_MS)||(s.phase==SEARCH&&ms-s.searchAt>=(cfg?cfg->searchMs:SEARCH_MS)))return emit(s,RECOVERY_TIMEOUT,zero);
    if((s.phase==SEARCH||s.phase==RECOVERY_ALIGN)&&!irOnly&&!sideClear(x,cfg))return emit(s,RECOVERY_BLOCKED,zero);
  }
  // A duplicated sample must not count, rearm or change phase. Timeouts above remain live.
  if(s.seqSeen&&x.irSeq==s.lastSeq)return {s.previousOutcome,s.previousCommand,false};
  s.seqSeen=true;s.lastSeq=x.irSeq;
  const auto normal=cfg?NavProfile::command(*cfg,x.bits,0):patternCommand(x.bits,base),precise=cfg?NavProfile::command(*cfg,x.bits,2):patternCommand(x.bits,SLOW_BASE);
  if(s.entryAmbiguous&&x.bits!=5){s.entryUsed+=ms-s.entryAt;s.entryAmbiguous=false;}
  const bool wasEntryCandidate=s.entryPending;
  if(s.entryPending&&x.bits!=5&&x.bits!=7)rejectEntry(s);
  if(s.exitAmbiguous&&x.bits!=5){s.ambiguousUsed+=ms-s.ambiguousAt;s.exitAmbiguous=false;}

  if(recoveryPhase(s.phase)){
    // A branch or intersection is not a verified continuation of the commanded route.
    if(x.bits==7||x.bits==5)return emit(s,RECOVERY_UNCERTAIN,zero);
    if(x.bits==0){
      resetCenter(s);
      if(s.phase==RECOVERY_ALIGN){
        // RC17: a second loss on a known segment pauses again. Never renew
        // lostAt, recoveryCount or the original episode deadline.
        if(!s.checkpointTransient)return emit(s,RECOVERY_UNCERTAIN,zero);
        s.searchSide=(s.lastSide&&ms-s.deviationAt<=(s.exiting?(cfg?cfg->exitMemory:EXIT_TIMEOUT_MS):(cfg?cfg->recentMs:RECENT_MS)))?s.lastSide:0;
        s.phase=LOST_WAIT;s.badRun=1;s.lastBad=0;
        return emit(s,PAUSE,zero);
      }
      if(s.phase==LOST_WAIT){
        if(s.badRun<255)++s.badRun;
        if(s.badRun<(cfg?cfg->lossSamples:BAD_LIMIT))return emit(s,PAUSE,zero);
        if(!s.searchSide||s.recoveryCount>=(cfg?cfg->maxRecoveries:MAX_RECOVERIES))return emit(s,NodeTracker::LOST,zero);
        if(ms-s.lostAt<(cfg?cfg->pauseMs:PAUSE_MS))return emit(s,PAUSE,zero);
        if(!irOnly&&!sideClear(x,cfg))return emit(s,RECOVERY_BLOCKED,zero);
        ++s.recoveryCount;s.hadRecovery=true;s.phase=SEARCH;s.searchAt=ms;s.recoverySearched=true;
      }
      return emit(s,APPLY,cfg?Command{TRACK,uint8_t(s.searchSide<0?cfg->searchLI:cfg->searchRI),uint8_t(s.searchSide<0?cfg->searchLD:cfg->searchRD)}:arc(s.searchSide));
    }
    if(precise.decision!=TRACK)return emit(s,RECOVERY_UNCERTAIN,zero);
    // Even a transient loss requires slow, fresh centered confirmation.
    if(!irOnly&&!sideClear(x,cfg))return emit(s,RECOVERY_BLOCKED,zero);
    if(s.phase!=RECOVERY_ALIGN){s.phase=RECOVERY_ALIGN;resetCenter(s);}
    if(s.checkpointTransient)remember(s,x.bits,ms); // latest lateral evidence for a bounded retry
    // RC18: an uninterrupted valid line run is sufficient after a
    // transient loss on a confirmed segment, unless blind search occurred.
    const bool rc18Track=s.checkpointTransient&&!s.recoverySearched;
    const bool recovered=rc18Track?exitClear(s,x.bits,base,ms,cfg):centered(s,x.bits,ms,cfg);
    if(recovered&&(!s.exiting||ms-s.exitAt>=(cfg?cfg->minExit:MIN_EXIT_MS))){
      s.phase=FOLLOW;s.exiting=false;s.badRun=s.junctionRun=0;s.lastSide=0;resetCenter(s);
      if(rc18Track){s.trackSeen=true;s.trackAt=ms;remember(s,x.bits,ms);}
    }
    return emit(s,APPLY,precise);
  }
  if(x.bits==0){
    // First fresh 000 disables drive, rather than holding the last nonzero PWM.
    const bool candidate=s.junctionRun!=0||wasEntryCandidate;
    s.searchSide=(!candidate&&s.lastSide&&ms-s.deviationAt<=(s.exiting?(cfg?cfg->exitMemory:EXIT_TIMEOUT_MS):(cfg?cfg->recentMs:RECENT_MS)))?s.lastSide:0;
    s.junctionRun=0;s.badRun=1;s.lastBad=0;s.phase=LOST_WAIT;s.lostAt=ms;s.hadRecovery=true;s.recoverySearched=false;s.positionUncertain=true;s.recoveryMs=0;resetCenter(s);
    return emit(s,PAUSE,zero);
  }
  if(x.bits==5&&s.exiting){
    resetCenter(s);s.junctionRun=0;s.badRun=0;s.phase=EXIT;
    if(!s.exitAmbiguous){
      if(s.ambiguousUsed>=(cfg?cfg->exit101:EXIT_101_MS))return emit(s,NodeTracker::AMBIGUOUS,zero);
      s.exitAmbiguous=true;s.ambiguousAt=ms;
    }
    return emit(s,APPLY,cfg?Command{TRACK,uint8_t(cfg->exitI),uint8_t(cfg->exitD)}:straight); // only bounded forward, never count or rearm
  }
  if(x.bits==5&&!s.exiting&&entryEligible(s,base,ms,cfg)){
    if(!s.entryPending){++s.entryCandidates;s.entryPending=true;}
    if(!s.entryAmbiguous){s.entryAmbiguous=true;s.entryAt=ms;}
    s.phase=NODE_CANDIDATE;s.junctionRun=0;s.badRun=0;s.lastBad=5;
    return emit(s,APPLY,cfg?Command{TRACK,uint8_t(cfg->entryI),uint8_t(cfg->entryD)}:straight);
  }
  if(x.bits==5||normal.decision==STALE){
    rejectEntry(s);
    resetCenter(s);s.junctionRun=0;if(s.badRun<255)++s.badRun;s.lastBad=x.bits;
    return emit(s,s.badRun>=(cfg?cfg->badSamples:BAD_LIMIT)?NodeTracker::AMBIGUOUS:PAUSE,zero);
  }
  s.badRun=0;
  if(s.exiting){
    if(x.bits==7){s.phase=EXIT;resetCenter(s);return emit(s,APPLY,straight);}
    if(normal.decision!=TRACK)return emit(s,PAUSE,zero);
    s.phase=ALIGN;remember(s,x.bits,ms);s.trackSeen=true;s.trackAt=ms;
    if(exitClear(s,x.bits,base,ms,cfg)&&ms-s.exitAt>=(cfg?cfg->minExit:MIN_EXIT_MS)){s.exiting=false;s.phase=FOLLOW;resetCenter(s);}
    return emit(s,APPLY,cfg?NavProfile::command(*cfg,x.bits,1):tracking(x.bits,crossing));
  }
  if(x.bits==7){
    if(!s.junctionRun)s.junctionAt=ms;
    if(s.junctionRun<255)++s.junctionRun;
    if(s.junctionRun<(cfg?cfg->confirmSamples:(s.experimental?EXP_CONFIRM_SAMPLES:BAD_LIMIT))||ms-s.junctionAt<(cfg?cfg->confirmMs:(s.experimental?EXP_CONFIRM_MS:0)))return emit(s,APPLY,straight);
    if(s.entryPending)++s.entryConfirmed;
    s.entryPending=s.entryAmbiguous=false;s.entryUsed=0;s.trackSeen=false;
    s.junctionRun=0;++s.count;s.lastNodeMs=ms;s.positionUncertain=false;
    if(s.count>=s.goal){s.phase=ARRIVED;return emit(s,DONE,zero,true);}
    s.phase=EXIT;s.exiting=true;s.exitAt=ms;s.exitAmbiguous=false;s.ambiguousUsed=0;resetCenter(s);return emit(s,APPLY,straight,true);
  }
  s.junctionRun=0;remember(s,x.bits,ms);if(normal.decision==TRACK){s.trackSeen=true;s.trackAt=ms;s.lastBad=255;}
  return emit(s,normal.decision==TRACK?APPLY:PAUSE,normal);
}
inline const char* label(Phase p){switch(p){case NODE_CANDIDATE:return "node_candidate";case EXIT:return "exit_node";case ARRIVED:return "node_reached";case ALIGN:return "exit_alignment";case LOST_WAIT:return "recovery_pause";case SEARCH:return "recovery_search";case RECOVERY_ALIGN:return "recovery_alignment";default:return "follow_line";}}
inline const char* label(const State& s){return s.exitAmbiguous?"exit_transition_101":s.phase==FOLLOW&&s.junctionRun?"node_approach":label(s.phase);}
}
