"""Test actual calibration recorder/release/CSV handlers with fake HTTP & locks."""
from pathlib import Path
import subprocess,tempfile,re
root=Path(__file__).resolve().parent.parent
source=(root/'AMR_v1_9_5.ino').read_text()
def func(name):
 m=re.search(r'^static [^\n]+\b'+name+r'\([^\n]*\)\s*\{',source,re.M);assert m,name
 # functions with single-line body vs multi-line body
 if source[m.end():source.index('\n',m.end())].endswith('}'):end=source.index('\n',m.end())
 else:end=source.index('\n}',m.end())+2
 return source[m.start():end]+'\n'
pre=r'''
#include "MotorBench.h"
#include "NavWire.h"
#include "CsvBlocks.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
static bool failAlloc=false;
void* operator new[](size_t n,const std::nothrow_t&) noexcept{if(failAlloc)return nullptr;try{return ::operator new[](n);}catch(...){return nullptr;}}
static uint32_t millis(){return uint32_t(clockUs/1000);} static uint32_t micros(){return uint32_t(clockUs);}
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
static int calMux;
struct CalRow { uint32_t us;uint32_t pulse;uint16_t a,b,c,d;uint8_t status;};
static constexpr size_t CAL_CAP=200;static CalRow* calRows=nullptr;
static std::atomic<bool> calActive{false};static bool irGuidedRunning=false;
static uint8_t calKind=3,calResult=0,calProfile=1;static int calTcsMode=1;
static uint16_t calCount=0,calTarget=200;static uint32_t calStartUs=0;
static char calRef[33]="max_ref_123456789012345678901234";
static const char* VERSION="1.7.6";static const char* calNames[]={"US_F","US_I","US_D","TCS","IR"};
static NavWire::StartGate navGate;
static bool calTokenOK(){return true;}static bool requireMaintenance(){return true;}static void irGuidedFinish(){}
struct Client{bool live=true;uint8_t connected(){return live ? 1 : 0;}};
struct Server {int code=0;size_t size=0,maxBlock=0,blocks=0;bool drop=false;Client c;std::string body;void send(int k,const char*,const char* b){code=k;body=b;}void sendHeader(const char*,const char*){}void setContentLength(size_t n){size=n;}Client& client(){return c;}void sendContent(const char* p,size_t n){body.append(p,n);if(n>maxBlock)maxBlock=n;++blocks;if(drop)c.live=false;}}server;
'''
main=r'''
int main(){assert(!calRows);failAlloc=true;assert(!ensureCalRows()&&!calRows);failAlloc=false;assert(ensureCalRows()&&calRows);calActive=true;calResult=1;
 for(unsigned i=0;i<200;++i){clockUs+=60000;calRecord(3,1,0,65535,i,2345,4321);}assert(!calActive&&calResult==2&&calCount==200);
 serveCalCsv();assert(server.code==200&&server.body.size()==server.size&&server.maxBlock<=1024&&server.blocks>1&&calCount==200&&calRows);
 std::string expected="version,sensor,referencia,perfil,tcs_modo,resultado,muestra,t_us,status,pulse_us,a,b,c,d\n";char row[256];for(unsigned i=0;i<200;++i){snprintf(row,sizeof(row),"1.7.6,TCS,%s,1,1,2,%u,%u,1,0,65535,%u,2345,4321\n",calRef,i+1,(i+1)*60000,i);expected+=row;}assert(server.body==expected);
 server.drop=true;serveCalCsv();assert(server.body.size()<server.size&&calRows&&calCount==200);server.c.live=true;server.drop=false;serveCalCsv();assert(server.body==expected);
 calActive=true;serveCalRelease();assert(server.code==409&&calRows);calStop(3);serveCalRelease();assert(server.code==200&&!calRows&&calCount==0&&calTarget==0);serveCalCsv();assert(server.code==409);
 std::cout<<"PASS V175 actual .ino calibration: OOM, 200 rows, byte-identical CSV, bounded blocks, retry after disconnect, retention/release and active capture rejection; host CalRow="<<sizeof(CalRow)<<" B.\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'csv.cpp';p.write_text(pre+''.join(func(n) for n in ['ensureCalRows','calRecord','calStop','serveCalRelease','serveCalCsv'])+main)
 out=Path(d)/'csv';subprocess.run(['g++','-std=c++17','-O2','-Wall','-Wformat=2','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation','-I'+str(root),'-I'+str(root/'tests/stubs'),str(p),'-o',str(out)],check=True);subprocess.run([str(out)],check=True)
