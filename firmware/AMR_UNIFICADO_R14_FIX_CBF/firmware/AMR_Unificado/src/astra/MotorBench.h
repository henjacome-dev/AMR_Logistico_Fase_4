// Unidad privada astra / MotorBench.h
#pragma once
// dependencia global: Arduino.h
// dependencia global: driver/ledc.h
// dependencia global: esp_timer.h
// dependencia global: freertos/FreeRTOS.h
// dependencia global: freertos/task.h
// dependencia global: freertos/semphr.h
// dependencia global: atomic
// dependencia global: new
#include "RuntimeOpt.h"
#include "LineFollower.h"
#include "NodeTracker.h"
#include "MissionRoute.h"
#include "MamdaniV2.h"

// Banco de pruebas y locomocion manual temporizada. Sin navegacion autonoma ni frenado activo.
// STBY debe tener pull-down fisico de 10k a GND; desconexion fisica VM accesible.
namespace MotorBench {
constexpr uint8_t PWMA=25, AIN1=16, AIN2=17, PWMB=26, BIN1=4, BIN2=22, STBY=23;
constexpr uint32_t PWM_HZ=20000, TEST_MS=15000, LEASE_MS=2500;
constexpr uint32_t PWM_MAX=1023, LOC_TEST_MS=15000, LOC_LEASE_MS=500, LOC_STEP_MS=20, LOC_STEP=51, REV_DWELL_MS=100;
constexpr uint32_t MANEUVER_MIN_MS=100, MANEUVER_MAX_MS=3000;
static uint32_t locDurationMs=LOC_TEST_MS;
static bool timedManeuver=false;
// B01: fixed forward-only manual ground test, no sensor/control changes.
constexpr uint32_t GROUND_MIN_MS=1000, GROUND_MAX_MS=12000;
constexpr uint16_t GROUND_MIN_COUNTS=307, GROUND_MAX_COUNTS=409;
static bool timedGround=false;
constexpr ledc_mode_t MODE=LEDC_HIGH_SPEED_MODE; // ESP32 clasico, no S2/S3
constexpr ledc_timer_t TIMER=LEDC_TIMER_2;
constexpr ledc_channel_t CH_A=LEDC_CHANNEL_4, CH_B=LEDC_CHANNEL_5;
enum Result : uint8_t { IDLE, RUNNING, COMPLETE, MANUAL, LEASE_LOST, OTA_STOP, PWM_ERROR, LINE_LOST, LINE_AMBIGUOUS, LINE_JUNCTION, LINE_STALE, LINE_OBSTACLE, LINE_EXIT_TIMEOUT, LINE_RECOVERY_TIMEOUT, LINE_RECOVERY_UNCERTAIN, LINE_RECOVERY_BLOCKED, LINE_SEGMENT_TIMEOUT, ROUTE_TIMEOUT, ROUTE_ACQUIRE_FAIL, ROUTE_UNCERTAIN, ROUTE_SIDE_BLOCKED, ROUTE_CENTER_DONE, ROUTE_APPROACH_DONE, ROUTE_TURN_TEST_DONE, UI_HIDDEN, UI_PAGEHIDE, ACK_TIMEOUT, STATUS_TIMEOUT, UI_START_TIMEOUT, UI_START_REJECTED, EXTERNAL_STOP, ADT_EXIT_DONE, OBSTACLE_CHECKPOINT };
static const char* const labels[]={"idle","running","complete","manual","lease_lost","ota","pwm_error","line_lost","line_ambiguous","line_junction","line_stale","line_obstacle","line_exit_timeout","line_recovery_timeout","line_recovery_uncertain","line_recovery_blocked","line_segment_timeout","route_timeout","route_acquire_fail","route_uncertain","route_side_blocked","route_center_done","route_approach_done","route_turn_test_done","ui_hidden","ui_pagehide","ack_timeout","status_timeout","ui_start_timeout","ui_start_rejected","external_stop","adt_exit_done","obstacle_checkpoint"};
struct Status { uint32_t id,elapsedMs; uint8_t mask,duty; bool reverseA,reverseB,ready; Result result; bool locomotion; uint16_t targetA,targetB,appliedA,appliedB; };
static Status st{};
static int64_t startedUs=0, lastLeaseUs=0, lastRampUs=0, zeroAUs=0, zeroBUs=0;
static uint16_t rampStep=LOC_STEP, rampMs=LOC_STEP_MS;
static bool desiredReverseA=false, desiredReverseB=false, directMode=false, compensatedMode=false;
// Perfil experimental: A=derecha, B=izquierda. Sin deteccion de giro ni corriente.
constexpr uint16_t BOOST_A=358, BOOST_B=563, BOOST_BOTH=563, MIN_A=205, MIN_B=256;
constexpr uint16_t BOOST_STEP=102, BOOST_PERIOD_MS=20;
enum Phase : uint8_t { REST=0, BOOST_RISE=1, BOOST_HOLD=2, REGIME=3, REVERSING=4 };
struct StartProfile {Phase phase=REST;uint16_t level=0;int64_t holdSince=0,lastStep=0;};
static StartProfile profA{},profB{};
static uint16_t boostHoldMs=200, traceHoldMs=0;
static bool traceComp=false;
static uint16_t traceStep=LOC_STEP,traceInterval=LOC_STEP_MS;
// Registro de eventos en reloj monotónico ESP32, no muestreo del navegador.
// PWM firmado en coordenadas físicas I=B, D=A. Unidad: cuentas LEDC 10 bit.
struct Trace { uint32_t ms; int16_t ti,td,ai,ad; uint8_t event,phaseI,phaseD; };
constexpr uint32_t TRACE_CAP=1024, TRACE_BATCH=24;
// Full experimental trace allocated only on manual locomotion. Navigation keeps
// start/node/end events (max 5 for the current three-node mission).
constexpr uint32_t NAV_TRACE_CAP=16;
static Trace* navTrace=nullptr;
static Trace* fullTrace=nullptr;
static Trace* trace=nullptr;
static uint32_t traceCapacity=NAV_TRACE_CAP,traceId=0,traceNext=0;
static bool traceDetailed=false;
static int16_t signedDuty(uint16_t n,bool reverse){return reverse?-int16_t(n):int16_t(n);}
static void record(int64_t now,uint8_t ev){
  if(!st.locomotion||traceId!=st.id||(!traceDetailed&&(ev==1||ev==2)))return;
  trace[traceNext%traceCapacity]={uint32_t((now-startedUs)/1000),signedDuty(st.targetB,desiredReverseB),signedDuty(st.targetA,!desiredReverseA),signedDuty(st.appliedB,st.reverseB),signedDuty(st.appliedA,!st.reverseA),ev,uint8_t(profB.phase),uint8_t(profA.phase)};
  ++traceNext;
}
struct TraceBatch { uint32_t id, first, next, oldest, total; Trace rows[TRACE_BATCH]; bool compensated; uint16_t holdMs,step,interval; uint32_t durationMs; bool maneuver; };

static SemaphoreHandle_t mux=nullptr;
static TaskHandle_t task=nullptr;
static std::atomic<bool> active{false};
static bool initialized=false;
static LineFollower::Reader lineReader=nullptr;
static uint8_t lineBase=40,lineBad=0;
static NavProfile::Config missionConfig;static const NavProfile::Config approachLowConfig=NavProfile::factory(1);static bool customNav=false;static uint32_t missionRevision=0;static uint8_t missionSlot=0;
static bool precisionDrive=false,drivePaused=false,initialNodeLaunch=false;
constexpr int64_t INITIAL_NODE_LAUNCH_US=400000;
static int64_t lastLineUs=0;
static LineFollower::Sample lastLine{};
static LineFollower::Decision lastDecision=LineFollower::TRACK;
static uint32_t lineSamples=0,lineCorrections=0;
static RuntimeOpt::Timing controlTiming;
static uint32_t controlGapMax=0,lineGapMax=0;
static int64_t prevControlUs=0;
static MissionRoute::State route;
static LineDamping::Memory steerMemory; // guard only, reset between legs/segments
static MissionRoute::Event* routeEvents=nullptr;
static uint32_t routeId=0;
static void routeEvent(uint32_t ms,uint8_t code){if(!route.enabled)return;MissionRoute::Event e={ms,code,route.plan.points[route.index],route.heading,lastLine.bits,signedDuty(st.appliedB,st.reverseB),signedDuty(st.appliedA,!st.reverseA),uint8_t(profB.phase),uint8_t(profA.phase)};if(route.events<MissionRoute::EVENT_CAP)routeEvents[route.events++]=e;else {route.eventsTruncated=true;if(code>=100)routeEvents[MissionRoute::EVENT_CAP-1]=e;}}
static NodeTracker::State nodes=NodeTracker::initial(1,false);
struct LineInfo {bool mode;uint8_t base;uint32_t samples,corrections;LineFollower::Sample sample;LineFollower::Decision decision;NodeTracker::State nodes;};
static bool lock(){return mux && xSemaphoreTake(mux,portMAX_DELAY)==pdTRUE;}
static void unlock(){xSemaphoreGive(mux);}
static bool pwm(ledc_channel_t ch,uint32_t value){return ledc_set_duty(MODE,ch,value)==ESP_OK && ledc_update_duty(MODE,ch)==ESP_OK;}
static void earlySafe(){
  // STBY primero, antes de cualquier demora o inicializacion de radio.
  digitalWrite(STBY,LOW); pinMode(STBY,OUTPUT); digitalWrite(STBY,LOW);
  const uint8_t pins[]={AIN1,AIN2,BIN1,BIN2,PWMA,PWMB};
  for(uint8_t p:pins){digitalWrite(p,LOW);pinMode(p,OUTPUT);digitalWrite(p,LOW);}
}
struct Calibration {uint32_t id=0,revision=0,elapsed=0,corrections=0;uint8_t slot=0,goal=0,count=0,result=0;uint16_t candidates=0,confirmed=0,rejected=0;uint32_t maxEntry=0,maxExit=0,maxDeparture=0;uint8_t recoveries=0;NavProfile::Config config;};
constexpr uint8_t CAL_LOG_CAP=8;
static Calibration* calibrationLog=nullptr;static uint32_t calibrationNext=0;
static void stopLocked(Result reason, const StopDiagnostics::Info& origin=StopDiagnostics::Info{}){
  initialNodeLaunch=false;
  // Desenergizar antes de tocar PWM. Salidas en alta impedancia (rueda libre).
  digitalWrite(STBY,LOW);
  if(active.load()&&route.enabled){
    const bool success=reason==OBSTACLE_CHECKPOINT||reason==LINE_JUNCTION||reason==ROUTE_CENTER_DONE||reason==ROUTE_APPROACH_DONE||reason==ROUTE_TURN_TEST_DONE||reason==ADT_EXIT_DONE;
    if(!success){auto& f=route.failure;f.captured=true;f.stop=origin;f.result=reason;f.phase=route.phase;f.node=route.plan.points[route.index];f.heading=route.heading;
      const int64_t now=esp_timer_get_time();f.ms=uint32_t((now-startedUs)/1000);f.leaseAgeMs=uint32_t((now-lastLeaseUs)/1000);
      f.evaluated=reason==LINE_STALE||reason==LINE_OBSTACLE||reason==ROUTE_SIDE_BLOCKED;
      f.sample=f.evaluated||!lineReader?lastLine:lineReader();
      f.irLimitMs=missionConfig.irAge;f.usLimitMs=missionConfig.usAge;
      if(f.irLimitMs>LineFollower::IR_MAX_AGE_MS)f.irLimitMs=LineFollower::IR_MAX_AGE_MS;
      if(f.usLimitMs>LineFollower::FRONT_MAX_AGE_MS)f.usLimitMs=LineFollower::FRONT_MAX_AGE_MS;
      f.causes=MissionRoute::sensorCauses(f.sample,f.irLimitMs,f.usLimitMs);
      if(route.plan.irOnly)f.causes&=MissionRoute::IR_AGE|MissionRoute::IR_INVALID|MissionRoute::IR_PATTERN; // ignored ultrasound remains in raw snapshot
      if(reason==LINE_STALE&&!f.causes)f.causes=MissionRoute::OTHER_STALE;
    }
    routeEvent(uint32_t((esp_timer_get_time()-startedUs)/1000),uint8_t(100+reason));route.phase=success?MissionRoute::FINISHED:MissionRoute::FAILED;if(route.phase==MissionRoute::FAILED)route.uncertain=true;}
  if(st.result==RUNNING){st.elapsedMs=(uint32_t)((esp_timer_get_time()-startedUs)/1000);st.result=reason;}
  if(initialized){bool a=pwm(CH_A,0), b=pwm(CH_B,0);if(!a||!b){st.ready=false;st.result=PWM_ERROR;}}
  digitalWrite(AIN1,LOW);digitalWrite(AIN2,LOW);digitalWrite(BIN1,LOW);digitalWrite(BIN2,LOW);
  st.appliedA=st.appliedB=0;profA=StartProfile{};profB=StartProfile{};
  if(st.locomotion && active.load()){st.targetA=st.targetB=0;record(esp_timer_get_time(),uint8_t(st.result)+10);}
  if(active.load()&&lineReader&&customNav){auto& r=calibrationLog[calibrationNext++%CAL_LOG_CAP];r.id=st.id;r.revision=missionRevision;r.slot=missionSlot;r.elapsed=st.elapsedMs;r.corrections=lineCorrections;r.goal=nodes.goal;r.count=nodes.count;r.result=st.result;r.candidates=nodes.entryCandidates;r.confirmed=nodes.entryConfirmed;r.rejected=nodes.entryRejected;r.maxEntry=nodes.maxEntry101;r.maxExit=nodes.maxExit101;r.maxDeparture=nodes.maxExitDuration;r.recoveries=nodes.recoveryCount;r.config=missionConfig;}
  active.store(false);
}
static void stop(Result reason){if(lock()){stopLocked(reason);unlock();}else digitalWrite(STBY,LOW);}
// Nonzero mission ID scopes delayed UI STOP to its original mission.
static bool stopFromUI(uint32_t id,const StopDiagnostics::Info& x){
  if(!lock()){digitalWrite(STBY,LOW);return false;}
  if(id && x.origin!=StopDiagnostics::BUTTON && (st.id!=id || st.result!=RUNNING)){unlock();return false;}
  Result reason=MANUAL;
  switch(x.origin){
    case StopDiagnostics::BUTTON:break;
    case StopDiagnostics::HIDDEN:reason=UI_HIDDEN;break;
    case StopDiagnostics::PAGEHIDE:reason=UI_PAGEHIDE;break;
    case StopDiagnostics::ACK_TIMEOUT:reason=ACK_TIMEOUT;break;
    case StopDiagnostics::STATUS_TIMEOUT:reason=STATUS_TIMEOUT;break;
    case StopDiagnostics::START_TIMEOUT:reason=UI_START_TIMEOUT;break;
    case StopDiagnostics::START_REJECTED:reason=UI_START_REJECTED;break;
    default:if(route.enabled)reason=EXTERNAL_STOP;break;
  }
  stopLocked(reason,x);unlock();return true;
}
static uint16_t approach(uint16_t x,uint16_t target,uint16_t step){
  if(x<target)return target-x>step?x+step:target;
  return x-target>step?x-step:target;
}
static bool wheel(int64_t now,ledc_channel_t ch,uint8_t in1,uint8_t in2,uint16_t target,bool wanted,uint16_t &applied,bool &reverse,int64_t &zeroSince,uint16_t step){
  uint16_t goal=target;
  if(target && wanted!=reverse){
    if(applied)goal=0;
    else if(now-zeroSince<(int64_t)REV_DWELL_MS*1000)goal=0;
    else { // PWM cero durante todo el interbloqueo, antes de modificar IN.
      digitalWrite(in1,LOW);digitalWrite(in2,LOW);
      reverse=wanted;digitalWrite(in1,reverse?LOW:HIGH);digitalWrite(in2,reverse?HIGH:LOW);
    }
  }
  uint16_t next=approach(applied,goal,step);
  if(next!=applied){if(!pwm(ch,next))return false;if(!next)zeroSince=now;applied=next;}
  return true;
}
// Un nuevo impulso solo al partir de PWM cero con sentido autorizado.
static bool eligibleBoost(int64_t now,const StartProfile &p,uint16_t target,uint16_t applied,bool wanted,bool reverse,int64_t zeroSince){
  return target&&!applied&&(p.phase==REST||p.phase==REVERSING)&&(wanted==reverse||now-zeroSince>=int64_t(REV_DWELL_MS)*1000);
}
static void beginBoost(StartProfile &p,uint16_t target,uint16_t floor,int64_t now){
  p.phase=BOOST_RISE;p.level=target>floor?target:floor;p.holdSince=0;p.lastStep=now;
}
static bool profileWheel(int64_t now,ledc_channel_t ch,uint8_t in1,uint8_t in2,uint16_t target,bool wanted,uint16_t &applied,bool &reverse,int64_t &zeroSince,StartProfile &p){
  // Cero y reversa cancelan el impulso; nunca se reintenta por falta de movimiento.
  if(!target){if(p.phase!=REST&&p.phase!=REGIME){p.phase=REGIME;p.lastStep=now;} if(!applied){p=StartProfile{};return true;}}
  else if(wanted!=reverse&&p.phase!=BOOST_RISE&&p.phase!=BOOST_HOLD){p.phase=REVERSING;}
  else if(wanted!=reverse&&applied){p.phase=REVERSING;p.lastStep=now;}
  if(p.phase==REVERSING&&applied==0)return true;
  if(p.phase==REVERSING&&wanted==reverse)p.phase=REGIME;
  if(p.phase==BOOST_HOLD){
    if(now-p.holdSince<int64_t(boostHoldMs)*1000)return true;
    p.phase=REGIME;p.lastStep=now;return true;
  }
  bool fast=p.phase==BOOST_RISE;
  uint16_t period=fast?(customNav?missionConfig.boostPeriod:BOOST_PERIOD_MS):rampMs;
  if(now-p.lastStep<int64_t(period)*1000)return true;
  p.lastStep=now;
  uint16_t goal=fast?p.level:target;
  if(!wheel(now,ch,in1,in2,goal,wanted,applied,reverse,zeroSince,fast?(customNav?missionConfig.boostStep:BOOST_STEP):rampStep))return false;
  if(fast&&applied==goal&&reverse==wanted){p.phase=BOOST_HOLD;p.holdSince=now;}
  if(!target&&!applied)p=StartProfile{};
  return true;
}
// All phase changes run under the motor mutex. No network task commands PWM.
static bool routeCoast(int64_t now){
 digitalWrite(STBY,LOW);if(!pwm(CH_A,0)||!pwm(CH_B,0)){st.ready=false;stopLocked(PWM_ERROR);return false;}
 st.targetA=st.targetB=st.appliedA=st.appliedB=0;st.mask=0;profA=StartProfile{};profB=StartProfile{};zeroAUs=zeroBUs=now;drivePaused=true;lineBad=0;initialNodeLaunch=false;return true;
}
static uint16_t routeCounts(uint32_t p){return (p*PWM_MAX+50)/100;}
static void routePhase(MissionRoute::Phase p,uint32_t ms){
 steerMemory=LineDamping::Memory{};
 if(p==MissionRoute::TURN){route.rise=AdtTiming::Rise{};route.departure=AdtTiming::Departure{};}
 route.phase=p;route.at=ms;routeEvent(ms,uint8_t(p));
}
// V183: bounded LOW correction envelope in LEDC counts, not measured RPM.
static bool routeLowEnvelope(uint16_t i,uint16_t d){
 const uint32_t sum=uint32_t(i)+d;
 const uint16_t diff=i>d?i-d:d-i;
 return i>=routeCounts(25)&&i<=routeCounts(40)&&d>=routeCounts(25)&&d<=routeCounts(45)
     &&sum>=uint32_t(routeCounts(55))-1u&&sum<=uint32_t(routeCounts(75))+1u&&diff<=routeCounts(15)+1;
}
static bool routeForwardRegime(){
 return !drivePaused&&st.ready&&st.reverseA&&!st.reverseB
     &&desiredReverseA&&!desiredReverseB&&profA.phase==REGIME&&profB.phase==REGIME;
}
static bool routeDynamicReady(){
 return (missionSlot==1||route.plan.hybrid)&&routeForwardRegime()
     &&routeLowEnvelope(st.appliedB,st.appliedA)&&routeLowEnvelope(st.targetB,st.targetA);
}
static bool routeHybridMovingReady(){
 if(!route.plan.hybrid||missionSlot<1||missionSlot>3||!routeForwardRegime())return false;
 auto envelope=[](uint16_t i,uint16_t d){const uint16_t diff=i>d?i-d:d-i;return i>=routeCounts(25)&&d>=routeCounts(25)&&i<=routeCounts(50)&&d<=routeCounts(55)&&diff<=routeCounts(15)+1;};
 return envelope(st.appliedB,st.appliedA)&&envelope(st.targetB,st.targetA);
}
static bool routeProfileAllowed(const MissionRoute::Plan& p,uint8_t slot,const NavProfile::Config& c){
 if(p.hybrid)return slot>=1&&slot<=3&&c.follow2I==25u+5u*slot&&c.follow2D==25u+5u*slot;
 if(p.exterior||p.dynamic||p.allowSideFault)return slot==1&&c.follow2I==30&&c.follow2D==30;
 return true;
}
static bool routeCalibrationSideClear(const LineFollower::Sample& x,uint32_t ms){
 if(route.plan.irOnly||route.plan.fuzzyAlpha10)return true;
 if(!route.plan.allowSideFault)return NodeTracker::sideClear(x,&missionConfig);
 const auto limit=missionConfig.sideMm;const auto age=missionConfig.usAge;
 uint8_t mask=0;
 auto channel=[&](bool fresh,uint16_t mm,uint32_t elapsed,EchoState::Status echo,uint16_t last,uint8_t bit){
  if(elapsed>age||echo==EchoState::STALE)return false;
  if(echo==EchoState::FAULT){if(last<=limit)return false;mask|=bit;return true;}
  return fresh&&mm>limit;
 };
 const bool l=channel(x.leftFresh,x.leftMm,x.leftAgeMs,x.leftEcho,x.leftLastMm,1);
 const bool r=channel(x.rightFresh,x.rightMm,x.rightAgeMs,x.rightEcho,x.rightLastMm,2);
 if(l&&r&&mask!=route.sideFaultActive){route.sideFaultActive=mask;route.sideFaultSeen|=mask;routeEvent(ms,64+mask);}
 return l&&r;
}
static bool routeBeginCenter(int64_t now,uint32_t ms,bool dynamic=false,bool movingStop=false){
 route.dynamicRun=dynamic;route.centerMoving=dynamic||movingStop;route.turnDeparted=false;route.pivotState=MissionRoute::PivotState{};
 if(route.centerMoving){ // Do not silently change the initial condition of a calibrated dynamic maneuver.
  if(!(movingStop&&route.plan.hybrid&&!dynamic&&route.index>0&&missionSlot>1?routeHybridMovingReady():routeDynamicReady())){stopLocked(ROUTE_UNCERTAIN);return false;}
  if(!routeCalibrationSideClear(lastLine,ms)){stopLocked(ROUTE_SIDE_BLOCKED);return false;}
  route.centerSettled=false;route.preCenterSlow=false;st.targetA=st.targetB=routeCounts(30);routePhase(MissionRoute::CENTER,ms);if(route.plan.hybrid)routeEvent(ms,dynamic?71:72);return true;
 }
 if(!routeCoast(now))return false;routePhase(MissionRoute::BEFORE_CENTER,ms);return true;}
// Use the existing Soft Start scheduler with independent floors. No claim of measured movement.
static bool routeSoft(int64_t now,uint16_t floorA,uint16_t floorB,uint16_t hold){
 const bool old=customNav;const auto rs=rampStep,rm=rampMs,bh=boostHoldMs;customNav=false;rampStep=LOC_STEP;rampMs=LOC_STEP_MS;boostHoldMs=hold;
 if(eligibleBoost(now,profA,st.targetA,st.appliedA,desiredReverseA,st.reverseA,zeroAUs))beginBoost(profA,st.targetA,floorA,now);
 if(eligibleBoost(now,profB,st.targetB,st.appliedB,desiredReverseB,st.reverseB,zeroBUs))beginBoost(profB,st.targetB,floorB,now);
 bool ok=profileWheel(now,CH_A,AIN1,AIN2,st.targetA,desiredReverseA,st.appliedA,st.reverseA,zeroAUs,profA)&&profileWheel(now,CH_B,BIN1,BIN2,st.targetB,desiredReverseB,st.appliedB,st.reverseB,zeroBUs,profB);customNav=old;rampStep=rs;rampMs=rm;boostHoldMs=bh;if(!ok){st.ready=false;stopLocked(PWM_ERROR);}return ok;
}
// Dynamic reversal: ramp to zero, wait REV_DWELL_MS, then reverse and ramp. No repeated boost.
static bool routeDynamicWheel(int64_t now){if(now-lastRampUs<10000)return true;lastRampUs=now;
 bool ok=wheel(now,CH_A,AIN1,AIN2,st.targetA,desiredReverseA,st.appliedA,st.reverseA,zeroAUs,102)&&wheel(now,CH_B,BIN1,BIN2,st.targetB,desiredReverseB,st.appliedB,st.reverseB,zeroBUs,102);
 profA.phase=st.reverseA!=desiredReverseA?REVERSING:st.appliedA?REGIME:REST;profB.phase=st.reverseB!=desiredReverseB?REVERSING:st.appliedB?REGIME:REST;
 if(!ok){st.ready=false;stopLocked(PWM_ERROR);}return ok;}

static bool routePauseReady(int64_t now,uint32_t elapsed,uint32_t pause){return elapsed>=pause&&now-zeroAUs>=int64_t(REV_DWELL_MS)*1000&&now-zeroBUs>=int64_t(REV_DWELL_MS)*1000;}
static bool routeDrive(int64_t now,uint16_t a,uint16_t b,bool ra,bool rb){
 // This is only called after a de-energized pause >= REV_DWELL_MS. Same direction and boost initialization as manual maneuver.
 if(now-zeroAUs<int64_t(REV_DWELL_MS)*1000||now-zeroBUs<int64_t(REV_DWELL_MS)*1000){stopLocked(PWM_ERROR);return false;}
 st.reverseA=desiredReverseA=ra;st.reverseB=desiredReverseB=rb;
 digitalWrite(AIN1,!ra?HIGH:LOW);digitalWrite(AIN2,ra?HIGH:LOW);digitalWrite(BIN1,!rb?HIGH:LOW);digitalWrite(BIN2,rb?HIGH:LOW);
 st.targetA=a;st.targetB=b;st.mask=3;lastRampUs=now;drivePaused=false;digitalWrite(STBY,HIGH);return true;
}
static void routeResume(int64_t now,uint32_t ms,bool moving=false){
 // Keep global node count/statistics/recovery budget. This node has already been counted.
 nodes.phase=NodeTracker::EXIT;nodes.exiting=true;nodes.exitAt=nodes.lastNodeMs=ms;nodes.originNode=true;nodes.junctionRun=nodes.badRun=0;nodes.lastBad=255;nodes.trackSeen=false;nodes.entryPending=nodes.entryAmbiguous=nodes.exitAmbiguous=false;nodes.entryUsed=nodes.ambiguousUsed=0;nodes.lastSide=nodes.searchSide=0;NodeTracker::resetCenter(nodes);nodes.seqSeen=true;nodes.lastSeq=lastLine.irSeq;nodes.previousOutcome=NodeTracker::HOLD;nodes.previousCommand={LineFollower::TRACK,0,0};
 st.reverseA=desiredReverseA=true;st.reverseB=desiredReverseB=false;digitalWrite(AIN1,LOW);digitalWrite(AIN2,HIGH);digitalWrite(BIN1,HIGH);digitalWrite(BIN2,LOW);
 precisionDrive=true;initialNodeLaunch=false;drivePaused=!moving;route.restart=!moving&&!route.plan.settings.adtMode;lineBad=1;lastLineUs=now;routePhase(MissionRoute::FOLLOW,ms);
}
// V190: continuous differential pivot; no boost and no restart on pattern changes.
static bool routePivotWheel(int64_t now){
 if(now-lastRampUs<int64_t(LOC_STEP_MS)*1000)return true;lastRampUs=now;
 bool ok=wheel(now,CH_A,AIN1,AIN2,st.targetA,desiredReverseA,st.appliedA,st.reverseA,zeroAUs,LOC_STEP)&&wheel(now,CH_B,BIN1,BIN2,st.targetB,desiredReverseB,st.appliedB,st.reverseB,zeroBUs,LOC_STEP);
 profA.phase=st.appliedA?REGIME:REST;profB.phase=st.appliedB?REGIME:REST;
 if(!ok){st.ready=false;stopLocked(PWM_ERROR);}return ok;
}
static void routePivotTick(int64_t now,uint32_t ms){using namespace MissionRoute;
 auto& z=route.pivotState;const auto& q=route.plan.settings;const bool left=turnLeft(route.plan,route.turnDelta);const uint8_t goal=route.turnDelta==2?2:1;
 if(ms-route.at>=(goal==2?q.pivotMax180:q.pivotMax)){routeEvent(ms,85);stopLocked(ROUTE_ACQUIRE_FAIL);return;}
 if(!route.seqSeen||route.lastSeq!=lastLine.irSeq){route.seqSeen=true;route.lastSeq=lastLine.irSeq;const uint8_t b=lastLine.bits;
  if(st.appliedA<routeCounts(25)||st.appliedB<routeCounts(25)){routePivotWheel(now);return;}
  // V191: ambiguity is a transition, not a branch or an immediate failure.
  // Preserve confirmed departure/branch count, discard any unconfirmed entry evidence.
  if(b==5||b==7){
   if(!z.ambiguous)routeEvent(ms,88);
   z.ambiguous=true;z.run=0;z.candidate=false;z.candidatePattern=255;z.approach=false;
   if(!z.armed)z.gap=0;
  }else if(b==0||b==1||b==4){
   if(z.ambiguous){z.ambiguous=false;routeEvent(ms,89);}
   if(z.candidate){routeEvent(ms,87);stopLocked(ROUTE_ACQUIRE_FAIL);return;}
   z.run=0;z.candidatePattern=255;
   // A new branch cannot be armed by lingering on the incoming edge of the previous one.
   if(b==0||!pivotIncoming(b,left))z.departureSeen=true;
   if(z.departureSeen&&z.gap<3)++z.gap;
   if(z.gap>=3&&!z.armed){z.armed=true;routeEvent(ms,81);}
   if(z.armed&&pivotIncoming(b,left))z.approach=true;
  }else if(pivotTrack(b)){
   if(z.ambiguous){z.ambiguous=false;routeEvent(ms,89);}
   if(!z.armed){z.gap=z.run=0;z.approach=z.departureSeen=false;z.candidatePattern=255;}
   else {
    if(pivotIncoming(b,left))z.approach=true;
    // Require directional entry; 000 alone and a return to the old center cannot select a branch.
    if(z.approach&&(b==2||pivotIncoming(b,left))){
     z.candidate=true;
     if(z.candidatePattern!=b){z.run=0;z.candidatePattern=b;}
     if(z.branches+1==goal){
      if(!z.fine){z.fine=true;st.targetA=st.targetB=routeCounts(q.pivotFinePWM);routeEvent(ms,83);}
      if(b==2||(st.appliedA==st.targetA&&st.appliedB==st.targetB&&++z.run>=q.alignSamples)){
       z.selected=true;++z.branches;routeEvent(ms,84);if(!routeCoast(now))return;routePhase(AFTER_TURN,ms);return;
      }
     }else if(++z.run>=q.alignSamples){++z.branches;routeEvent(ms,82);z.gap=z.run=0;z.armed=z.approach=z.departureSeen=z.candidate=false;z.candidatePattern=255;}
    }else if(z.candidate){routeEvent(ms,87);stopLocked(ROUTE_ACQUIRE_FAIL);return;}
    else {z.run=0;z.candidatePattern=255;}
   }
  }
  if(z.armed&&z.branches+1==goal&&z.approach&&!z.fine){z.fine=true;st.targetA=st.targetB=routeCounts(q.pivotFinePWM);routeEvent(ms,83);}
 }
 routePivotWheel(now);
}
#include "RecoveryIntegration.h"
// RC2: only the departure PWM matrix is taken from saved MEDIUM.
static NavProfile::Config departureConfig;
// Mismo perfil nominal que el diagnostico, con hitos comunes para ambos canales.
// Antes de esta funcion, routeTick valida plazo, sensores, obstaculo y sentido.
static bool timedAdt(){
 const auto& p=route.plan;
 return fuzzyMode()&&p.hybrid&&p.settings.adtMode==1&&!route.dynamicRun&&!p.pivot&&
        (route.turnDelta==1||route.turnDelta==3)&&p.settings.turnI==50&&p.settings.turnD==50;
}
static void adtRise(int64_t now,uint32_t elapsed){
 if(!route.rise.steps){
   profA.phase=profB.phase=BOOST_RISE;
   profA.level=st.targetA>BOOST_A?st.targetA:BOOST_A;
   profB.level=st.targetB>BOOST_B?st.targetB:BOOST_B;
 }
 if(!route.rise.due(elapsed))return;
 const bool ok=wheel(now,CH_A,AIN1,AIN2,profA.level,desiredReverseA,st.appliedA,st.reverseA,zeroAUs,BOOST_STEP)&&
               wheel(now,CH_B,BIN1,BIN2,profB.level,desiredReverseB,st.appliedB,st.reverseB,zeroBUs,BOOST_STEP);
 if(!ok){st.ready=false;stopLocked(PWM_ERROR);return;}
 profA.lastStep=profB.lastStep=now;
 if(route.rise.steps==6){
   if(st.appliedA!=profA.level||st.appliedB!=profB.level){stopLocked(ROUTE_UNCERTAIN);return;}
   profA.phase=profB.phase=BOOST_HOLD;
   profA.holdSince=profB.holdSince=now;
 }
}
static void routeTick(int64_t now,uint32_t ms){using namespace MissionRoute;
 const auto& q=route.plan.settings;const uint32_t elapsed=ms-route.at;const uint32_t correctionMs=route.plan.hybrid?q.hybridCorrection:q.acquireMoveMs;
 lastLine=lineReader();++lineSamples;
  fuzzyRecord();
  if(fuzzyMode()&&(route.phase==OBSTACLE_CONFIRM||route.phase==REVERSE_TRACK||route.phase==REVERSE_SETTLE||route.phase==REVERSE_CENTER||route.phase==REVERSE_CENTER_SETTLE)){fuzzyRecoveryTick(now,ms);return;}
  if(!lastLine.irFresh||lastLine.irAgeMs>missionConfig.irAge||lastLine.bits>7||(!route.plan.irOnly&&(!lastLine.frontFresh||lastLine.frontAgeMs>missionConfig.usAge))){stopLocked(LINE_STALE);return;}
 if((!route.plan.irOnly&&!fuzzyMode()&&lastLine.frontMm<=fuzzyLimit())||(fuzzyMode()&&lastLine.frontFresh&&lastLine.frontEcho==EchoState::VALID&&lastLine.frontCbfMm>0&&lastLine.frontCbfMm<=fuzzyLimit())){stopLocked(LINE_OBSTACLE);return;}
 if(!routeCalibrationSideClear(lastLine,ms)){stopLocked(ROUTE_SIDE_BLOCKED);return;}
 switch(route.phase){
 case APPROACH: {
  if(elapsed>=q.approachMax){stopLocked(ROUTE_TIMEOUT);return;}
  if(!route.seqSeen||route.lastSeq!=lastLine.irSeq){route.seqSeen=true;route.lastSeq=lastLine.irSeq;
   if(lastLine.bits==7){if(route.centerRun<255)++route.centerRun;}else {route.centerRun=0;if(lastLine.bits==0||lastLine.bits==5){stopLocked(ROUTE_UNCERTAIN);return;}auto c=NavProfile::command(route.plan.hybrid&&missionSlot!=1?approachLowConfig:missionConfig,lastLine.bits,0);if(c.decision!=LineFollower::TRACK){stopLocked(ROUTE_UNCERTAIN);return;}st.targetA=routeCounts(c.right);st.targetB=routeCounts(c.left);}
  }
  if(route.centerRun>=2){route.originConfirmed=true;route.approachSettled=profA.phase==REGIME&&profB.phase==REGIME&&st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30);route.approachReady=routeDynamicReady();routeEvent(ms,route.approachReady?(route.approachSettled?61:63):62);
   if(route.plan.centerOnly&&!route.plan.dynamic&&!route.plan.hybrid){stopLocked(ROUTE_APPROACH_DONE);return;}
   if(route.plan.centerOnly){routeBeginCenter(now,ms,!route.plan.hybrid,route.plan.hybrid);return;}
   route.targetHeading=direction(route.plan.points[0],route.plan.points[1]);route.turnDelta=delta(route.heading,route.targetHeading);
   if(route.turnDelta){const bool dyn=route.plan.dynamic||hybridExit(route.plan,1,route.turnDelta);routeBeginCenter(now,ms,dyn,route.plan.hybrid&&!dyn);return;}
   // First node is the origin, not a segment completion. Preserve movement only if stabilized.
   if(!route.approachReady){stopLocked(ROUTE_UNCERTAIN);return;}
   nodes=NodeTracker::initial(nodes.goal,true);nodes.exitAt=nodes.lastNodeMs=ms;nodes.seqSeen=true;nodes.lastSeq=lastLine.irSeq;precisionDrive=true;initialNodeLaunch=false;lastLineUs=now;routePhase(FOLLOW,ms);return;
  }
  routeSoft(now,routeCounts(q.centerBoostD),routeCounts(q.centerBoostI),q.centerBoostHold);return;
 }
 case BEFORE_CENTER:
  if(routePauseReady(now,elapsed,q.pauseMs)){if(!routeDrive(now,routeCounts(q.centerD),routeCounts(q.centerI),true,false))return;routePhase(CENTER,ms);}return;
 case CENTER:
  if(elapsed>=(route.centerMoving?(route.plan.hybrid?(route.dynamicRun?q.hybridExitCenter:(q.adtMode&&route.index==0&&route.plan.exterior?q.adtExteriorCenter:q.hybridStopCenter)):q.dynamicCenterMs):q.centerMs)){
   if(route.plan.hybrid&&route.centerMoving&&(st.appliedA!=routeCounts(30)||st.appliedB!=routeCounts(30))){stopLocked(ROUTE_UNCERTAIN);return;}
   if(route.plan.testCenterStop){
    // Ensayo de posicion longitudinal. Inhibir el giro y detener en rueda libre.
    if(!route.centerMoving||route.dynamicRun||!route.index){stopLocked(ROUTE_UNCERTAIN);return;}
    if(!routeCoast(now))return;
    stopLocked(ROUTE_CENTER_DONE);return;
   }
   if(route.plan.centerOnly){stopLocked(ROUTE_CENTER_DONE);return;}
   if(route.dynamicRun){const bool left=turnLeft(route.plan,route.turnDelta);st.targetA=routeCounts(q.turnD);st.targetB=routeCounts(q.turnI);desiredReverseA=desiredReverseB=left;lastRampUs=now;route.seqSeen=false;routePhase(TURN,ms);return;}
   if(!routeCoast(now))return;routePhase(BEFORE_TURN,ms);return;}
  // RC24: finish the bounded, calibrated move at a confirmed intermediate node.
  // White is an admissible transition after PWM settles; never extend the move.
  { const bool centerWhite=(lastLine.bits==0||lastLine.bits==5)&&q.adtMode==1&&fuzzyMode()&&route.plan.hybrid&&
    route.originConfirmed&&route.index>0&&route.centerMoving&&!route.dynamicRun&&route.centerSettled&&
    st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30)&&
    elapsed<q.hybridStopCenter;
  if((lastLine.bits==0||lastLine.bits==5)&&!centerWhite){stopLocked(ROUTE_UNCERTAIN);return;} }
  if(route.centerMoving){if(routeDynamicWheel(now)&&route.plan.hybrid&&!route.centerSettled&&st.appliedA==routeCounts(30)&&st.appliedB==routeCounts(30)){route.centerSettled=true;routeEvent(ms,75);}}else routeSoft(now,routeCounts(q.centerBoostD),routeCounts(q.centerBoostI),q.centerBoostHold);return;
 case BEFORE_TURN:
  if(routePauseReady(now,elapsed,q.pauseMs)){if(route.plan.pivot&&!(pivotTrack(lastLine.bits)||lastLine.bits==7)){stopLocked(ROUTE_UNCERTAIN);return;}const bool left=turnLeft(route.plan,route.turnDelta);if(!routeDrive(now,routeCounts(route.plan.pivot?q.pivotCoarsePWM:q.turnD),routeCounts(route.plan.pivot?q.pivotCoarsePWM:q.turnI),left,left))return;route.seqSeen=false;routePhase(TURN,ms);if(route.plan.pivot)routeEvent(ms,80);}return;
 case TURN:
  if(route.plan.pivot&&!route.dynamicRun){routePivotTick(now,ms);return;}
  if(route.plan.hybrid&&(!route.seqSeen||route.lastSeq!=lastLine.irSeq)){route.seqSeen=true;route.lastSeq=lastLine.irSeq;// Antes se aceptaba un lateral aun con ambas ruedas en cero.
   const bool away=timedAdt()?route.departure.sample(lastLine.bits,
     st.appliedA>=routeCounts(25)&&st.appliedB>=routeCounts(25)):
     (lastLine.bits!=2&&lastLine.bits!=7);
   if(!route.turnDeparted&&away){route.turnDeparted=true;routeEvent(ms,73);}}
  if(elapsed>=(route.dynamicRun?(route.plan.hybrid?hybridTurnMs(route.plan,route.turnDelta):dynamicTurnMs(route.plan,route.turnDelta)):turnMs(route.plan,route.turnDelta))){
   if(route.dynamicRun&&(st.reverseA!=desiredReverseA||st.reverseB!=desiredReverseB||st.appliedA!=st.targetA||st.appliedB!=st.targetB)){stopLocked(ROUTE_UNCERTAIN);return;}
   if(timedAdt()&&(profA.phase!=REGIME||profB.phase!=REGIME||
      st.appliedA!=st.targetA||st.appliedB!=st.targetB)){stopLocked(ROUTE_UNCERTAIN);return;}
   if(route.plan.hybrid&&!route.turnDeparted){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
   if(route.plan.turnTest&&!route.plan.hybrid){route.uncertain=true;stopLocked(ROUTE_TURN_TEST_DONE);return;}
   if(!routeCoast(now))return;routePhase(AFTER_TURN,ms);return;}
  if(route.dynamicRun){routeDynamicWheel(now);return;}
  if(timedAdt()&&route.rise.steps<6){adtRise(now,elapsed);return;}
  // Match manual 50% maneuver: 20 ms ramp, 51 counts, individual boost, 200 ms hold.
  {const bool old=customNav;const auto rs=rampStep,rm=rampMs,bh=boostHoldMs;customNav=false;rampStep=LOC_STEP;rampMs=LOC_STEP_MS;boostHoldMs=200;
   if(eligibleBoost(now,profA,st.targetA,st.appliedA,desiredReverseA,st.reverseA,zeroAUs))beginBoost(profA,st.targetA,BOOST_A,now);
   if(eligibleBoost(now,profB,st.targetB,st.appliedB,desiredReverseB,st.reverseB,zeroBUs))beginBoost(profB,st.targetB,BOOST_B,now);
   bool ok=profileWheel(now,CH_A,AIN1,AIN2,st.targetA,desiredReverseA,st.appliedA,st.reverseA,zeroAUs,profA)&&profileWheel(now,CH_B,BIN1,BIN2,st.targetB,desiredReverseB,st.appliedB,st.reverseB,zeroBUs,profB);customNav=old;rampStep=rs;rampMs=rm;boostHoldMs=bh;if(!ok){st.ready=false;stopLocked(PWM_ERROR);}}return;
 case AFTER_TURN:
  if(routePauseReady(now,elapsed,q.pauseMs)){route.seqSeen=false;route.centerRun=0;route.acquireMoved=route.acquireDriving=route.correctionSettled=false;route.correctionSide=0;route.correctionFine=false;routePhase(ACQUIRE,ms);}return;
 case ACQUIRE:
  if(q.adtMode){
   // ADT: bounded forward correction, no blind search, no node counting in ACQUIRE.
   if(elapsed>=q.acquireMax){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
   const uint8_t b=lastLine.bits;
   // Contextual departure: 111 at a known junction is not a second node.
   // Normal ADT missions only. Keep the actual 010 acquisition requirement.
   if(b==7&&q.adtMode==1&&fuzzyMode()&&route.plan.hybrid&&
      !route.plan.turnTest&&!route.plan.centerOnly&&!route.plan.testCenterStop&&
      route.originConfirmed&&!route.uncertain&&!nodes.positionUncertain&&route.turnDeparted&&
      (route.index>0||route.plan.resumeCheckpoint)&&route.index+1<route.plan.size&&
      (route.turnDelta==1||route.turnDelta==3)){
    constexpr uint32_t junctionExitMaxMs=300;
    if(route.acquireDriving){
     if(!route.acquireMoved||route.pivotState.stablePattern!=7||
        ms-route.acquireDriveAt>=junctionExitMaxMs){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
     routeDynamicWheel(now);return;
    }
    if(route.acquireMoved){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
    if(route.seqSeen&&route.lastSeq==lastLine.irSeq)return;
    route.seqSeen=true;route.lastSeq=lastLine.irSeq;
    if(route.pivotState.stablePattern!=7){route.pivotState.stablePattern=7;route.centerRun=0;}
    if(!route.centerRun)route.centerAt=ms;if(route.centerRun<255)++route.centerRun;
    if(route.centerRun<q.alignSamples||ms-route.centerAt<q.alignMs)return;
    if(st.appliedA||st.appliedB||!routePauseReady(now,elapsed,0)){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
    routeEvent(ms,90);
    const auto c=NavProfile::command(departureConfig,2,1);
    if(!routeDrive(now,routeCounts(c.right),routeCounts(c.left),true,false))return;
    route.acquireMoved=route.acquireDriving=true;route.acquireDriveAt=ms;route.centerRun=0;
    routeEvent(ms,91);return;
   }
   if(!adtTrack(b)){
    // RC21: wait on a fresh all-white reading before energizing ADT.
    // Existing acquireMax remains live; no unobserved motion or restart.
    if(q.adtMode==1&&fuzzyMode()&&!route.acquireDriving&&b==0){route.centerRun=0;route.pivotState.stablePattern=255;route.seqSeen=true;route.lastSeq=lastLine.irSeq;return;}
    stopLocked(ROUTE_ACQUIRE_FAIL);return;
   }
   const bool fresh=!route.seqSeen||route.lastSeq!=lastLine.irSeq;
   if(!route.acquireDriving){
    if(!fresh)return;route.seqSeen=true;route.lastSeq=lastLine.irSeq;
    if(q.adtMode==2&&b!=q.adtStartPattern){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
    if(route.pivotState.stablePattern!=b){route.pivotState.stablePattern=b;route.centerRun=0;}
    if(!route.centerRun)route.centerAt=ms;if(route.centerRun<255)++route.centerRun;
    if(route.centerRun<q.alignSamples||ms-route.centerAt<q.alignMs)return;
    routeEvent(ms,90);
    if(route.plan.turnTest){route.heading=route.targetHeading;++route.turns;stopLocked(ROUTE_TURN_TEST_DONE);return;}
    const auto c=NavProfile::command(fuzzyMode()?departureConfig:missionConfig,b,1);
    if(!routeDrive(now,routeCounts(c.right),routeCounts(c.left),true,false))return;
    // RC25. El lateral estable solo autoriza la salida guiada. No acredita
    // rumbo, nodo ni fin del giro, tampoco despues de un checkpoint.
    route.acquireDriving=true;route.acquireDriveAt=ms;route.centerRun=0;routeEvent(ms,91);return;
   }
   if(fresh){route.seqSeen=true;route.lastSeq=lastLine.irSeq;
    const auto c=NavProfile::command(fuzzyMode()?departureConfig:missionConfig,b,1);
    st.targetA=routeCounts(c.right);st.targetB=routeCounts(c.left);
    if(route.pivotState.stablePattern!=b){route.pivotState.stablePattern=b;routeEvent(ms,92);}
    if(b!=2||ms-route.acquireDriveAt<150)route.centerRun=0;
    else {if(!route.centerRun)route.centerAt=ms;if(route.centerRun<255)++route.centerRun;}
    if(route.centerRun>=q.alignSamples&&ms-route.centerAt>=q.alignMs){
     routeEvent(ms,93);if(q.adtMode==2){stopLocked(ADT_EXIT_DONE);return;}
     route.heading=route.targetHeading;++route.turns;routeResume(now,ms,true);return;
    }
   }
   // Continuous precision ramp; no unconditional 55/55 boost or pulse restart.
   routeDynamicWheel(now);return;
  }
  if(route.plan.pivot&&!route.dynamicRun){
   if(elapsed>=q.acquireMax||!route.pivotState.selected){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
   if(route.seqSeen&&route.lastSeq==lastLine.irSeq)return;route.seqSeen=true;route.lastSeq=lastLine.irSeq;
   auto& z=route.pivotState;const uint8_t b=lastLine.bits;
   if(!pivotTrack(b)){route.centerRun=0;z.stablePattern=255;return;}
   if(z.stablePattern!=b){route.centerRun=0;z.stablePattern=b;}
   if(!route.centerRun)route.centerAt=ms;if(route.centerRun<255)++route.centerRun;
   if(route.centerRun>=q.alignSamples&&ms-route.centerAt>=q.alignMs){route.heading=route.targetHeading;++route.turns;routeEvent(ms,b==2?40:86);if(route.plan.turnTest){stopLocked(ROUTE_TURN_TEST_DONE);return;}routeResume(now,ms);}return;
  }
  if(elapsed>=q.acquireMax){route.uncertain=true;stopLocked(ROUTE_ACQUIRE_FAIL);return;}
  if(route.acquireDriving&&ms-route.acquireDriveAt>=correctionMs){
   if(!route.plan.hybrid){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
   // V188: expire ONLY the motor budget. Keep the original ACQUIRE deadline.
   if(!routeCoast(now))return;
   route.acquireDriving=false;route.centerRun=0;route.correctionSettled=false;
   route.seqSeen=true;route.lastSeq=lastLine.irSeq;routeEvent(ms,43);return;
  }
  if(route.seqSeen&&route.lastSeq==lastLine.irSeq)return;route.seqSeen=true;route.lastSeq=lastLine.irSeq;
  // Hybrid: single bounded forward-wheel correction on visible line, no blind search.
  if(route.plan.hybrid){
   const uint8_t side=(lastLine.bits==4||lastLine.bits==6)?1:(lastLine.bits==1||lastLine.bits==3)?2:0;
   const bool fine=lastLine.bits==3||lastLine.bits==6;
   const uint16_t correctionTarget=routeCounts(fine?q.hybridCorrectionFinePWM:q.hybridCorrectionPWM);
   if(route.acquireDriving){
    if(lastLine.bits==2){if(!routeCoast(now))return;route.acquireDriving=false;route.centerRun=0;routeEvent(ms,42);return;}
    if(!side||side!=route.correctionSide){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
    // V189: change the target on the same wheel, never restart the boost or motor budget.
    if(fine!=route.correctionFine){
     route.correctionFine=fine;
     auto& profile=side==2?profA:profB;
     profile.phase=REGIME; // cancel a pending/active impulse, including BOOST_HOLD
     if(side==2)st.targetA=correctionTarget;else st.targetB=correctionTarget;
     routeEvent(ms,fine?45:46);
    }
    // A correction beginning near the center is capped at fine PWM, including its initial rise.
    const uint16_t floor=routeCounts(fine?q.hybridCorrectionFinePWM:q.hybridCorrectionBoost);
    routeSoft(now,floor,floor,q.hybridCorrectionHold);return;
   }
   if(route.acquireMoved&&!route.correctionSettled){
    // No new drive after the single correction. Count only fresh samples after coast + dwell.
    const int64_t dwell=int64_t(q.pauseMs+lastLine.irAgeMs)*1000;
    if(now-zeroAUs<dwell||now-zeroBUs<dwell){route.centerRun=0;return;}
    route.correctionSettled=true;routeEvent(ms,44);
   }
   if(lastLine.bits!=2){route.centerRun=0;if(correctionMs&&!route.acquireMoved&&side){
    // A=right, B=left. A visible line on the right requires the LEFT wheel forward, and vice versa.
    if(!routeDrive(now,side==2?correctionTarget:0,side==1?correctionTarget:0,true,false))return;
    route.acquireMoved=route.acquireDriving=true;route.correctionSide=side;route.correctionFine=fine;route.acquireDriveAt=ms;routeEvent(ms,41);routeEvent(ms,fine?45:46);
   }return;}
   if(!route.centerRun)route.centerAt=ms;if(route.centerRun<255)++route.centerRun;
   if(route.centerRun>=q.alignSamples&&ms-route.centerAt>=q.alignMs){route.heading=route.targetHeading;++route.turns;routeEvent(ms,40);if(route.plan.turnTest){stopLocked(ROUTE_TURN_TEST_DONE);return;}routeResume(now,ms);}return;
  }
  // Default stationary. Optional single bounded correction on an already visible tracking line.
  if(route.acquireDriving){
    if(lastLine.bits==2){if(!routeCoast(now))return;route.acquireDriving=false;route.centerRun=0;routeEvent(ms,42);return;}
    auto c=NavProfile::command(missionConfig,lastLine.bits,2);if(c.decision!=LineFollower::TRACK||ms-route.acquireDriveAt>=q.acquireMoveMs){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
    st.targetA=routeCounts(c.right);st.targetB=routeCounts(c.left);
    if(now-lastRampUs>=10000){lastRampUs=now;if(!wheel(now,CH_A,AIN1,AIN2,st.targetA,true,st.appliedA,st.reverseA,zeroAUs,102)||!wheel(now,CH_B,BIN1,BIN2,st.targetB,false,st.appliedB,st.reverseB,zeroBUs,102)){st.ready=false;stopLocked(PWM_ERROR);}}return;
  }
  if(lastLine.bits!=2){route.centerRun=0;auto c=NavProfile::command(missionConfig,lastLine.bits,2);if(q.acquireMoveMs&&!route.acquireMoved&&c.decision==LineFollower::TRACK){if(!routeDrive(now,routeCounts(c.right),routeCounts(c.left),true,false))return;route.acquireMoved=route.acquireDriving=true;route.acquireDriveAt=ms;routeEvent(ms,41);}return;}
  if(!route.centerRun)route.centerAt=ms;if(route.centerRun<255)++route.centerRun;
  if(route.centerRun>=q.alignSamples&&ms-route.centerAt>=q.alignMs){route.heading=route.targetHeading;++route.turns;routeEvent(ms,40);routeResume(now,ms);}return;
 default:stopLocked(ROUTE_UNCERTAIN);return;
 }
}
static void checkLocked(int64_t now){
  if(st.result!=RUNNING)return;
  if((!st.locomotion||locDurationMs!=0)&&now-startedUs >= (int64_t)(st.locomotion?locDurationMs:TEST_MS)*1000){stopLocked(route.enabled?ROUTE_TIMEOUT:COMPLETE);return;}
  if(now-lastLeaseUs >= (int64_t)(st.locomotion?LOC_LEASE_MS:LEASE_MS)*1000){stopLocked(LEASE_LOST);return;}
  if(!st.locomotion)return;
  if(route.enabled&&route.phase!=MissionRoute::FOLLOW){auto a=st.appliedA,b=st.appliedB;auto pa=profA.phase,pb=profB.phase;bool ra=st.reverseA,rb=st.reverseB;routeTick(now,uint32_t((now-startedUs)/1000));if(active.load()&&(a!=st.appliedA||b!=st.appliedB||pa!=profA.phase||pb!=profB.phase||ra!=st.reverseA||rb!=st.reverseB))routeEvent(uint32_t((now-startedUs)/1000),70);return;}
  if(customNav&&lineReader){const uint32_t ms=uint32_t((now-startedUs)/1000);
    if(ms-nodes.lastNodeMs>=missionConfig.segmentMax){stopLocked(LINE_SEGMENT_TIMEOUT);return;}
    // Deadline enforcement at guard cadence, independently of the edited sampling period.
    if(nodes.entryAmbiguous&&ms-nodes.entryAt>=missionConfig.entry101-nodes.entryUsed){nodes.maxEntry101=ms-nodes.entryAt>nodes.maxEntry101?ms-nodes.entryAt:nodes.maxEntry101;NodeTracker::rejectEntry(nodes);stopLocked(LINE_AMBIGUOUS);return;}
    if(nodes.exitAmbiguous&&ms-nodes.ambiguousAt>=missionConfig.exit101-nodes.ambiguousUsed){nodes.maxExit101=ms-nodes.ambiguousAt>nodes.maxExit101?ms-nodes.ambiguousAt:nodes.maxExit101;stopLocked(LINE_AMBIGUOUS);return;}
    if(nodes.exiting&&ms-nodes.exitAt>=missionConfig.maxExit){nodes.maxExitDuration=ms-nodes.exitAt;stopLocked(LINE_EXIT_TIMEOUT);return;}
    if(NodeTracker::recoveryPhase(nodes.phase)&&(ms-nodes.lostAt>=missionConfig.recoveryMs||(nodes.phase==NodeTracker::SEARCH&&ms-nodes.searchAt>=missionConfig.searchMs))){stopLocked(LINE_RECOVERY_TIMEOUT);return;}
  }
  if(lineReader && now-lastLineUs>=int64_t(customNav?(NodeTracker::recoveryPhase(nodes.phase)?missionConfig.recoveryPeriod:NodeTracker::precision(nodes)?missionConfig.crossPeriod:missionConfig.period):LineFollower::periodMs(NodeTracker::effectiveBase(nodes,lineBase)))*1000){
    const uint32_t gap=uint32_t(now-lastLineUs);if(gap>lineGapMax)lineGapMax=gap;
    lastLineUs=now;lastLine=lineReader();++lineSamples;
    const bool irOnly=route.enabled&&route.plan.irOnly;
    fuzzyRecord();
     const auto cmd=fuzzyMode()?LineFollower::patternCommand(lastLine.bits,lineBase):LineFollower::decide(lastLine,lineBase,irOnly);lastDecision=cmd.decision;
    if(customNav&&(lastLine.irAgeMs>missionConfig.irAge||(!irOnly&&lastLine.frontAgeMs>missionConfig.usAge))){stopLocked(LINE_STALE);return;}
    if(fuzzyMode()&&!lastLine.irFresh){stopLocked(LINE_STALE);return;}
     if(customNav&&lastLine.frontFresh&&((fuzzyMode()&&lastLine.frontEcho==EchoState::VALID&&lastLine.frontCbfMm>0&&lastLine.frontCbfMm<=fuzzyLimit())||(!fuzzyMode()&&!irOnly&&lastLine.frontMm<=fuzzyLimit()))){if(fuzzyMode())fuzzyStartObstacle(now,uint32_t((now-startedUs)/1000));else stopLocked(LINE_OBSTACLE);return;}
     if(fuzzyMode()&&!fuzzySpeed()){stopLocked(LINE_STALE);return;}
    if(cmd.decision==LineFollower::STALE||cmd.decision==LineFollower::OBSTACLE){stopLocked(cmd.decision==LineFollower::STALE?LINE_STALE:LINE_OBSTACLE);return;}
    const auto previousPhase=nodes.phase;
    if(previousPhase!=NodeTracker::FOLLOW||!MissionRoute::adtTrack(lastLine.bits))
      steerMemory=LineDamping::Memory{};
    const bool wasPrecision=NodeTracker::precision(nodes);
    // A line loss outside a junction is recoverable, not a permanent route error.
    const bool rc13Eligible=fuzzyMode()&&!route.uncertain&&!nodes.positionUncertain&&
      (previousPhase==NodeTracker::FOLLOW||previousPhase==NodeTracker::ALIGN)&&nodes.trackSeen&&
      !nodes.junctionRun&&!nodes.entryPending&&!nodes.entryAmbiguous&&!nodes.exitAmbiguous&&
      lastLine.bits==0&&(!nodes.seqSeen||nodes.lastSeq!=lastLine.irSeq);
    const auto nav=NodeTracker::step(nodes,lastLine,lineBase,uint32_t((now-startedUs)/1000),customNav?(fuzzyMode()&&nodes.exiting?&departureConfig:&missionConfig):nullptr,irOnly||fuzzyMode());
    // Keep uncertainty during recovery; release ONLY its own latch after the
    // existing tracker confirms stable 010 and returns to FOLLOW.
    if(!NodeTracker::recoveryPhase(previousPhase)&&nodes.phase==NodeTracker::LOST_WAIT)
      nodes.checkpointTransient=rc13Eligible;
    if(nodes.checkpointTransient&&previousPhase==NodeTracker::RECOVERY_ALIGN&&nodes.phase==NodeTracker::FOLLOW){
      if(nav.outcome==NodeTracker::APPLY&&(lastLine.bits==2||(!nodes.recoverySearched&&MissionRoute::adtTrack(lastLine.bits)))&&!nodes.exiting&&!nav.counted){
        nodes.positionUncertain=false;route.uncertain=false;
      }
      nodes.checkpointTransient=false;
    }
    
    if(previousPhase!=nodes.phase){
      if(route.enabled)routeEvent(uint32_t((now-startedUs)/1000),uint8_t(50+nodes.phase));
      if(nodes.phase==NodeTracker::NODE_CANDIDATE)record(now,35);
      if(nodes.phase==NodeTracker::LOST_WAIT)record(now,31);
      else if(nodes.phase==NodeTracker::SEARCH)record(now,32);
      else if(nodes.phase==NodeTracker::RECOVERY_ALIGN)record(now,33);
      else if(nodes.phase==NodeTracker::FOLLOW&&NodeTracker::recoveryPhase(previousPhase))record(now,34);
    }
    if(route.enabled&&nodes.positionUncertain)route.uncertain=true;
    if(nav.counted){record(now,30);if(route.enabled){
      ++route.index;routeEvent(uint32_t((now-startedUs)/1000),30);
      if(route.uncertain){stopLocked(ROUTE_UNCERTAIN);return;}
      if(route.index+1<route.plan.size){const int h=MissionRoute::direction(route.plan.points[route.index],route.plan.points[route.index+1]);if(h<0){stopLocked(ROUTE_UNCERTAIN);return;}route.targetHeading=h;route.turnDelta=MissionRoute::delta(route.heading,h);if(route.turnDelta){routeBeginCenter(now,uint32_t((now-startedUs)/1000),route.plan.dynamic,route.plan.hybrid);return;}}
    }} // evento de nodo confirmado
    switch(nav.outcome){
      case NodeTracker::DONE:stopLocked(LINE_JUNCTION);return;
      case NodeTracker::LOST:stopLocked(LINE_LOST);return;
      case NodeTracker::AMBIGUOUS:stopLocked(LINE_AMBIGUOUS);return;
      case NodeTracker::TIMEOUT:stopLocked(LINE_EXIT_TIMEOUT);return;
      case NodeTracker::RECOVERY_TIMEOUT:stopLocked(LINE_RECOVERY_TIMEOUT);return;
      case NodeTracker::RECOVERY_UNCERTAIN:stopLocked(LINE_RECOVERY_UNCERTAIN);return;
      case NodeTracker::RECOVERY_BLOCKED:stopLocked(LINE_RECOVERY_BLOCKED);return;
      case NodeTracker::PAUSE:
        initialNodeLaunch=false;route.restart=false;
        // Coast, not active braking; keep the mission lease active but disable drive.
        if(!drivePaused){digitalWrite(STBY,LOW);if(!pwm(CH_A,0)||!pwm(CH_B,0)){st.ready=false;stopLocked(PWM_ERROR);return;}
          st.appliedA=st.appliedB=st.targetA=st.targetB=0;profA=StartProfile{};profB=StartProfile{};zeroAUs=zeroBUs=now;drivePaused=true;record(now,2);}
        lineBad=1;return;
      case NodeTracker::HOLD:lineBad=1;return;
      case NodeTracker::APPLY:break;
    }
    lineBad=0;
    // No new impulse in intermediate crossings/search/alignment; initial origin launch is the sole exception.
    if(route.restart&&profA.phase==REGIME&&profB.phase==REGIME&&st.appliedA==st.targetA&&st.appliedB==st.targetB)route.restart=false;
    const bool nextPrecision=!route.restart&&(wasPrecision||NodeTracker::precision(nodes)||drivePaused);
    if(nextPrecision&&!precisionDrive){profA=StartProfile{};profB=StartProfile{};lastRampUs=now-10000;}
    precisionDrive=nextPrecision;
    // One launch from rest at the declared origin only. Never boost at later crossings.
    if(initialNodeLaunch){
      // RC4: only fuzzy interior-origin launches. Preserve the original rule elsewhere.
      const bool rc4Interior=fuzzyMode()&&!route.plan.exterior&&route.phase==MissionRoute::FOLLOW&&route.index==0;
      const bool rc4Centered=(lastLine.bits==7&&nodes.exiting&&nodes.phase==NodeTracker::EXIT)||
          (MissionRoute::adtTrack(lastLine.bits)&&((nodes.exiting&&nodes.phase==NodeTracker::ALIGN)||
            (!nodes.exiting&&nodes.phase==NodeTracker::FOLLOW&&!nodes.junctionRun&&!nodes.entryPending)));
      const bool patternEndsLaunch=rc4Interior?!rc4Centered:(lastLine.bits!=7||nodes.phase!=NodeTracker::EXIT);
      const bool timeEndsLaunch=now-startedUs>=(customNav?int64_t(missionConfig.launchMs)*1000:INITIAL_NODE_LAUNCH_US);
      const bool regimeEndsLaunch=profA.phase==REGIME&&profB.phase==REGIME;
      if(patternEndsLaunch||nodes.count!=0||timeEndsLaunch||regimeEndsLaunch)initialNodeLaunch=false;
    }
    if(drivePaused){drivePaused=false;lastRampUs=now-10000;digitalWrite(STBY,HIGH);}
    if(nav.command.left!=nav.command.right)++lineCorrections;
    // Reduce toward common centering PWM at a candidate turning node.
    bool slowForTurn=false;
    if(route.enabled&&route.plan.hybrid&&missionSlot>1&&route.index+2<route.plan.size&&!nodes.exiting&&!NodeTracker::recoveryPhase(nodes.phase)&&(nodes.junctionRun||nodes.entryPending)){
      int incoming=MissionRoute::direction(route.plan.points[route.index],route.plan.points[route.index+1]);int outgoing=MissionRoute::direction(route.plan.points[route.index+1],route.plan.points[route.index+2]);slowForTurn=incoming>=0&&outgoing>=0&&incoming!=outgoing;
    }
    if(route.enabled&&route.plan.hybrid&&slowForTurn&&!route.preCenterSlow)routeEvent(uint32_t((now-startedUs)/1000),74);
    route.preCenterSlow=slowForTurn;
    auto guided=nav.command;
     // The same tick that confirms a node can also command its straight exit.
     if(fuzzyMode()&&nav.counted&&nodes.exiting){guided.left=departureConfig.nodeI;guided.right=departureConfig.nodeD;}
     const bool regularTrack=previousPhase==NodeTracker::FOLLOW&&nodes.phase==NodeTracker::FOLLOW&&
       !nodes.exiting&&!nodes.entryPending&&!nodes.entryAmbiguous&&!nodes.exitAmbiguous&&!nav.counted;
     if(fuzzyMode()&&!wasPrecision&&!NodeTracker::precision(nodes)&&!initialNodeLaunch&&!slowForTurn&&route.fuzzy.profile>=1&&route.fuzzy.profile<=3&&MissionRoute::adtTrack(lastLine.bits)){
       // RC12: when the NEXT node requires a turn, prepare throughout its incoming
       // segment. MEDIUM is a ceiling, never a floor; a LOW fuzzy request wins.
       bool turnAhead=false;
       if(route.plan.hybrid&&route.index+2<route.plan.size){
         const int incoming=MissionRoute::direction(route.plan.points[route.index],route.plan.points[route.index+1]);
         const int outgoing=MissionRoute::direction(route.plan.points[route.index+1],route.plan.points[route.index+2]);
         turnAhead=incoming>=0&&outgoing>=0&&incoming!=outgoing;
       }
       const uint8_t effectiveSlot=turnAhead&&route.fuzzy.profile>2?2:route.fuzzy.profile;
       const auto& cfg=fuzzyProfiles[effectiveSlot-1];
       guided=NavProfile::command(cfg,lastLine.bits,0);
       if(regularTrack){
         guided=LineDamping::update(steerMemory,route.steering,lastLine.bits,lastLine.irSeq,
           uint32_t((now-startedUs)/1000),NavProfile::command(cfg,2,0),guided,route.plan.smoothFollow);
       }else steerMemory=LineDamping::Memory{};
     }else steerMemory=LineDamping::Memory{};
     // RC14: keep bounded recovery, but align with the saved MEDIUM crossing matrix.
     // No change to search arcs, stop conditions, or normal fuzzy control.
     if(fuzzyMode()&&!slowForTurn&&!initialNodeLaunch&&nav.outcome==NodeTracker::APPLY&&
        (nodes.phase==NodeTracker::RECOVERY_ALIGN||previousPhase==NodeTracker::RECOVERY_ALIGN)&&
        MissionRoute::adtTrack(lastLine.bits)){
       guided=NavProfile::command(fuzzyProfiles[1],lastLine.bits,1);
     }
     const uint16_t a=slowForTurn?routeCounts(30):(uint32_t(customNav&&initialNodeLaunch?(fuzzyMode()?departureConfig.launchD:missionConfig.launchD):guided.right)*PWM_MAX+50)/100,b=slowForTurn?routeCounts(30):(uint32_t(customNav&&initialNodeLaunch?(fuzzyMode()?departureConfig.launchI:missionConfig.launchI):guided.left)*PWM_MAX+50)/100;
    if(a!=st.targetA||b!=st.targetB){st.targetA=a;st.targetB=b;record(now,1);}
  }
  // No avanzar la rampa mientras esperamos confirmar un patron no valido.
  if(lineReader&&lineBad)return;
  uint16_t a=st.appliedA,b=st.appliedB;
  bool ra=st.reverseA,rb=st.reverseB;
  Phase pa=profA.phase,pb=profB.phase;
  bool ok=true;
  if(lineReader&&precisionDrive&&!initialNodeLaunch){
    const bool slowRamp=NodeTracker::recoveryPhase(nodes.phase)||lineBase==LineFollower::SLOW_BASE;
    const uint16_t navRampMs=customNav?(NodeTracker::recoveryPhase(nodes.phase)?missionConfig.recoveryRamp:missionConfig.crossRampMs):(slowRamp?LineFollower::SLOW_RAMP_MS:rampMs);
    const uint16_t navRampStep=customNav?(NodeTracker::recoveryPhase(nodes.phase)?missionConfig.recoveryStep:missionConfig.crossRampStep):(slowRamp?LineFollower::SLOW_RAMP_STEP:rampStep);
    if(now-lastRampUs>=int64_t(navRampMs)*1000){lastRampUs=now;
      // Use selected profile ramp at crossings; fast slow ramp only for recovery/Slow.
      // Keep forward polarity and never boost at intermediate crossings.
      ok=wheel(now,CH_A,AIN1,AIN2,st.targetA,desiredReverseA,st.appliedA,st.reverseA,zeroAUs,navRampStep)&&wheel(now,CH_B,BIN1,BIN2,st.targetB,desiredReverseB,st.appliedB,st.reverseB,zeroBUs,navRampStep);
      profA.phase=st.appliedA?REGIME:REST;profB.phase=st.appliedB?REGIME:REST;profA.lastStep=profB.lastStep=now;
    }
  }else if(compensatedMode){
    // Dos ruedas en reposo, solicitadas en el mismo sentido fisico: perfil 55/55.
    bool ea=eligibleBoost(now,profA,st.targetA,a,desiredReverseA,ra,zeroAUs);
    bool eb=eligibleBoost(now,profB,st.targetB,b,desiredReverseB,rb,zeroBUs);
    bool both=ea&&eb&&(desiredReverseA!=desiredReverseB);
    if(ea)beginBoost(profA,st.targetA,customNav?uint16_t(((both?missionConfig.boostBothD:missionConfig.boostD)*PWM_MAX+50)/100):(both?BOOST_BOTH:BOOST_A),now);
    if(eb)beginBoost(profB,st.targetB,customNav?uint16_t(((both?missionConfig.boostBothI:missionConfig.boostI)*PWM_MAX+50)/100):BOOST_B,now);
    ok=profileWheel(now,CH_A,AIN1,AIN2,st.targetA,desiredReverseA,st.appliedA,st.reverseA,zeroAUs,profA)&&profileWheel(now,CH_B,BIN1,BIN2,st.targetB,desiredReverseB,st.appliedB,st.reverseB,zeroBUs,profB);
  }else if(now-lastRampUs>=int64_t(rampMs)*1000){
    lastRampUs=now;
    ok=wheel(now,CH_A,AIN1,AIN2,st.targetA,desiredReverseA,st.appliedA,st.reverseA,zeroAUs,rampStep)&&wheel(now,CH_B,BIN1,BIN2,st.targetB,desiredReverseB,st.appliedB,st.reverseB,zeroBUs,rampStep);
  }
  if(!ok){st.ready=false;stopLocked(PWM_ERROR);return;}
  st.mask=((st.appliedA||st.targetA)?1:0)|((st.appliedB||st.targetB)?2:0);
  if(a!=st.appliedA||b!=st.appliedB||ra!=st.reverseA||rb!=st.reverseB||pa!=profA.phase||pb!=profB.phase)record(now,2);
}
static void worker(void*){
  for(;;){
    ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    while(active.load()){
      if(lock()){const int64_t now=esp_timer_get_time();
        if(prevControlUs){const uint32_t gap=uint32_t(now-prevControlUs);if(gap>controlGapMax)controlGapMax=gap;}
        prevControlUs=now;checkLocked(now);controlTiming.observe(uint32_t(esp_timer_get_time()-now));unlock();}
      if(active.load())vTaskDelay(pdMS_TO_TICKS(10)>0?pdMS_TO_TICKS(10):1);
    }
  }
}
// R12: reserve once for the active engine. Capacities and record layout unchanged.
static bool reserveBuffers(){
  if(navTrace && routeEvents && calibrationLog)return true;
  auto* n=new(std::nothrow) Trace[NAV_TRACE_CAP]{};
  auto* r=new(std::nothrow) MissionRoute::Event[MissionRoute::EVENT_CAP]{};
  auto* c=new(std::nothrow) Calibration[CAL_LOG_CAP]{};
  if(!n||!r||!c){delete[] n;delete[] r;delete[] c;return false;}
  navTrace=n;routeEvents=r;calibrationLog=c;trace=n;return true;
}
static bool init(){
  earlySafe();
  if(!reserveBuffers())return false;
  mux=xSemaphoreCreateMutex();if(!mux)return false;
  ledc_timer_config_t t{};t.speed_mode=MODE;t.timer_num=TIMER;t.duty_resolution=LEDC_TIMER_10_BIT;t.freq_hz=PWM_HZ;t.clk_cfg=LEDC_AUTO_CLK;
  if(ledc_timer_config(&t)!=ESP_OK)return false;
  ledc_channel_config_t c{};c.speed_mode=MODE;c.timer_sel=TIMER;c.intr_type=LEDC_INTR_DISABLE;c.duty=0;c.hpoint=0;c.channel=CH_A;c.gpio_num=PWMA;
  if(ledc_channel_config(&c)!=ESP_OK)return false;
  c.channel=CH_B;c.gpio_num=PWMB;if(ledc_channel_config(&c)!=ESP_OK)return false;
  initialized=true;
  if(xTaskCreatePinnedToCore(worker,"motor_guard",6144,nullptr,4,&task,1)!=pdPASS){stop(PWM_ERROR);return false;}
  st.ready=true;return true;
}
static bool start(uint32_t id,uint8_t mask,uint8_t duty,bool reverseA,bool reverseB){
  if(!lock())return false;
  if(!st.ready||!task||active.load()||id==0||mask<1||mask>3||duty<20||duty>100){unlock();return false;}
  stopLocked(MANUAL);
  if(!st.ready){unlock();return false;}
  route=MissionRoute::State{};lineReader=nullptr;customNav=false;nodes=NodeTracker::initial(1,false);st.locomotion=false;st.id=id;st.mask=mask;st.duty=duty;st.reverseA=reverseA;st.reverseB=reverseB;st.elapsedMs=0;
  digitalWrite(AIN1,(mask&1)&&!reverseA?HIGH:LOW);digitalWrite(AIN2,(mask&1)&&reverseA?HIGH:LOW);
  digitalWrite(BIN1,(mask&2)&&!reverseB?HIGH:LOW);digitalWrite(BIN2,(mask&2)&&reverseB?HIGH:LOW);
  const uint32_t p=(duty*PWM_MAX+50)/100;
  bool a=pwm(CH_A,mask&1?p:0),b=pwm(CH_B,mask&2?p:0);
  if(!a||!b){st.ready=false;st.result=PWM_ERROR;stopLocked(PWM_ERROR);unlock();return false;}
  st.targetA=st.appliedA=mask&1?p:0;st.targetB=st.appliedB=mask&2?p:0;
  // El plazo corre desde habilitar el puente; no depende del navegador.
  controlTiming=RuntimeOpt::Timing{};controlGapMax=lineGapMax=0;prevControlUs=0;
  startedUs=lastLeaseUs=esp_timer_get_time();st.result=RUNNING;active.store(true);
  digitalWrite(STBY,HIGH);xTaskNotifyGive(task);unlock();return true;
}
// Sesión manual dinámica; modo y rampa fijos al armar. Rango bajo solo en PWM directo.
static bool allowed(uint16_t a,uint16_t b,bool direct,bool comp=false){return a<=614&&b<=614&&(direct?(!comp||((!a||a>=MIN_A)&&(!b||b>=MIN_B))):((!a||a>=256)&&(!b||b>=358)));}
// RC20: ONLY after the authenticated, previously centered checkpoint.
// Keep the real IR reading for all subsequent control; do not synthesize 010.
static bool checkpointResumeIR(const LineFollower::Sample& sample,uint8_t base,bool irOnly){
 return LineFollower::validBase(base)&&sample.irFresh&&
  MissionRoute::adtTrack(sample.bits)&&
  (irOnly||(sample.frontFresh&&sample.frontMm>LineFollower::FRONT_STOP_MM));
}
static bool startLoc(uint32_t id,uint16_t a,uint16_t b,bool reverseA,bool reverseB,bool direct=false,uint16_t step=LOC_STEP,uint16_t interval=LOC_STEP_MS,bool comp=false,uint16_t hold=200,uint32_t duration=LOC_TEST_MS,bool maneuver=false,LineFollower::Reader reader=nullptr,uint8_t base=40,uint8_t goal=1,bool atNode=false,bool detailedNav=false,bool experimental=false,const NavProfile::Config* cfg=nullptr,uint8_t slot=0,uint32_t revision=0,const MissionRoute::Plan* plan=nullptr,bool groundRun=false,const NavProfile::Config* fuzzyLow=nullptr,const NavProfile::Config* fuzzyMedium=nullptr,const NavProfile::Config* fuzzyHigh=nullptr){
  if(!lock())return false;
  if(plan&&(!cfg||!reader||atNode==plan->exterior||!MissionRoute::valid(*plan)||goal!=(plan->centerOnly?1:plan->size-1))){unlock();return false;}
  if(plan&&!routeProfileAllowed(*plan,slot,*cfg)){unlock();return false;}
  if(plan&&plan->turnTest&&plan->fuzzyAlpha10&&slot!=2){unlock();return false;}
  if(plan&&plan->fuzzyAlpha10){if(!fuzzyLow||!fuzzyMedium||!fuzzyHigh||!MamdaniV2::begin()||slot<1||slot>3||NavProfile::validate(*fuzzyLow)||NavProfile::validate(*fuzzyMedium)||NavProfile::validate(*fuzzyHigh)||fuzzyLow->follow2I!=30||fuzzyLow->follow2D!=30||fuzzyMedium->follow2I!=35||fuzzyMedium->follow2D!=35||fuzzyHigh->follow2I!=40||fuzzyHigh->follow2D!=40){unlock();return false;}fuzzyProfiles[0]=*fuzzyLow;fuzzyProfiles[1]=*fuzzyMedium;fuzzyProfiles[2]=*fuzzyHigh;}
  if(cfg&&(!reader||NavProfile::validate(*cfg)||slot>=NavProfile::COUNT||(!plan&&(NavProfile::base(slot)!=base||NavProfile::experimental(slot)!=experimental)))){unlock();return false;}
  if(experimental&&(!reader||!NodeTracker::experimentalAllowed(base))){unlock();return false;}
  if(groundRun&&(maneuver||reader||plan||cfg||!direct||!comp||!reverseA||reverseB||a!=b||a<GROUND_MIN_COUNTS||a>GROUND_MAX_COUNTS||duration<GROUND_MIN_MS||duration>GROUND_MAX_MS)){unlock();return false;}
  if((maneuver&&(!direct||!comp||!a||!b||reverseA!=reverseB||duration<MANEUVER_MIN_MS||duration>MANEUVER_MAX_MS))||(!maneuver&&!reader&&!groundRun&&duration!=LOC_TEST_MS)||(reader&&((cfg?(duration!=0&&(duration<1000||duration>60000)):(duration<1000||duration>(goal==1&&!atNode?5000:15000)))||goal<1||goal>(plan?MissionRoute::MAX_POINTS-1:NodeTracker::MAX_NODES)))){unlock();return false;}
  if(!st.ready||!task||active.load()||!id||!allowed(a,b,direct,comp)||hold<100||hold>400||step<10||step>102||interval<20||interval>100){unlock();return false;}
  const bool centeredResume=plan&&plan->resumeCheckpoint;
  // Only the immediately preceding, stopped, timed-centered recovery may authorize a new leg.
  if(centeredResume){
    if(plan->smoothFollow!=route.plan.smoothFollow||plan->settings.turn90L!=route.plan.settings.turn90L||
       plan->settings.turn90R!=route.plan.settings.turn90R||
       plan->settings.hybridStopCenter!=route.plan.settings.hybridStopCenter){unlock();return false;}
    if(st.result!=OBSTACLE_CHECKPOINT||st.id!=plan->resumeCheckpoint||!route.enabled||!route.fuzzy.checkpoint||route.phase!=MissionRoute::FINISHED||!route.uncertain||!nodes.positionUncertain||st.appliedA||st.appliedB||!route.originConfirmed||route.plan.recoveryCenterMs!=500||route.index+1>=route.plan.size||route.fuzzy.blockedNode>=16||route.fuzzy.blockedNode!=route.plan.points[route.index+1]||plan->points[0]!=route.plan.points[route.index]||plan->heading!=route.heading||plan->points[plan->size-1]!=route.plan.points[route.plan.size-1]||plan->blockedMask!=(route.plan.blockedMask|(1u<<route.fuzzy.blockedNode))||plan->fuzzyAlpha10!=route.plan.fuzzyAlpha10||plan->fuzzyStopMm!=route.plan.fuzzyStopMm||slot!=missionSlot||revision!=missionRevision||esp_timer_get_time()-startedUs-int64_t(st.elapsedMs)*1000>30000000LL){unlock();return false;}
  }
  if(reader){
    if(fullTrace){unlock();return false;} // retain manual records until explicit release
    const auto sample=reader();
    const bool irOnly=plan&&(plan->irOnly||plan->fuzzyAlpha10!=0);
    if(cfg&&(sample.irAgeMs>cfg->irAge||(!irOnly&&(sample.frontMm<=cfg->frontMm||sample.frontAgeMs>cfg->usAge)))){unlock();return false;}
    if(plan&&!irOnly&&!NodeTracker::sideClear(sample,cfg)){unlock();return false;}
    if(maneuver||!direct||!comp||!reverseA||reverseB||(!cfg&&(a!=b||a!=(uint32_t(base)*PWM_MAX+50)/100))||!(plan&&plan->settings.adtMode==2?(sample.irFresh&&sample.bits==plan->settings.adtStartPattern&&(irOnly||(sample.frontFresh&&sample.frontMm>LineFollower::FRONT_STOP_MM))):(centeredResume?checkpointResumeIR(sample,base,irOnly):NodeTracker::canStart(sample,base,atNode,irOnly)))){unlock();return false;}
  }
  // Allocation only while stopped, before enabling STBY. Fail closed on OOM.
  stopLocked(MANUAL);if(!st.ready){unlock();return false;}
  const bool needFull=!reader||detailedNav;Trace* allocated=nullptr;
  if(needFull&&!fullTrace){allocated=new(std::nothrow) Trace[TRACE_CAP];if(!allocated){unlock();return false;}}
  controlTiming=RuntimeOpt::Timing{};controlGapMax=lineGapMax=0;prevControlUs=0;
  steerMemory=LineDamping::Memory{};route=MissionRoute::State{};if(plan){route.enabled=true;route.plan=*plan;route.heading=plan->heading;route.phase=MissionRoute::FOLLOW;routeId=id;}
  customNav=cfg!=nullptr;if(cfg){missionConfig=*cfg;missionConfig.duration=duration;missionSlot=slot;missionRevision=revision;}
  if(fuzzyMode()){
    departureConfig=missionConfig;
    departureConfig.nodeI=fuzzyProfiles[1].nodeI;
    departureConfig.nodeD=fuzzyProfiles[1].nodeD;
    departureConfig.exitI=fuzzyProfiles[1].exitI;
    departureConfig.exitD=fuzzyProfiles[1].exitD;
    departureConfig.launchI=fuzzyProfiles[1].launchI;
    departureConfig.launchD=fuzzyProfiles[1].launchD;
    departureConfig.cross1I=fuzzyProfiles[1].cross1I;
    departureConfig.cross1D=fuzzyProfiles[1].cross1D;
    departureConfig.cross2I=fuzzyProfiles[1].cross2I;
    departureConfig.cross2D=fuzzyProfiles[1].cross2D;
    departureConfig.cross3I=fuzzyProfiles[1].cross3I;
    departureConfig.cross3D=fuzzyProfiles[1].cross3D;
    departureConfig.cross4I=fuzzyProfiles[1].cross4I;
    departureConfig.cross4D=fuzzyProfiles[1].cross4D;
    departureConfig.cross6I=fuzzyProfiles[1].cross6I;
    departureConfig.cross6D=fuzzyProfiles[1].cross6D;
    if(atNode){a=routeCounts(departureConfig.launchD);b=routeCounts(departureConfig.launchI);}
  }
  lineReader=reader;nodes=NodeTracker::initial(goal,atNode,experimental);precisionDrive=false;drivePaused=false;initialNodeLaunch=reader&&atNode;lineBase=base;lineBad=0;lineSamples=lineCorrections=0;lastLine={};lastDecision=LineFollower::TRACK;
  locDurationMs=duration;timedManeuver=maneuver;timedGround=groundRun;
  st.locomotion=true;st.id=id;st.mask=(a?1:0)|(b?2:0);st.duty=0;st.reverseA=desiredReverseA=reverseA;st.reverseB=desiredReverseB=reverseB;
  st.targetA=a;st.targetB=b;st.appliedA=st.appliedB=0;st.elapsedMs=0;
  // Solo seguimiento Slow: no modifica la rampa manual ni los giros calibrados.
  if(cfg){step=cfg->rampStep;interval=cfg->rampMs;hold=cfg->boostHold;}else if(reader&&base==LineFollower::SLOW_BASE){step=LineFollower::SLOW_RAMP_STEP;interval=LineFollower::SLOW_RAMP_MS;}
  rampStep=step;rampMs=interval;directMode=direct;compensatedMode=comp;boostHoldMs=hold;profA=StartProfile{};profB=StartProfile{};traceComp=comp;traceHoldMs=comp?hold:0;traceStep=step;traceInterval=interval;
  digitalWrite(AIN1,!reverseA?HIGH:LOW);digitalWrite(AIN2,reverseA?HIGH:LOW);
  digitalWrite(BIN1,!reverseB?HIGH:LOW);digitalWrite(BIN2,reverseB?HIGH:LOW);
  if(!pwm(CH_A,0)||!pwm(CH_B,0)){st.ready=false;st.result=PWM_ERROR;stopLocked(PWM_ERROR);unlock();delete[] allocated;return false;}
  if(allocated)fullTrace=allocated;traceDetailed=needFull;trace=traceDetailed?fullTrace:navTrace;traceCapacity=traceDetailed?TRACE_CAP:NAV_TRACE_CAP;
  startedUs=lastLeaseUs=lastRampUs=zeroAUs=zeroBUs=esp_timer_get_time();traceId=id;traceNext=0;lastLineUs=startedUs-int64_t((cfg?cfg->period:LineFollower::periodMs(lineBase)))*1000;st.result=RUNNING;active.store(true);
  if(plan){route.originConfirmed=!plan->exterior&&plan->settings.adtMode!=2;routeEvent(0,0);if(plan->settings.adtMode==2){if(!routeCoast(startedUs)){unlock();return false;}routePhase(MissionRoute::AFTER_TURN,0);}else if(plan->exterior){lastLine=reader();st.targetA=st.targetB=routeCounts(30);routePhase(MissionRoute::APPROACH,0);digitalWrite(STBY,HIGH);}else if(plan->centerOnly){if(!routeBeginCenter(startedUs,0)){unlock();return false;}}else{route.targetHeading=MissionRoute::direction(plan->points[0],plan->points[1]);route.turnDelta=MissionRoute::delta(route.heading,route.targetHeading);if(route.turnDelta){
    if(centeredResume){ // Already at the axle-centered pose: never advance center twice.
      if(!routeCoast(startedUs)){unlock();return false;}
      route.turnDeparted=false;routePhase(MissionRoute::BEFORE_TURN,0);
    }else if(!routeBeginCenter(startedUs,0)){unlock();return false;}
  }else digitalWrite(STBY,HIGH);}}else digitalWrite(STBY,HIGH);
  record(startedUs,0);xTaskNotifyGive(task);unlock();return true;
}
static bool updateLoc(uint32_t id,uint16_t a,uint16_t b,bool ra,bool rb,bool direct,bool comp=false){
  if(!lock())return false;
  const int64_t now=esp_timer_get_time();checkLocked(now);
  if(lineReader||timedManeuver||timedGround||st.result!=RUNNING||!st.locomotion||st.id!=id||direct!=directMode||comp!=compensatedMode||!allowed(a,b,direct,comp)){unlock();return false;}
  if(a!=st.targetA||b!=st.targetB|| (a&&ra!=desiredReverseA)||(b&&rb!=desiredReverseB)){
    st.targetA=a;st.targetB=b;if(a)desiredReverseA=ra;if(b)desiredReverseB=rb;
    st.mask=((a||st.appliedA)?1:0)|((b||st.appliedB)?2:0);record(now,1);
  }
  unlock();return true;
}
static TraceBatch traceBatch(uint32_t id,uint32_t after){
  TraceBatch b{};if(!lock())return b;
  b.id=traceId;b.durationMs=locDurationMs;b.maneuver=timedManeuver;b.compensated=traceComp;b.holdMs=traceHoldMs;b.step=traceStep;b.interval=traceInterval;b.total=traceNext;b.oldest=traceNext>traceCapacity?traceNext-traceCapacity:0;
  b.first=id==traceId?after:b.oldest;if(b.first<b.oldest||b.first>traceNext)b.first=b.oldest;
  b.next=b.first;while(b.next<traceNext&&b.next-b.first<TRACE_BATCH){b.rows[b.next-b.first]=trace[b.next%traceCapacity];++b.next;}
  unlock();return b;
}
static bool heartbeat(uint32_t id){
  if(!lock())return false;
  const int64_t now=esp_timer_get_time();checkLocked(now);
  bool ok=st.result==RUNNING && st.id==id;if(ok)lastLeaseUs=now;
  unlock();return ok;
}
static bool maneuverComplete(uint32_t id){
  if(!lock())return false;
  const bool done=st.locomotion&&(timedManeuver||timedGround)&&st.id==id&&st.result==COMPLETE;
  unlock();return done;
}
static Status statusLocked(){Status s=st;if(s.result==RUNNING)s.elapsedMs=(uint32_t)((esp_timer_get_time()-startedUs)/1000);return s;}
static LineInfo lineInfoLocked(){return {lineReader!=nullptr,lineBase,lineSamples,lineCorrections,lastLine,lastDecision,nodes};}
struct Snapshot {Status status;LineInfo line;uint32_t traceBytes,traceCount,controlMaxUs,controlGapUs,controlCount,lineGapUs;uint8_t profileSlot;uint32_t profileRevision,modelSpeed,entryLimit,exitLimit,frontLimit,sideLimit,usAgeLimit,recoveryLimit;MissionRoute::State missionRoute;};
static Snapshot combined(){Snapshot s{};if(!lock())return s;s={statusLocked(),lineInfoLocked(),uint32_t(fullTrace?sizeof(Trace)*TRACE_CAP:0),traceNext,controlTiming.maxUs,controlGapMax,controlTiming.count,lineGapMax,missionSlot,missionRevision,customNav?missionConfig.speedMmS:0,customNav?missionConfig.entry101:120,customNav?missionConfig.exit101:120,customNav?missionConfig.frontMm:200,customNav?missionConfig.sideMm:200,customNav?missionConfig.usAge:350,customNav?missionConfig.maxRecoveries:2,route};unlock();return s;}
static LineInfo lineInfo(){LineInfo i{};if(!lock())return i;i=lineInfoLocked();unlock();return i;}
static bool routeEventGet(uint32_t id,uint16_t index,MissionRoute::Event& e){if(!lock())return false;bool ok=!active.load()&&route.enabled&&routeId==id&&index<route.events;if(ok)e=routeEvents[index];unlock();return ok;}
static bool calibrationGet(uint32_t offset,Calibration& r){if(!lock())return false;const uint32_t total=calibrationNext,available=total<CAL_LOG_CAP?total:CAL_LOG_CAP;bool ok=!active.load()&&offset<available;if(ok)r=calibrationLog[(total-1-offset)%CAL_LOG_CAP];unlock();return ok;}
static Status status(){Status s{};if(!lock())return s;s=statusLocked();unlock();return s;}
static bool releaseTrace(){if(!lock())return false;if(active.load()){unlock();return false;}Trace* old=fullTrace;fullTrace=nullptr;trace=navTrace;traceDetailed=false;traceCapacity=NAV_TRACE_CAP;traceId=traceNext=0;unlock();delete[] old;return true;}

} // namespace MotorBench
