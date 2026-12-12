"""Compile the actual stopped-only diagnostic endpoints with host mocks."""
from pathlib import Path
import subprocess,tempfile,json
root=Path(__file__).resolve().parent.parent
s=(root/'AMR_v1_9_6.ino').read_text();fn=s[s.index('static void finishCommsDiag(){'):s.index('static void serveRosMode(){')]
pre=r'''
#include "NavWire.h"
#include "RuntimeOpt.h"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <string>
namespace MissionRoute{constexpr uint16_t EVENT_CAP=512;}
namespace MotorBench{enum {RUNNING=1,LEASE_LOST=4};struct Snapshot{struct {uint32_t id=42,elapsedMs=24913;int result=LEASE_LOST;} status;struct{struct{bool captured=true;uint32_t leaseAgeMs=506;}failure;}missionRoute;uint32_t traceBytes=0,controlMaxUs=256,controlGapUs=11044,controlCount=2492,lineGapUs=20110;};static std::atomic<bool> active{false};static uint8_t navTrace[256];static Snapshot combined(){return {};}}
static NavWire::Lease navLease;static NavWire::StartGate navGate;
static RuntimeOpt::StartDiag startDiag;static RuntimeOpt::Timing navEncodeTiming,loopTiming,wsLoopTiming,otaLoopTiming,routeStatusTiming;static RuntimeOpt::AtomicTiming httpLoopTiming;
static std::atomic<bool> otaBusy{false};static std::atomic<uint32_t> httpBusyRejects{0};static uint32_t navBytes=1663,navMaxBytes=1692;static bool detailedNextNav=false;static void* httpHandle=(void*)1;static char dashboardBuffer[5120];
struct CalRow{uint32_t x;};static CalRow* calRows=nullptr;constexpr unsigned CAL_CAP=100;
struct Esp{unsigned getFreeHeap(){return 126852;}unsigned getMinFreeHeap(){return 97500;}}ESP;constexpr int MALLOC_CAP_8BIT=0;static unsigned heap_caps_get_largest_free_block(int){return 77812;}static unsigned getCpuFrequencyMhz(){return 240;}
struct Sensors{uint32_t maxIrGapUs=13662;};static Sensors snapshot(){return {};}
static uint32_t millis(){return 25999;}static bool navActive(){return MotorBench::active.load();}static RuntimeOpt::Mode currentMode(const MotorBench::Snapshot&){return RuntimeOpt::IDLE;}
static uint32_t requested=42;static bool motorArg(const char*,uint32_t,uint32_t,uint32_t& out){out=requested;return true;}
struct Server{int code;std::string body;void send(int n,const char*,const char* b){code=n;body=b;}void sendHeader(const char*,const char*){}}server;
'''
main=r'''
int main(){navLease.begin(1,42,1000,true);auto& d=navLease.diag;for(unsigned i=1;i<=70;i++){navLease.accept(i,1000+i*100);d.rx(i*100,i,NavWire::HeartbeatDiag::ACCEPTED);d.ack(i*100,i,true);}d.poll(1000,1);d.poll(501000,501);d.mutex(490000,501);d.rx(24900,71,NavWire::HeartbeatDiag::MOTOR_REJECT);MotorBench::active=true;serveCommsLog();assert(server.code==409);serveRuntime();assert(server.code==409);MotorBench::active=false;requested=43;serveCommsLog();assert(server.code==404);requested=42;serveCommsLog();assert(server.code==200);std::cout<<server.body<<"\n";serveRuntime();assert(server.code==200);std::cout<<server.body<<"\n";}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'main.cpp';p.write_text(pre+fn+main);exe=Path(d)/'test';subprocess.run(['g++','-std=c++17','-I'+str(root),str(p),'-o',str(exe)],check=True);a,b=map(json.loads,subprocess.check_output([str(exe)],text=True).splitlines());assert a['id']==b['session_id']==42 and a['terminal_ms']==b['session_terminal_ms']==24913 and a['terminal_lease_age_ms']==506 and b['route_event_cap']==512;assert a['received']==71 and a['denied']==1 and a['ack_sent']==70 and a['retained_records']==64 and a['records'][0][1]==8 and a['records'][-1]==[24900,71,3];assert a['poll_gap_max_us']==b['session_poll_gap_us_max']==500000 and a['mutex_wait_max_us']==490000
print('PASS V196 exact diagnostic endpoints: stopped-only, correct mission ID, JSON bounds, ring and terminal data, runtime consistency.')
