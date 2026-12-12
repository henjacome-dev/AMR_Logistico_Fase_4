#include "MotorBench.h"
#include "CsvBlocks.h"
#include <cassert>
#include <iostream>
#include <string>
#include <cstdio>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
static bool failAlloc=false;
void* operator new[](size_t n,const std::nothrow_t&) noexcept{if(failAlloc)return nullptr;try{return ::operator new[](n);}catch(...){return nullptr;}}
using namespace MotorBench;
LineFollower::Sample sample{2,true,true,500,1};
LineFollower::Sample reader(){return sample;}
bool nav(uint32_t id,bool detail=false){return startLoc(id,512,512,true,false,true,51,20,true,200,5000,false,reader,50,1,false,detail);}
bool manual(uint32_t id){return startLoc(id,512,512,true,false,true,51,20,true,200);}
int main(){
 assert(init());assert(!fullTrace&&combined().traceBytes==0);assert(sizeof(navTrace)==sizeof(Trace)*16);
 failAlloc=true;assert(!manual(1)&&!active.load()&&!pins[STBY]&&!fullTrace);assert(!nav(2,true)&&!active.load()&&!pins[STBY]);
 // Compact nav can start without any experimental heap allocation.
 assert(nav(3));assert(!fullTrace&&traceCapacity==16&&!traceDetailed);assert(!releaseTrace());
 auto s=combined();assert(s.status.id==3&&s.line.mode&&s.line.nodes.goal==1);for(unsigned i=0;i<50;++i){record(clockUs,1);record(clockUs,2);}assert(traceNext==1);
 record(clockUs,30);stop(MANUAL);assert(traceNext==3&&traceBatch(3,0).rows[1].event==30);assert(releaseTrace()&&traceNext==0);
 failAlloc=false;assert(manual(4)&&fullTrace&&traceCapacity==1024);record(clockUs,1);stop(MANUAL);const auto before=traceBatch(4,0);assert(before.total==3&&combined().traceBytes==sizeof(Trace)*1024);
 assert(!nav(5)&&!active.load()&&!pins[STBY]);const auto after=traceBatch(4,0);assert(after.total==before.total&&after.id==4);assert(releaseTrace()&&!fullTrace);
 assert(nav(6,true)&&traceDetailed&&fullTrace);record(clockUs,1);stop(MANUAL);assert(traceNext==3);assert(!nav(7));assert(releaseTrace());assert(nav(8));stop(MANUAL);
 // Validity exactly equivalent to the V174 age predicates, including wrap.
 using namespace RuntimeOpt;
 SensorInputs in{7,100,12,100,5,200,true};auto x=lineSample(in,200,true,true);assert(x.irFresh&&x.frontFresh&&x.irSeq==12&&x.bits==7&&x.frontMm==200);assert(LineFollower::decide(x,50).decision==LineFollower::OBSTACLE);
 assert(!lineSample(in,201,true,true).irFresh);assert(lineSample(in,450,true,true).frontFresh);assert(!lineSample(in,451,true,true).frontFresh);assert(!lineSample(in,101,false,true).frontFresh);assert(!lineSample(in,101,true,false).irFresh);in.irMs=in.frontMs=UINT32_MAX-25;assert(lineSample(in,20,true,true).irFresh);in.irCount=0;in.frontCount=0;assert(!lineSample(in,20,true,true).irFresh&&!lineSample(in,20,true,true).frontFresh);
 assert(mode(false,false,false,false,false,false,false)==RuntimeOpt::IDLE);assert(mode(false,false,false,false,false,true,false)==PREPARING);assert(mode(false,false,false,true,true,false,false)==NAVIGATION);assert(mode(false,false,false,true,false,false,false)==RuntimeOpt::MANUAL);assert(mode(false,false,false,false,false,false,true)==MAINTENANCE);assert(mode(false,false,true,false,false,false,false)==ROS);assert(mode(true,false,false,true,true,false,false)==OTA);assert(mode(false,true,false,false,false,false,false)==RESTART);for(auto m:{NAVIGATION,RuntimeOpt::MANUAL,PREPARING,ROS,OTA,RESTART})assert(!maintenanceAllowed(m));assert(maintenanceAllowed(MAINTENANCE)&&maintenanceAllowed(RuntimeOpt::IDLE));
 const char* header="index,raw,ref\n";auto fmt=[](size_t i,char* buf,size_t n){return snprintf(buf,n,"%zu,%u,abcdefghijklmnopqrstuvwxyz123456\n",i+1,65535u);};size_t len=0;assert(CsvBlocks::length(header,200,fmt,len));std::string whole=header,stream;char row[256];for(size_t i=0;i<200;++i){fmt(i,row,sizeof(row));whole+=row;}unsigned blocks=0;assert(CsvBlocks::stream(header,200,fmt,[&](const char* p,size_t n){assert(n<=1024);++blocks;stream.append(p,n);return true;}));assert(len==whole.size()&&whole==stream&&blocks>1);assert(!CsvBlocks::stream(header,200,fmt,[](const char*,size_t){return false;}));auto bad=[](size_t,char*,size_t){return 256;};assert(!CsvBlocks::length(header,1,bad,len));
 RuntimeOpt::Timing t;t.observe(11);t.observe(7);assert(t.maxUs==11&&t.lastUs==7&&t.count==2);
 std::cout<<"PASS V175: on-demand trace, OOM fail-closed, optional full nav trace, explicit release, retained data, compact node/stop events, coherent motor snapshot, sensor freshness/wrap, mode gates, CSV exact block bytes and abort. Trace row size (host)="<<sizeof(Trace)<<", compact ring="<<sizeof(navTrace)<<" B.\n";
}
