from pathlib import Path
import tempfile,subprocess,json
root=Path(__file__).resolve().parent.parent
s=(root/'AMR_v1_9_6.ino').read_text();fn=s[s.index('static void serveHttpDiag(){'):s.index('static void guardedHttp(',s.index('static void serveHttpDiag(){'))]
pre=r'''
#include "HttpTimingDiag.h"
#include "RuntimeOpt.h"
#include "NavWire.h"
#include <cstdio>
#include <cassert>
#include <iostream>
#include <string>
static HttpTimingDiag::Ring httpDiag;static RuntimeOpt::AtomicTiming httpLoopTiming,appLoopHoldTiming;static RuntimeOpt::Timing wsLoopTiming,otaLoopTiming;static std::atomic<uint32_t> httpBusyRejects{0};static std::atomic<bool> otaBusy{false};static NavWire::StartGate navGate;static char dashboardBuffer[5120];
namespace MotorBench{static std::atomic<bool> active{false};}
static uint32_t millis(){return 1;}static uint32_t cursor=0;static bool valid=true;static bool motorArg(const char*,uint32_t,uint32_t,uint32_t& v){v=cursor;return valid;}
struct Server{int code;std::string body;void send(int n,const char*,const char* b){code=n;body=b;}void sendHeader(const char*,const char*){}}server;
'''
main=r'''
int main(){for(unsigned i=0;i<300;++i){auto before=httpDiag.next;httpDiag.push(1000+i,100+i,150+i,25,1,i%3);httpDiag.finish(before,200+i);}assert(httpDiag.oldest()==44&&httpDiag.next==300);MotorBench::active=true;serveHttpDiag();assert(server.code==409);MotorBench::active=false;valid=false;serveHttpDiag();assert(server.code==400);valid=true;serveHttpDiag();assert(server.code==200);std::cout<<server.body<<"\n";cursor=299;serveHttpDiag();std::cout<<server.body<<"\n";cursor=400;serveHttpDiag();std::cout<<server.body<<"\n";}
'''
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'t.cpp';p.write_text(pre+fn+main);e=Path(t)/'test';subprocess.run(['g++','-std=c++17','-I'+str(root),str(p),'-o',str(e)],check=True);a,b,c=map(json.loads,subprocess.check_output([str(e)],text=True).splitlines());assert a['first']==44 and a['next']==68 and len(a['rows'])==24 and a['rows'][0]==[44,1044,144,194,25,244,1,2];assert b['rows'][0][0]==299 and c['rows']==[]
print('PASS HTTP ring, paging, stopped-only, bounds and timings.')
