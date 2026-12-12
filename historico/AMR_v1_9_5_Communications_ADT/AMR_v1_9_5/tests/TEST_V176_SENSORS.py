"""Host extraction of actual compact lineRead, with fake producer and time."""
from pathlib import Path
import re,tempfile,subprocess
root=Path(__file__).resolve().parent.parent
src=(root/'AMR_v1_9_5.ino').read_text()
m=re.search(r'^static LineFollower::Sample lineRead\(\)\{',src,re.M);assert m
fn=src[m.start():src.index('\n}',m.end())+2]
pre=r'''
#include "RuntimeOpt.h"
#include <atomic>
#include <cassert>
#include <iostream>
struct Range {uint16_t rawMm,medianMm,normMm,baseMm;uint32_t ms,count,failures;bool valid;EchoState::Status echo;uint16_t lastValidMm;};
struct State {Range range[3];uint8_t ir;uint32_t irMs,irCount;};
static State shared{};static std::atomic<bool> otaBusy{false};static uint8_t irPolarity[]={1,1,1};static uint32_t t=1000;
static uint32_t millis(){return t;}
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
'''
main=r'''
int main(){shared.ir=2;shared.irMs=t;shared.irCount=5;
 for(auto& r:shared.range){r.rawMm=500;r.ms=t;r.count=1;r.valid=true;}
 shared.range[1].rawMm=211;shared.range[2].rawMm=451;
 auto a=lineRead();assert(a.bits==2&&a.irFresh&&a.frontFresh&&a.irSeq==5&&a.leftFresh&&a.rightFresh&&a.leftMm==211&&a.rightMm==451);
 shared.range[1].ms=t-350;assert(lineRead().leftFresh&&lineRead().leftAgeMs==350);shared.range[1].ms=t-351;assert(!lineRead().leftFresh);shared.range[2].valid=false;assert(!lineRead().rightFresh);shared.range[2].valid=true;shared.range[2].count=0;assert(!lineRead().rightFresh);
 t=20;shared.irMs=UINT32_MAX-10;shared.range[0].ms=shared.range[1].ms=shared.range[2].ms=UINT32_MAX-10;shared.range[2].count=1;a=lineRead();assert(a.leftFresh&&a.rightFresh&&a.irFresh&&a.frontFresh&&a.irAgeMs==31&&a.frontAgeMs==31);otaBusy=true;a=lineRead();assert(!a.leftFresh&&!a.rightFresh&&!a.irFresh&&!a.frontFresh);otaBusy=false;irPolarity[0]=0;assert(!lineRead().irFresh);
 irPolarity[0]=1; t=1000; shared.irMs=t;
 for(auto& r:shared.range){r.ms=t;r.count=5;r.echo=EchoState::NO_ECHO;r.valid=false;r.rawMm=0;r.lastValidMm=500;}
 a=lineRead();assert(!a.frontFresh&&!a.leftFresh&&!a.rightFresh&&a.frontEcho==EchoState::NO_ECHO&&a.frontMm==0);
 auto op=LineFollower::openSpace(a);assert(op.frontFresh&&op.leftFresh&&op.rightFresh&&op.frontMm==500);
 shared.range[0].lastValidMm=0;assert(!LineFollower::openSpace(lineRead()).frontFresh);
 shared.range[0].lastValidMm=190;op=LineFollower::openSpace(lineRead());assert(op.frontFresh&&op.frontMm==190);
 shared.range[0].echo=EchoState::FAULT;assert(!LineFollower::openSpace(lineRead()).frontFresh);
 shared.range[0].echo=EchoState::NO_ECHO;shared.range[0].ms=t-351;assert(!LineFollower::openSpace(lineRead()).frontFresh);
 shared.range[0].ms=t;otaBusy=true;assert(!LineFollower::openSpace(lineRead()).frontFresh);otaBusy=false;
 std::cout<<"PASS V181 actual lineRead: NO_ECHO distinct, first valid required, retained close, fault, stale, OTA.\n";
 std::cout<<"PASS V176 actual lineRead: side mapping, raw values, validity, 350ms freshness boundary, wrap, OTA, polarity.\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'read.cpp';p.write_text(pre+fn+main);out=Path(d)/'read';subprocess.run(['g++','-std=c++11','-I'+str(root),str(p),'-o',str(out)],check=True);subprocess.run([str(out)],check=True)
