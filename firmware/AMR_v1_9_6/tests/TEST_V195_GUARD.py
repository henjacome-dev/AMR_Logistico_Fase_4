"""Compile exact HTTP admission wrapper with host stubs. Not FreeRTOS scheduling proof."""
from pathlib import Path
import re,tempfile,subprocess
root=Path(__file__).resolve().parent.parent
s=(root/'AMR_v1_9_6.ino').read_text()
a=s.index('static void guardedHttp(');b=s.index('\nstatic void httpWorker(',a);fn=s[a:b]
pre=r'''
#include <cassert>
#include <cstdint>
#include <functional>
#include <atomic>
#include <iostream>
#include "NavWire.h"
#include "HttpTimingDiag.h"
static HttpTimingDiag::Ring httpDiag;
static uint32_t micros(){static uint32_t us=0;return ++us;}
static bool motorArg(const char*,uint32_t,uint32_t,uint32_t&){return false;}
using HTTPMethod=int;
constexpr int pdTRUE=1,portMAX_DELAY=-1;
#define pdMS_TO_TICKS(x) (x)
int mx=1;int* appMutex=&mx;bool held=false,deny=false,active=false;uint32_t now=100;int calls=0;
int xSemaphoreTake(int*,int){if(deny||held)return 0;held=true;return 1;}void xSemaphoreGive(int*){assert(held);held=false;}
static bool navActive(){return active;}static uint32_t millis(){return now;}
static NavWire::Lease navLease;static NavWire::StartGate navGate;static std::atomic<bool> otaBusy{false};static std::atomic<uint32_t> httpBusyRejects{0};
struct Server{std::function<void()> cb;int status=0;void on(const char*,int,std::function<void()> f){cb=f;}void send(int n,const char*,const char*){assert(!held);status=n;}}server;
static void handler(){assert(held);++calls;}
'''
main=r'''
int main(){guardedHttp("/foo",0,handler);server.cb();assert(calls==1&&!held);active=true;server.cb();assert(calls==1&&server.status==409&&navLease.httpDeferred==1&&!held);active=false;navGate.arm(0,1,2,now);server.cb();assert(calls==1&&server.status==409);navGate.clear();otaBusy=true;server.cb();assert(calls==1&&server.status==409);otaBusy=false;deny=true;server.cb();assert(calls==1&&server.status==503);deny=false;active=true;guardedHttp("/api/motor/stop",1,handler,true);server.cb();assert(calls==2&&!held);assert(httpBusyRejects==4);assert(httpDiag.next==6);assert(httpDiag.at(4).outcome==1);assert(httpDiag.at(5).kind==HttpTimingDiag::STOP);std::cout<<"PASS V195 HTTP guard: active, prepare, OTA, contention, STOP exception, release before rejection.\n";}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'guard.cpp';p.write_text(pre+fn+main);exe=Path(d)/'guard';subprocess.run(['g++','-std=c++17','-I'+str(root),str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
assert 'wsServer.disableHeartbeat()' in s and 'wsServer.enableHeartbeat(' not in s
assert s.count('server.handleClient()')==1 and 'guardedHttp("/api/motor/stop",HTTP_POST,serveMotorStop,true)' in s
assert 'if(!MotorBench::active.load()&&!navGate.live(millis())){ArduinoOTA.handle()' in s
assert 'wsServer.WebSocketsServerCore::loop()' in s
assert 'LOC_LEASE_MS=500' in (root/'MotorBench.h').read_text()
assert 'lwip_send(fd,frame,n,MSG_DONTWAIT)' in (root/'AmrWebSocket.h').read_text()
print('PASS V195 integration invariants: isolated HTTP, deferred OTA and WS upgrade, nonblocking app TX, 500 ms watchdog.')
