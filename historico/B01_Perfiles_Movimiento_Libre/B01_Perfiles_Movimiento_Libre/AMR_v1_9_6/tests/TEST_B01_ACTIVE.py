"""Host compile actual HTTP handlers and MotorBench with deterministic stubs."""
from pathlib import Path
import re,subprocess,tempfile
root=Path(__file__).resolve().parent.parent
s=(root/'AMR_v1_9_6.ino').read_text()
def fn(name):
    m=re.search(r'^static [^\n]+\b'+name+r'\([^\n]*\)\s*\{',s,re.M); assert m,name
    return s[m.start():s.index('\n}',m.end())+2]
pre=r'''
#include "MotorBench.h"
#include "NavWire.h"
#include "Locomotion.h"
#include "GroundKinematics.h"
#include <string>
#include <map>
#include <cassert>
#include <cstdio>
#include <iostream>
using String=std::string;
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
static uint32_t millis(){return clockUs/1000;}
static uint32_t esp_random(){static uint32_t id=1233;return ++id;}
static NavWire::StartGate navGate;static NavWire::Lease navLease;
static uint32_t locStartGuard=9;
static bool blocked=false;static bool motorBlocked(){return blocked;}
static void invalidateLocStart(){navGate.clear();++locStartGuard;}
struct Server{std::map<std::string,std::string> args;int code=0;std::string body;bool hasArg(const char* n){return args.count(n);}String arg(const char* n){return hasArg(n)?args[n]:"";}void send(int k,const char*,const char* b){code=k;body=b;}}server;
static bool calTokenOK(){return server.arg("token")=="8";}
'''
main=r'''
void form(const char* v="0.15") {server.args={{"token","8"},{"mode","kin_ground"},{"v",v},{"w","0"},{"arm","1"},{"start_guard",std::to_string(locStartGuard)},{"step","5"},{"interval","20"},{"hold","200"},{"duration_ms","1000"}};}
void expect(int action,int code){serveLoc(action);assert(server.code==code);}
int main(){using namespace MotorBench;assert(init());
 for(const char* v:{"0","0.11121749","0.14187874","0.15","0.15414324","0.17253999"}){form(v);expect(0,200);assert(!active.load()&&!pins[STBY]);}
 for(const char* v:{"0.05","0.20","-0.15","nan","inf","0.15junk"}){form(v);expect(0,400);expect(1,400);assert(!active.load());}
 form("0");expect(1,400);form();server.args["w"]="0.5";expect(1,400);
 form();server.args["token"]="wrong";expect(1,403);form();server.args["arm"]="0";expect(1,400);
 form();server.args["start_guard"]="1";expect(1,409);form();server.args["duration_ms"]="999";expect(1,400);
 form();server.args["duration_ms"]="12001";expect(1,400);form();server.args.erase("duration_ms");expect(1,400);
 form();blocked=true;expect(1,409);blocked=false;navGate.arm(1,9,10,millis());expect(1,409);navGate.clear();
 form();expect(1,200);assert(active.load()&&timedGround&&pins[STBY]&&st.targetA==372&&st.targetB==372&&st.reverseA&&!st.reverseB);
 assert(server.body.find("\"preview_only\":false")!=std::string::npos);assert(server.body.find("\"pwm_counts\":372")!=std::string::npos);
 uint32_t id=st.id;expect(1,409);form();expect(2,400);server.args["mode"]="pwm_comp";server.args["i"]="40";server.args["d"]="40";server.args["id"]=std::to_string(id);expect(2,409);assert(st.targetA==372&&st.targetB==372);
 // Real motor guard + profile step under host stubs; maintain heartbeat each 100ms.
 bool regime=false;for(int t=20;t<=1000;t+=20){clockUs=t*1000;checkLocked(clockUs);if(t%100==0&&t<1000)assert(heartbeat(id));if(st.appliedA==372&&st.appliedB==372&&profA.phase==REGIME&&profB.phase==REGIME)regime=true;}
 assert(regime&&st.result==COMPLETE&&!active.load()&&!pins[STBY]&&!st.appliedA&&!st.appliedB);assert(maneuverComplete(id));
 server.args={{"token","8"},{"id",std::to_string(id)}};serveMotorHeartbeat();assert(server.code==200&&server.body.find("complete")!=std::string::npos);
 form("0.11121749");expect(1,200);assert(st.targetA==307);clockUs+=500000;checkLocked(clockUs);assert(st.result==LEASE_LOST&&!active.load()&&!pins[STBY]);
 form("0.17253999");expect(1,200);assert(st.targetA==409);stop(MANUAL);assert(!pins[STBY]);
 // Existing manual modes remain usable; timedGround reset, duration constraint intact.
 form();server.args["mode"]="pwm_comp";server.args["i"]="35";server.args["d"]="35";expect(1,200);assert(!timedGround&&locDurationMs==LOC_TEST_MS);server.args["id"]=std::to_string(st.id);server.args["i"]="40";server.args["d"]="40";expect(2,200);stop(MANUAL);
 assert(releaseTrace());std::cout<<"PASS B01 active: actual preview/start/update/heartbeat, ranges, arm, lease, fixed target, forward pins, local deadline, stop, legacy PWM.\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'b01.cpp'; p.write_text(pre+'\n'.join(fn(n) for n in ['motorArg','locArg','serveLoc','serveMotorHeartbeat'])+main)
    exe=Path(d)/'b01';subprocess.run(['g++','-std=c++17','-Wformat=2','-I'+str(root),'-I'+str(root/'tests/stubs'),str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
