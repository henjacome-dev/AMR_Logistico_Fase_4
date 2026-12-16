// Unidad privada astra / MissionRoute.h
#pragma once
// dependencia global: stdint.h
// dependencia global: stddef.h
#include "LineFollower.h"
#include "StopDiagnostics.h"
#include "ObstacleV2.h"
#include "LineDamping.h"
#include "AdtTiming.h"
namespace MissionRoute {
constexpr uint8_t MAX_POINTS=25;
enum Heading:uint8_t {NORTH,EAST,SOUTH,WEST};
enum Phase:uint8_t {NONE,FOLLOW,BEFORE_CENTER,CENTER,BEFORE_TURN,TURN,AFTER_TURN,ACQUIRE,FINISHED,FAILED,APPROACH,OBSTACLE_CONFIRM,REVERSE_TRACK,REVERSE_SETTLE,REVERSE_CENTER,REVERSE_CENTER_SETTLE};
inline const char* label(Phase p){static const char* const names[]={"none","follow","before_center","center","before_turn","turn","after_turn","acquire","finished","failed","approach","obstacle_confirmation","reverse_track","reverse_settle","reverse_center","reverse_center_settle"};return names[p];}
struct Settings {uint32_t centerMs=0,centerI=25,centerD=25,turn90L=600,turn90R=600,turn180L=1080,turn180R=1030,turnI=50,turnD=50,pauseMs=150,acquireMax=1000,alignMs=100,alignSamples=3,acquireMoveMs=0;uint32_t centerBoostI=55,centerBoostD=55,centerBoostHold=200,approachMax=2000,dynamicCenterMs=0,dynamic90L=0,dynamic90R=0,dynamic180L=0,dynamic180R=0;uint32_t hybridExitCenter=445,hybridStopCenter=730,hybrid90L=600,hybrid90R=610,hybridCorrection=350,hybridCorrectionPWM=40,hybridCorrectionBoost=40,hybridCorrectionHold=100,hybridCorrectionFinePWM=30;uint32_t adtMode=0,adtExteriorCenter=525,adtStartPattern=2;uint32_t pivotCoarsePWM=40,pivotFinePWM=35,pivotMax=1500,pivotMax180=2800;};
struct Field{const char* key;uint32_t Settings::*member;uint32_t lo,hi;};
static constexpr Field fields[]={ {"centerMs",&Settings::centerMs,0,2000},{"centerI",&Settings::centerI,25,60},{"centerD",&Settings::centerD,20,60},{"turn90L",&Settings::turn90L,100,3000},{"turn90R",&Settings::turn90R,100,3000},{"turn180L",&Settings::turn180L,100,3000},{"turn180R",&Settings::turn180R,100,3000},{"turnI",&Settings::turnI,25,60},{"turnD",&Settings::turnD,20,60},{"pauseMs",&Settings::pauseMs,100,500},{"acquireMax",&Settings::acquireMax,200,2000},{"alignMs",&Settings::alignMs,50,500},{"alignSamples",&Settings::alignSamples,3,20},{"acquireMoveMs",&Settings::acquireMoveMs,0,350},{"centerBoostI",&Settings::centerBoostI,25,60},{"centerBoostD",&Settings::centerBoostD,20,60},{"centerBoostHold",&Settings::centerBoostHold,100,400},{"approachMax",&Settings::approachMax,500,4000},{"dynamicCenterMs",&Settings::dynamicCenterMs,0,2000},{"dynamic90L",&Settings::dynamic90L,0,3000},{"dynamic90R",&Settings::dynamic90R,0,3000},{"dynamic180L",&Settings::dynamic180L,0,3000},{"dynamic180R",&Settings::dynamic180R,0,3000},{"hybridExitCenter",&Settings::hybridExitCenter,0,2000},{"hybridStopCenter",&Settings::hybridStopCenter,0,2000},{"hybrid90L",&Settings::hybrid90L,200,3000},{"hybrid90R",&Settings::hybrid90R,200,3000},{"hybridCorrection",&Settings::hybridCorrection,0,500},{"hybridCorrectionPWM",&Settings::hybridCorrectionPWM,35,50},{"hybridCorrectionBoost",&Settings::hybridCorrectionBoost,35,60},{"hybridCorrectionHold",&Settings::hybridCorrectionHold,50,200},{"hybridCorrectionFinePWM",&Settings::hybridCorrectionFinePWM,25,50},{"adtMode",&Settings::adtMode,0,2},{"adtExteriorCenter",&Settings::adtExteriorCenter,100,2000},{"adtStartPattern",&Settings::adtStartPattern,1,6},{"pivotCoarsePWM",&Settings::pivotCoarsePWM,35,50},{"pivotFinePWM",&Settings::pivotFinePWM,30,50},{"pivotMax",&Settings::pivotMax,500,3000},{"pivotMax180",&Settings::pivotMax180,1000,6000}};
inline bool validSettings(const Settings& s){for(auto& f:fields)if(s.*f.member<f.lo||s.*f.member>f.hi)return false;return s.acquireMax>s.alignMs+20*s.alignSamples+s.acquireMoveMs;}
struct Plan{uint8_t points[MAX_POINTS]={};uint8_t size=0,heading=0;bool testCenterStop=false,smoothFollow=false,centerOnly=false,left180=false,openSpace=false,exterior=false,dynamic=false,turnTest=false,allowSideFault=false,hybrid=false,pivot=false,irOnly=false;uint8_t fuzzyAlpha10=0;uint16_t fuzzyStopMm=200,blockedMask=0;bool reverseAllowed=false;uint16_t recoveryCenterMs=0;uint32_t resumeCheckpoint=0;Settings settings;};
// Restriction of experimental mode only; standard Astra logic stays intact.
inline bool factorialAllowed(const Plan& p,uint8_t slot){
 return slot>=1&&slot<=3&&(p.fuzzyAlpha10==8||p.fuzzyAlpha10==10||p.fuzzyAlpha10==12)&&p.fuzzyStopMm==120&&p.reverseAllowed&&p.recoveryCenterMs==500&&p.settings.adtMode==1&&p.settings.centerMs==0&&p.hybrid&&p.irOnly&&!p.openSpace&&!p.allowSideFault&&!p.exterior&&!p.centerOnly&&!p.turnTest&&!p.testCenterStop&&!p.dynamic&&!p.pivot;
}
inline int direction(uint8_t a,uint8_t b){if(a>=16||b>=16)return -1;if(a/4==b/4){if(int(b)-a==1)return EAST;if(int(a)-b==1)return WEST;}if(int(b)-a==4)return SOUTH;if(int(a)-b==4)return NORTH;return -1;}
inline uint8_t delta(uint8_t a,uint8_t b){return (b+4-a)%4;}
inline bool inward(uint8_t n,uint8_t h){return n<16&&((h==NORTH&&n/4==3)||(h==SOUTH&&n/4==0)||(h==EAST&&n%4==0)||(h==WEST&&n%4==3));}
inline uint32_t dynamicTurnMs(const Plan& p,uint8_t d){return d==1?p.settings.dynamic90R:d==3?p.settings.dynamic90L:p.left180?p.settings.dynamic180L:p.settings.dynamic180R;}
inline bool hybridExit(const Plan& p,uint8_t edge,uint8_t d){return p.hybrid&&!p.settings.adtMode&&p.exterior&&edge==1&&(d==1||d==3);}
inline uint32_t hybridTurnMs(const Plan& p,uint8_t d){return d==3?p.settings.hybrid90L:p.settings.hybrid90R;}
inline bool hasBranch(uint8_t n,uint8_t h){return n<16&&(h==NORTH?n/4>0:h==SOUTH?n/4<3:h==EAST?n%4<3:n%4>0);}
// A missing mapped perpendicular can be an unmapped exterior extension; do not guess.
inline bool pivotReturnAllowed(uint8_t n,uint8_t h,bool left){return hasBranch(n,(h+(left?3:1))%4);}
inline bool adtTrack(uint8_t b){return b==1||b==2||b==3||b==4||b==6;}
inline bool valid(const Plan& p){if(p.heading>3||p.size<1||p.size>MAX_POINTS||!validSettings(p.settings)||p.points[0]>=16)return false;
 if(p.testCenterStop&&(!p.turnTest||!p.fuzzyAlpha10))return false;
 if(p.smoothFollow&&(!p.fuzzyAlpha10||p.settings.adtMode!=1))return false;
 if(p.turnTest&&p.fuzzyAlpha10&&(p.reverseAllowed||p.resumeCheckpoint||p.settings.adtMode!=1||
    p.fuzzyStopMm!=200||p.exterior||p.size<3||p.settings.centerMs))return false;
 if(p.settings.adtMode&&(!p.hybrid||p.pivot||p.dynamic||!adtTrack(p.settings.adtStartPattern)))return false;
 if(p.pivot&&(!p.hybrid||p.settings.pivotFinePWM>p.settings.pivotCoarsePWM))return false;
 if(p.hybrid&&!p.settings.adtMode&&(p.dynamic||p.settings.hybridCorrectionBoost<p.settings.hybridCorrectionPWM||p.settings.hybridCorrectionFinePWM>p.settings.hybridCorrectionPWM||p.settings.acquireMax<=p.settings.alignMs+20*p.settings.alignSamples+p.settings.hybridCorrection+p.settings.pauseMs))return false;
 if(p.irOnly&&(p.openSpace||p.allowSideFault))return false;
 if(p.allowSideFault&&(!p.openSpace||(!p.centerOnly&&!p.turnTest)))return false;
 if(p.exterior&&!inward(p.points[0],p.heading))return false;
 if(p.resumeCheckpoint&&(!p.fuzzyAlpha10||!p.reverseAllowed||p.recoveryCenterMs!=500||p.exterior||p.centerOnly||p.turnTest||p.settings.adtMode!=1))return false;
 if(p.settings.adtMode==2)return p.centerOnly&&!p.exterior&&!p.turnTest&&p.size==1&&!p.allowSideFault&&!p.openSpace&&p.settings.acquireMax>p.settings.alignMs+150;
 if(p.settings.adtMode==1&&p.settings.acquireMax<=p.settings.alignMs+150)return false;
 if(p.turnTest&&((!p.dynamic&&!p.hybrid)||p.centerOnly||p.size<2))return false;
 if(p.centerOnly&&p.hybrid)return p.size==1&&(p.exterior?(p.settings.adtMode?p.settings.adtExteriorCenter:p.settings.hybridStopCenter)>0:p.settings.centerMs>0);
 if(p.centerOnly)return p.size==1&&(p.exterior?(!p.dynamic||p.settings.dynamicCenterMs>0):(!p.dynamic&&p.settings.centerMs>0));
 if(p.size<2)return false;uint8_t h=p.heading;for(uint8_t i=1;i<p.size;i++){int d=direction(p.points[i-1],p.points[i]);if(d<0)return false;uint8_t t=delta(h,d);if(p.turnTest&&((i==p.size-1)!=bool(t)))return false;if(t){if(p.settings.adtMode&&t==2)return false;if(p.pivot&&t==2&&!pivotReturnAllowed(p.points[i-1],h,p.left180))return false;if(p.hybrid){if(hybridExit(p,i,t)){if(!p.settings.hybridExitCenter)return false;}else if((p.exterior||i>1)?!(p.settings.adtMode&&p.exterior&&i==1?p.settings.adtExteriorCenter:p.settings.hybridStopCenter):(!p.settings.centerMs&&!p.resumeCheckpoint))return false;}else{bool dyn=p.dynamic&&(p.exterior||i>1);if(p.turnTest&&!dyn)return false;if(dyn){if(!p.settings.dynamicCenterMs||dynamicTurnMs(p,t)<200)return false;}else if(!p.settings.centerMs)return false;}}h=d;}return true;}
inline uint32_t turnMs(const Plan& p,uint8_t d){return d==1?p.settings.turn90R:d==3?p.settings.turn90L:p.left180?p.settings.turn180L:p.settings.turn180R;}
inline bool turnLeft(const Plan& p,uint8_t d){return d==3||(d==2&&p.left180);}
// Deterministic Manhattan path, no search. Validates endpoints; zero-length route rejected.
inline bool deterministic(Plan& p,uint8_t a,uint8_t b,bool horizontal){if(a>=16||b>=16||a==b)return false;p.size=1;p.points[0]=a;for(uint8_t k=0;k<2;k++){bool col=(k==0)==horizontal;while(col?a%4!=b%4:a/4!=b/4){a=uint8_t(int(a)+(col?(a%4<b%4?1:-1):(a/4<b/4?4:-4)));p.points[p.size++]=a;}}return true;}
// Wire plan is a compact sequence of hex digits, each encodes one node A1..D4.
inline bool decode(Plan& p,const char* s,size_t n){if(n<1||n>MAX_POINTS)return false;p.size=n;for(size_t i=0;i<n;i++){char c=s[i];if(c>='0'&&c<='9')p.points[i]=c-'0';else if(c>='a'&&c<='f')p.points[i]=c-'a'+10;else return false;}return true;}
struct Event{uint32_t ms;uint8_t code,node,heading,pattern;int16_t appliedI,appliedD;uint8_t phaseI,phaseD;};
constexpr uint16_t EVENT_CAP=512;
enum SensorCause : uint16_t { IR_AGE=1, IR_INVALID=2, IR_PATTERN=4, FRONT_AGE=8, FRONT_INVALID=16, FRONT_FAULT=32, FRONT_NO_ECHO=64, FRONT_STALE=128, FRONT_UNKNOWN=256, OTHER_STALE=512 };
inline uint16_t sensorCauses(const LineFollower::Sample& x,uint32_t irLimit,uint32_t usLimit){
 uint16_t mask=0;
 if(x.irAgeMs>irLimit)mask|=IR_AGE;
 if(!x.irFresh)mask|=IR_INVALID;
 if(x.bits>7)mask|=IR_PATTERN;
 if(x.frontAgeMs>usLimit)mask|=FRONT_AGE;
 if(!x.frontFresh){mask|=FRONT_INVALID;switch(x.frontEcho){case EchoState::FAULT:mask|=FRONT_FAULT;break;case EchoState::NO_ECHO:mask|=FRONT_NO_ECHO;break;case EchoState::STALE:mask|=FRONT_STALE;break;case EchoState::UNKNOWN:mask|=FRONT_UNKNOWN;break;default:break;}}
 return mask;
}
inline const char* sensorPrimary(uint16_t m){
 if(m&IR_PATTERN)return "ir_pattern_invalid";
 if(m&IR_AGE)return "ir_age_exceeded";
 if(m&IR_INVALID)return "ir_invalid";
 if(m&FRONT_AGE)return "front_age_exceeded";
 if(m&FRONT_FAULT)return "front_echo_fault";
 if(m&FRONT_NO_ECHO)return "front_no_echo_not_admitted";
 if(m&FRONT_STALE)return "front_echo_stale";
 if(m&FRONT_UNKNOWN)return "front_echo_unknown";
 if(m&FRONT_INVALID)return "front_invalid";
 if(m&OTHER_STALE)return "other_stale";
 return "none";
}
struct Failure {bool captured=false, evaluated=false;uint8_t result=0,node=0,heading=0;Phase phase=NONE;uint16_t causes=0;uint32_t ms=0,leaseAgeMs=0,irLimitMs=0,usLimitMs=0;LineFollower::Sample sample{};StopDiagnostics::Info stop{};};
// Sensor-only branch counter. The center must leave for >=3 fresh samples,
// then approach from the expected side. 101/111 are context only, never branch evidence.
struct PivotState {uint8_t gap=0,run=0,branches=0,stablePattern=255,candidatePattern=255;bool armed=false,approach=false,departureSeen=false,fine=false,selected=false,candidate=false,ambiguous=false;};
inline bool pivotTrack(uint8_t b){return b==2||b==3||b==6;}
inline bool pivotIncoming(uint8_t b,bool left){return left?(b==1||b==3):(b==4||b==6);}
struct FuzzyStatus{uint32_t centerFrontSeq=0;bool centerLeft=false;bool reversePrecision=false,reverseRecovering=false,reversePaused=false,reverseSeen=false;uint8_t reverseRun=0;uint32_t reverseLossAt=0,reversePauseAt=0,reverseValidAt=0,reverseSeq=0;ObstacleV2::Evaluation eval;bool canReturn=false,checkpoint=false,seen=false,irSeen=false;uint8_t profile=1,requested=1,blockedNode=255,settleRun=0;uint16_t minRawMm=0,minCbfMm=0,filteredMm=0;uint32_t lastSeq=0,irSeq=0,stops=0,clears=0,changes=0,evalMs=0,reverseStart=0,reverseMs=0;float centroid=0;};
struct State{
  LineDamping::Stats steering;
  AdtTiming::Rise rise;
  AdtTiming::Departure departure;
  FuzzyStatus fuzzy;Failure failure;PivotState pivotState;bool enabled=false,uncertain=false;Phase phase=NONE;Plan plan;uint8_t index=0,heading=0,targetHeading=0,turns=0,turnDelta=0,centerRun=0;uint32_t at=0,lastSeq=0,centerAt=0;bool seqSeen=false,acquireMoved=false,acquireDriving=false,dynamicRun=false,restart=false,originConfirmed=false,approachSettled=false,approachReady=false;bool correctionFine=false,correctionSettled=false,centerMoving=false,turnDeparted=false,centerSettled=false,preCenterSlow=false;uint8_t correctionSide=0;uint32_t acquireDriveAt=0;uint16_t events=0;bool eventsTruncated=false;uint8_t sideFaultActive=0,sideFaultSeen=0;};
}
namespace MissionRoute {
struct Staged {Plan plan;uint32_t id=0,guard=0,checksum=0;uint8_t slot=0;};
static Staged staged;
}
