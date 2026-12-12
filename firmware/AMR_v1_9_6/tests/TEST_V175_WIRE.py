"""Compile selected actual .ino functions in a host harness, with fake Wi-Fi/time/motor pins."""
from pathlib import Path
import subprocess,tempfile,re
root=Path(__file__).resolve().parent.parent
source=(root/'AMR_v1_9_6.ino').read_text()
# Extract exact definitions, not reimplementations. All functions end at column zero.
def func(name):
 m=re.search(r'^static [^\n]+\b'+name+r'\([^\n]*\)\s*\{',source,re.M)
 assert m,name
 end=source.index('\n}',m.end())+2
 return source[m.start():end]+'\n'
pre=r'''
#include "MotorBench.h"
#include "MotorModel.h"
#include "ProfileStore.h"
#include "NavWire.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
static uint32_t millis(){return uint32_t(clockUs/1000);} static uint32_t micros(){return uint32_t(clockUs);}
static uint32_t esp_random(){static uint32_t n=100;return ++n;}
static NavWire::Lease navLease;static NavWire::StartGate navGate;
static RuntimeOpt::StartDiag startDiag;static RuntimeOpt::Timing navEncodeTiming;
static uint32_t profileToken=8,locStartGuard=9,navLastStatus=0,navBytes=0,navMaxBytes=0;
static std::atomic<bool> otaBusy{false};static int pendingProfile=-1;static bool detailedNextNav=false;
static uint8_t irPolarity[3]={1,1,1};static char dashboardBuffer[5120];
static LineFollower::Sample sample{2,true,true,500,1};
static LineFollower::Sample lineRead(){return sample;}
static LineFollower::Sample lineReadOpen(){return LineFollower::openSpace(sample);}
static bool blocked=false;static bool motorBlocked(){return blocked;}
static RuntimeOpt::Mode currentMode(const MotorBench::Snapshot& m){return RuntimeOpt::mode(false,false,false,m.status.result==MotorBench::RUNNING,m.line.mode,navGate.live(millis()),false);}
static bool navActive(){return navLease.client>=0&&MotorBench::active.load()&&MotorBench::status().id==navLease.id;}
static void invalidateLocStart(){navGate.clear();if(++locStartGuard==0)locStartGuard=1;}
enum WStype_t{WStype_TEXT,WStype_DISCONNECTED};
struct WS{std::vector<std::string> frames;bool drop=false;bool sendTXT(uint8_t,uint8_t* b,size_t n){frames.emplace_back(reinterpret_cast<char*>(b),n);if(drop){drop=false;return false;}return true;}}wsServer;
'''
main=r'''
void send(uint8_t client,const std::string& s){navEvent(client,WStype_TEXT,(uint8_t*)s.data(),s.size());}
std::string last(){return wsServer.frames.back();}
void reason(unsigned n){assert(last().find("\"reason\":"+std::to_string(n)+"}")!=std::string::npos);assert(!MotorBench::active.load()&&!pins[MotorBench::STBY]);}
int main(){ProfileStore::load();assert(MotorBench::init());
 send(1,"prepare 1 9");reason(1);send(1,"prepare 8 7");reason(2);blocked=true;send(1,"prepare 8 9");reason(3);blocked=false;
 send(1,"prepare 8 9");assert(last().find("prepared")!=std::string::npos);const auto nonce=navGate.nonce;
 send(2,"prepare 8 9");reason(4);send(2,"start 8 9 50 5000 1 0 "+std::to_string(nonce));reason(7);
 clockUs=1000000;send(1,"start 8 9 50 5000 1 0 "+std::to_string(nonce));reason(6);
 send(1,"prepare 8 9");sample.frontMm=200;send(1,"start 8 9 50 5000 1 0 "+std::to_string(navGate.nonce));reason(8);sample.frontMm=500;
 send(1,"prepare 8 9");send(1,"start 8 9 50 5000 1 0 "+std::to_string(navGate.nonce));assert(MotorBench::active.load()&&last().find("started")!=std::string::npos);auto id=navLease.id;
 clockUs+=100000;send(1,"hb 8 "+std::to_string(id)+" 1");assert(startDiag.firstHb==1&&startDiag.startToHb==100&&navLease.accepted==1);assert(navLease.diag.received==1&&navLease.diag.ackSent==1&&navLease.diag.at(0).outcome==NavWire::HeartbeatDiag::ACCEPTED);assert(last().find("\"preview\":[30,30]")!=std::string::npos);
 char b[1800],legacy[1800];int n=makeLineStatus(b,sizeof(b),true),l=makeLineStatus(legacy,sizeof(legacy),false);assert(n>0&&l>n&&std::string(legacy).find("\"normal40\"")!=std::string::npos);char small[20];assert(makeLineStatus(small,sizeof(small),true)<0);
 // Rejected outsider cannot renew. STOP remains accepted by token.
 send(2,"hb 8 "+std::to_string(id)+" 2");assert(navLease.accepted==1);send(1,"stop 8");assert(!MotorBench::active.load()&&!pins[MotorBench::STBY]);
 auto guard=std::to_string(locStartGuard);send(1,"prepare 8 "+guard);send(1,"start 8 "+guard+" 50 5000 1 0 "+std::to_string(navGate.nonce));assert(MotorBench::active.load());id=navLease.id;clockUs+=500000;send(1,"hb 8 "+std::to_string(id)+" 1");assert(startDiag.reason==13&&!pins[MotorBench::STBY]);assert(navLease.diag.received==1&&navLease.diag.denied==1&&navLease.diag.at(0).outcome==NavWire::HeartbeatDiag::MOTOR_REJECT);
 guard=std::to_string(locStartGuard);send(1,"prepare 8 "+guard);wsServer.drop=true;send(1,"start 8 "+guard+" 50 5000 1 0 "+std::to_string(navGate.nonce));assert(startDiag.reason==11&&!pins[MotorBench::STBY]);
 // Experimental mode is bound to the same one-shot commit; invalid Slow/flag never enables drive.
 guard=std::to_string(locStartGuard);send(1,"prepare 8 "+guard);send(1,"start 8 "+guard+" 25 5000 1 0 "+std::to_string(navGate.nonce)+" 1");reason(5);
 navGate.clear();send(1,"prepare 8 "+guard);send(1,"start 8 "+guard+" 50 5000 1 0 "+std::to_string(navGate.nonce)+" 2");reason(5);
 navGate.clear();send(1,"prepare 8 "+guard);send(1,"start 8 "+guard+" 50 5000 1 0 "+std::to_string(navGate.nonce)+" 1");assert(MotorBench::active.load()&&MotorBench::lineInfo().nodes.experimental);assert(makeLineStatus(b,sizeof(b),true)>0&&std::string(b).find("\"experimental\":true")!=std::string::npos);send(1,"stop 8");assert(!pins[MotorBench::STBY]);
 // Profile checksum binds the edited revision to modern WS start. Unlimited is explicit 0.
 guard=std::to_string(locStartGuard);send(1,"prepare 8 "+guard);send(1,"start 8 "+guard+" 25 0 1 0 "+std::to_string(navGate.nonce)+" 0 0");reason(5);navGate.clear();
 auto p=NavProfile::factory(0);p.follow2I=32;p.follow2D=28;p.duration=0;assert(!ProfileStore::apply(0,p,false));
 guard=std::to_string(locStartGuard);send(1,"prepare 8 "+guard);send(1,"start 8 "+guard+" 25 0 1 0 "+std::to_string(navGate.nonce)+" 0 "+std::to_string(ProfileStore::slots[0].checksum));assert(MotorBench::active.load()&&MotorBench::st.targetB==MotorModel::counts(32)&&MotorBench::st.targetA==MotorModel::counts(28));send(1,"stop 8");assert(!pins[MotorBench::STBY]);
 // Staged route uses the same one-shot gate and owner lease; no movement on unauthorized commit.
 sample={7,true,true,500,1,true,true,500,500};MissionRoute::Plan routePlan;routePlan.heading=0;routePlan.settings.centerMs=400;assert(MissionRoute::decode(routePlan,"d9a6",4));assert(MissionRoute::valid(routePlan));
 guard=std::to_string(locStartGuard);MissionRoute::staged={routePlan,77,locStartGuard,ProfileStore::slots[1].checksum,1};
 send(1,"prepare 8 "+guard);send(2,"route 8 "+guard+" "+std::to_string(navGate.nonce)+" 77");reason(7);send(1,"route 8 "+guard+" "+std::to_string(navGate.nonce)+" 77");assert(MotorBench::active.load()&&MotorBench::route.enabled&&MotorBench::nodes.goal==3);id=navLease.id;
 send(1,"hb 8 "+std::to_string(id)+" 1");assert(navLease.routeMode&&navLease.statusPending&&last().find("\"type\":\"ack\"")!=std::string::npos);uint8_t deferred=255;assert(navLease.takeStatus(deferred)&&deferred==1);navStatus(deferred);assert(!navLease.takeStatus(deferred));char routeJson[5120];assert(makeLineStatus(routeJson,sizeof(routeJson),true)>0&&std::string(routeJson).find("\"route_goal\":3")!=std::string::npos);
 navEvent(1,WStype_DISCONNECTED,nullptr,0);assert(!pins[MotorBench::STBY]&&MotorBench::st.result==MotorBench::LEASE_LOST);assert(!MissionRoute::staged.id);
 // No echo is not valid raw data. Strict route rejects, authorized OPEN can start.
 sample={7,true,false,0,1,false,false,0,0};sample.frontEcho=sample.leftEcho=sample.rightEcho=EchoState::NO_ECHO;sample.frontLastMm=sample.leftLastMm=sample.rightLastMm=500;
 routePlan.openSpace=false;guard=std::to_string(locStartGuard);MissionRoute::staged={routePlan,77,locStartGuard,ProfileStore::slots[1].checksum,1};send(1,"prepare 8 "+guard);send(1,"route 8 "+guard+" "+std::to_string(navGate.nonce)+" 77");reason(9);
 routePlan.openSpace=true;guard=std::to_string(locStartGuard);MissionRoute::staged={routePlan,78,locStartGuard,ProfileStore::slots[1].checksum,1};send(1,"prepare 8 "+guard);send(1,"route 8 "+guard+" "+std::to_string(navGate.nonce)+" 78");assert(MotorBench::active.load());assert(makeLineStatus(routeJson,sizeof(routeJson),true)>0&&std::string(routeJson).find("\"route_open_space\":true")!=std::string::npos&&std::string(routeJson).find("\"front_fresh\":false")!=std::string::npos);send(1,"stop 8");assert(!pins[MotorBench::STBY]);
 // V192 actual wire STOP with metadata, stale scope, duplicate and legacy external source.
 routePlan.openSpace=true;guard=std::to_string(locStartGuard);MissionRoute::staged={routePlan,79,locStartGuard,ProfileStore::slots[1].checksum,1};send(1,"prepare 8 "+guard);send(1,"route 8 "+guard+" "+std::to_string(navGate.nonce)+" 79");assert(MotorBench::active.load());id=navLease.id;
 send(1,"stop 8 "+std::to_string(id+1)+" 4 810 8 200 600");assert(MotorBench::active.load());send(1,"stop 8 "+std::to_string(id)+" 4 810 8 200 600");assert(MotorBench::st.result==MotorBench::ACK_TIMEOUT&&!pins[MotorBench::STBY]);auto f=MotorBench::route.failure;assert(f.stop.transport==StopDiagnostics::WS&&f.stop.ackAge==810&&f.stop.pending==8&&f.stop.statusAge==200&&f.stop.rtt==600);send(1,"stop 8 "+std::to_string(id)+" 5 0 0 0 0");assert(MotorBench::route.failure.stop.origin==StopDiagnostics::ACK_TIMEOUT);
 char failure[1500];assert(failureJson(failure,sizeof(failure),f)>0);assert(std::string(failure).find("\"stop_origin\":\"ack_timeout\"")!=std::string::npos&&std::string(failure).find("\"ui_ack_rtt_ms\":600")!=std::string::npos);
 std::cout<<"PASS V192 actual WS STOP and failureJson: scope, origin, duplicate, diagnostic export.\n";
 std::cout<<"PASS V181 route policy WS: strict reject, OPEN authorized, raw invalid preserved, STOP.\n";
 std::cout<<"PASS V175 actual .ino WS handlers: rejection reasons, owner, expiry, first heartbeat timing, compact JSON "<<n<<" B vs "<<l<<" B legacy-format V175, bounds, STOP, watchdog, failed STARTED send.\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'wire.cpp';p.write_text(pre+''.join(func(n) for n in ['linePreviewJson','makeLineStatus','startLineCommon','navStatus','navReply','navEvent','failureJson'])+main)
 out=Path(d)/'wire';subprocess.run(['g++','-std=c++17','-O2','-Wall','-Wformat=2','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation','-I'+str(root),'-I'+str(root/'tests/stubs'),str(p),'-o',str(out)],check=True);subprocess.run([str(out)],check=True)
