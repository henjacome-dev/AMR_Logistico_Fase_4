"""Host compilation of actual profile HTTP endpoints, including input parser and log exporter."""
from pathlib import Path
import re,subprocess,tempfile,json
root=Path(__file__).resolve().parent.parent
s=(root/'AMR_v1_9_4.ino').read_text()
def fn(name):
 m=re.search(r'^static [^\n]+\b'+name+r'\([^\n]*\)\s*\{',s,re.M);assert m,name
 return s[m.start():s.index('\n}',m.end())+2]
block=s[s.index('static bool profileIdle()'):s.index('static void serveLineStart()')]
pre=r'''
#include "MotorBench.h"
#include "NavWire.h"
#include "ProfileStore.h"
#include <string>
#include <map>
#include <cassert>
#include <cstdio>
#include <iostream>
using String=std::string;
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
static uint32_t millis(){return clockUs/1000;}
static uint32_t esp_random(){return 1234;}
static NavWire::StartGate navGate;
static uint32_t profileToken=8,locStartGuard=9;
static bool blocked=false;static bool motorBlocked(){return blocked;}
static char dashboardBuffer[5120];
static void invalidateLocStart(){navGate.clear();++locStartGuard;}
enum Http{HTTP_GET,HTTP_POST};
struct Server{Http verb=HTTP_GET;std::map<std::string,std::string> args;int code=0;std::string body;Http method(){return verb;}bool hasArg(const char* n){return args.count(n);}String arg(const char* n){return hasArg(n)?args[n]:"";}void send(int k,const char*,const char* b){code=k;body=b;}void sendHeader(const char*,const char*){}}server;
static bool calTokenOK(){return server.arg("token")=="8";}
'''
main=r'''
static void form(uint32_t i,const NavProfile::Config& c,const char* op="save"){server.verb=HTTP_POST;server.args={{"slot",std::to_string(i)},{"token","8"},{"op",op},{"revision",std::to_string(ProfileStore::slots[i].revision)},{"checksum",std::to_string(ProfileStore::slots[i].checksum)}};for(auto& f:NavProfile::fields)server.args[f.key]=std::to_string(c.*f.member);}
int main(){ProfileStore::load();assert(MotorBench::init());for(unsigned i=0;i<5;i++){server.verb=HTTP_GET;server.args={{"slot",std::to_string(i)}};serveNavProfile();assert(server.code==200);std::cout<<server.body<<"\n";}
 auto p=NavProfile::factory(0);p.follow2I=31;p.duration=0;form(0,p);server.args["token"]="wrong";serveNavProfile();assert(server.code==403);
 form(0,p);server.args["revision"]="99";serveNavProfile();assert(server.code==409);
 form(0,p);server.args["checksum"]="0";serveNavProfile();assert(server.code==409);
 form(0,p);server.args["follow2I"]="61";serveNavProfile();assert(server.code==400);
 form(0,p);server.args["follow2I"]="31.0";serveNavProfile();assert(server.code==400);
 form(0,p);server.args.erase("follow2I");serveNavProfile();assert(server.code==400);
 form(0,p);server.args["segmentMax"]="1000";serveNavProfile();assert(server.code==400);
 form(0,p);blocked=true;serveNavProfile();assert(server.code==409);blocked=false;navGate.arm(1,9,10,millis());serveNavProfile();assert(server.code==409);navGate.clear();
 form(0,p);serveNavProfile();assert(server.code==200&&locStartGuard==10&&ProfileStore::slots[0].config.follow2I==31);assert(server.body.find("\"duration\":0")!=std::string::npos);
 auto t=p;t.follow2I=32;form(0,t,"apply");serveNavProfile();assert(server.code==200&&ProfileStore::temporary[0]);form(0,t,"reload");serveNavProfile();assert(server.code==200&&ProfileStore::slots[0].config.follow2I==31&&!ProfileStore::temporary[0]);
 form(0,p,"factory");serveNavProfile();assert(server.code==200&&ProfileStore::slots[0].config.follow2I==25);server.args={{"offset","0"}};serveCalibrationLog();assert(server.code==200&&server.body=="null");
 // Real route staging handler: adjacency, center calibration, checksum, guard and no start.
 server.args={{"token","8"},{"arm","1"},{"slot","1"},{"guard",std::to_string(locStartGuard)},{"checksum",std::to_string(ProfileStore::slots[1].checksum)},{"heading","0"},{"centerOnly","0"},{"left180","0"},{"path","d9a"}};MissionRoute::Settings ms;ms.centerMs=400;for(auto& f:MissionRoute::fields)server.args[f.key]=std::to_string(ms.*f.member);
 server.args["path"]="34";serveRouteStage();assert(server.code==400&&!MotorBench::active.load());server.args["path"]="d9a";server.args["centerMs"]="0";serveRouteStage();assert(server.code==400);server.args["centerMs"]="400";serveRouteStage();assert(server.code==200&&MissionRoute::staged.id==1234&&!MotorBench::active.load());
 assert(!MissionRoute::staged.plan.openSpace);server.args["guard"]=std::to_string(locStartGuard);server.args["openSpace"]="2";serveRouteStage();assert(server.code==400);server.args["openSpace"]="1";serveRouteStage();assert(server.code==400);server.args["echoAck"]="1";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.openSpace&&!MotorBench::active.load());
 // V182 staging: exterior origin inward, LOW only, no uncalibrated dynamic turns.
 server.args["guard"]=std::to_string(locStartGuard);server.args["exterior"]="1";server.args["centerOnly"]="1";server.args["path"]="d";server.args["centerMs"]="0";server.args["openSpace"]="0";server.args["heading"]="2";serveRouteStage();assert(server.code==400);server.args["heading"]="0";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.exterior);server.args["guard"]=std::to_string(locStartGuard);server.args["dynamic"]="1";serveRouteStage();assert(server.code==400);server.args["centerOnly"]="0";server.args["path"]="de";server.args["dynamicCenterMs"]="300";serveRouteStage();assert(server.code==400);server.args["dynamic90R"]="650";server.args["turnTest"]="1";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.turnTest);
 // V184 opt-in only for LOW and isolated calibration, requires OPEN acknowledgement.
 server.args["guard"]=std::to_string(locStartGuard);server.args["allowSideFault"]="1";serveRouteStage();assert(server.code==400);server.args["openSpace"]="1";server.args["echoAck"]="0";serveRouteStage();assert(server.code==400);server.args["echoAck"]="1";server.args["turnTest"]="0";serveRouteStage();assert(server.code==400);server.args["turnTest"]="1";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.allowSideFault);
 // V185: hybrid staging with zero legacy dynamic 180, rejects incompatible flags.
 server.args["guard"]=std::to_string(locStartGuard);server.args["dynamic"]="0";server.args["hybrid"]="1";server.args["path"]="d9d";server.args["dynamic180R"]="0";server.args["dynamic180L"]="0";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.hybrid&&!MotorBench::active.load());
 server.args["guard"]=std::to_string(locStartGuard);server.args["dynamic"]="1";serveRouteStage();assert(server.code==400);server.args["dynamic"]="0";
 // V186 real staging: nominal MEDIUM/HIGH, new correction limits and calibration-only policy.
 for(unsigned slot:{2u,3u}){server.args["slot"]=std::to_string(slot);server.args["checksum"]=std::to_string(ProfileStore::slots[slot].checksum);server.args["guard"]=std::to_string(locStartGuard);server.args["hybridCorrectionPWM"]="50";server.args["hybridCorrectionBoost"]="45";serveRouteStage();assert(server.code==400);server.args["hybridCorrectionBoost"]="55";serveRouteStage();assert(server.code==200&&MissionRoute::staged.slot==slot&&MissionRoute::staged.plan.settings.hybridCorrectionPWM==50);server.args["guard"]=std::to_string(locStartGuard);server.args["turnTest"]="0";serveRouteStage();assert(server.code==400);server.args["turnTest"]="1";server.args["hybrid"]="0";serveRouteStage();assert(server.code==400);server.args["hybrid"]="1";}
 // V188: expanded motor budget accepted at 500, rejected at 501 and on insufficient total budget.
 server.args["guard"]=std::to_string(locStartGuard);server.args["hybridCorrection"]="501";serveRouteStage();assert(server.code==400);
 server.args["hybridCorrection"]="500";server.args["acquireMax"]="800";serveRouteStage();assert(server.code==400);
 server.args["acquireMax"]="1000";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.settings.hybridCorrection==500);
 // V189: validate fine PWM at API boundary, retain 500ms limit.
 server.args["guard"]=std::to_string(locStartGuard);server.args["hybridCorrectionPWM"]="40";server.args["hybridCorrectionBoost"]="40";server.args["hybridCorrectionFinePWM"]="41";serveRouteStage();assert(server.code==400);
 server.args["hybridCorrectionFinePWM"]="24";serveRouteStage();assert(server.code==400);
 server.args["hybridCorrectionFinePWM"]="30";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.settings.hybridCorrectionFinePWM==30);
 // V190: staged mode and ranges, disallow 180 when swept perpendicular is not mapped.
 server.args["guard"]=std::to_string(locStartGuard);server.args["pivot"]="1";server.args["pivotFinePWM"]="41";serveRouteStage();assert(server.code==400);
 server.args["pivotFinePWM"]="35";server.args["pivotMax"]="3001";serveRouteStage();assert(server.code==400);server.args["pivotMax"]="1500";
 server.args["path"]="c8c";server.args["left180"]="1";serveRouteStage();assert(server.code==400);server.args["path"]="d9d";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.pivot&&MissionRoute::staged.plan.settings.pivotFinePWM==35);
 // V193 explicitly armed SOLO IR permits complete mission, not mixed policies.
 auto originalStaged=MissionRoute::staged;
 server.args["guard"]=std::to_string(locStartGuard);server.args["openSpace"]="0";server.args["allowSideFault"]="0";server.args["turnTest"]="0";server.args["path"]="d98";server.args["irOnly"]="1";serveRouteStage();assert(server.code==400);
 server.args["irOnlyAck"]="1";server.args["openSpace"]="1";serveRouteStage();assert(server.code==400);server.args["openSpace"]="0";serveRouteStage();assert(server.code==200&&MissionRoute::staged.plan.irOnly&&!MissionRoute::staged.plan.turnTest&&!MotorBench::active.load());
 MotorBench::route=MissionRoute::State{};MotorBench::route.enabled=true;MotorBench::route.plan=MissionRoute::staged.plan;MotorBench::routeId=76;MotorBench::st.id=76;server.args={{"id","76"},{"offset","0"}};serveRouteLog();assert(server.code==200&&server.body.find("\"ir_only\":true")!=std::string::npos);MissionRoute::staged=originalStaged;
 // V182 actual JSON exporter, signed applied PWM and phase fields.
 MotorBench::route=MissionRoute::State{};MotorBench::route.enabled=true;MotorBench::route.plan=MissionRoute::staged.plan;MotorBench::routeId=77;MotorBench::st.id=77;MotorBench::st.appliedB=307;MotorBench::st.appliedA=563;MotorBench::st.reverseA=true;MotorBench::route.originConfirmed=true;MotorBench::route.approachSettled=true;MotorBench::routeEvent(50,70);server.args={{"id","77"},{"offset","0"}};serveRouteLog();assert(server.code==200&&server.body.find("\"approach_settled_pwm\":true")!=std::string::npos&&server.body.find("\"allow_side_fault\":true")!=std::string::npos&&server.body.find("\"hybrid\":true")!=std::string::npos&&server.body.find("\"hybridCorrectionFinePWM\":30")!=std::string::npos&&server.body.find("\"event_columns\"")!=std::string::npos&&server.body.find(",307,563,")!=std::string::npos);
 // V187 export from a retained stop snapshot (actual serializer, all channels).
 auto& f=MotorBench::route.failure;f.captured=f.evaluated=true;f.result=MotorBench::LINE_STALE;f.phase=MissionRoute::TURN;f.node=9;f.ms=5050;f.irLimitMs=100;f.usLimitMs=350;f.causes=MissionRoute::FRONT_INVALID|MissionRoute::FRONT_FAULT;f.sample.frontEcho=EchoState::FAULT;f.sample.frontAgeMs=23;f.sample.frontLastMm=564;f.sample.irFresh=true;f.sample.irAgeMs=8;f.sample.leftEcho=EchoState::VALID;f.sample.leftFresh=true;f.sample.leftMm=600;f.sample.rightEcho=EchoState::NO_ECHO;f.sample.rightFresh=true;f.sample.rightLastMm=700;
 serveRouteLog();assert(server.code==200);std::cout<<server.body<<"\n";
 // V192 actual HTTP stop fallback. A scoped old stop cannot interrupt another mission.
 MotorBench::st.result=MotorBench::RUNNING;MotorBench::active.store(true);MotorBench::st.id=555;MotorBench::routeId=555;MotorBench::route.enabled=true;MotorBench::route.phase=MissionRoute::AFTER_TURN;
 server.args={{"token","8"},{"mission","554"},{"origin","4"}};serveMotorStop();assert(server.code==200&&MotorBench::active.load());
 server.args={{"token","8"},{"mission","555"},{"origin","5"},{"ack_age_ms","220"},{"pending","2"},{"status_age_ms","1500"},{"ack_rtt_ms","350"}};serveMotorStop();assert(server.code==200&&MotorBench::st.result==MotorBench::STATUS_TIMEOUT&&!pins[MotorBench::STBY]&&MotorBench::route.failure.stop.transport==StopDiagnostics::HTTP&&MotorBench::route.failure.stop.statusAge==1500);
 server.args={{"token","8"},{"mission","555"},{"origin","2"}};serveMotorStop();assert(MotorBench::route.failure.stop.origin==StopDiagnostics::STATUS_TIMEOUT);
 server.args={{"token","8"},{"offset","0"},{"id","555"}};serveRouteLog();assert(server.code==200);std::cout<<server.body<<"\n";
 MotorBench::Calibration r;r.id=123;r.config=p;r.result=MotorBench::LINE_JUNCTION;MotorBench::calibrationLog[0]=r;MotorBench::calibrationNext=1;serveCalibrationLog();assert(server.code==200);std::cout<<server.body<<"\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'api.cpp';p.write_text(pre+fn('motorArg')+'\n'+fn('serveMotorStop')+'\n'+block+main);out=Path(d)/'api';subprocess.run(['g++','-std=c++17','-O2','-Wformat=2','-I'+str(root),'-I'+str(root/'tests/stubs'),str(p),'-o',str(out)],check=True);lines=subprocess.check_output([str(out)],text=True).splitlines()
rows=[json.loads(l) for l in lines];assert len(rows)==8;assert rows[0]['config']['speedMmS']==90 and rows[0]['config']['segment']==5000;assert len(rows[0]['config'])==90 and rows[-1]['id']==123 and rows[-1]['config']['duration']==0
f=rows[5]['failure'];assert f['result']=='line_stale' and f['phase']=='turn' and f['sample_source']=='evaluated' and f['stale_primary']=='front_echo_fault' and f['cause_mask']==48 and f['front']['age_ms']==23 and f['front']['last_valid_mm']==564 and f['left']['control_mm']==600 and f['right']['echo']=='NO_ECHO'
g=rows[6]['failure'];assert g['stop_origin']=='status_timeout' and g['stop_transport']=='http' and g['ui_ack_rtt_ms']==350 and g['ui_hb_pending']==2 and g['ui_status_age_ms']==1500
(root/'tests'/'PROFILE_FIXTURES.json').write_text(json.dumps(rows[:5],indent=2))
print('PASS V179 actual HTTP endpoints: all 5 factories JSON, strict fields and cross-limits, token, revision+checksum, blocked/preparing, save/apply/reload/factory, calibration JSON.')
