"""Compile exact sensor producer and diagnostic JSON with controlled echo pins/time."""
from pathlib import Path
import re,subprocess,tempfile
root=Path(__file__).resolve().parent.parent
s=(root/'AMR_v1_9_4.ino').read_text()
def fn(name):
 m=re.search(r'^static [^\n]+\b'+name+r'\([^\n]*\)\s*\{',s,re.M);assert m,name
 return s[m.start():s.index('\n}',m.end())+2]
pre=r'''
#include "EchoState.h"
#include <stdint.h>
#include <stddef.h>
#include <cstdio>
#include <cstring>
#include <atomic>
#include <cassert>
#include <iostream>
struct Range {uint16_t rawMm,medianMm,normMm,baseMm;uint32_t ms,count,failures;bool valid;EchoState::Status echo;uint16_t lastValidMm;};
struct State{Range range[3];uint32_t maxRangeGapUs[3];};static State shared{};
static bool lastRangeSeen[3]{};static uint32_t lastRangeUs[3]{};static uint8_t histCount[3]{},histPos[3]{};
static uint32_t t=0,triggerAt=0,nextUs=0;static uint8_t nextSensor=0;static int8_t activeEcho=-1;static bool rose=false,complete=false;static uint32_t pulseUs=0;
static constexpr uint8_t N=3,ECHO[3]={0,1,2},TRIG[3]={3,4,5};static constexpr uint32_t ECHO_TIMEOUT=EchoState::TIMEOUT_US,US_PERIOD=65000;static bool pins[6]{};static std::atomic<bool> otaBusy{false};
#define HIGH 1
#define LOW 0
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
static uint32_t micros(){return t;} static uint32_t millis(){return t/1000;}static bool due(uint32_t n,uint32_t d){return int32_t(n-d)>=0;}
static bool digitalRead(int p){return pins[p];} static void digitalWrite(int p,bool h){pins[p]=h;}static void delayMicroseconds(int){}
static void resetNorm(uint8_t){}static uint16_t median(uint8_t,uint16_t v){return v;}static uint16_t normalizeRange(uint8_t,uint16_t v){return v;}static uint16_t updateCbfBase(uint8_t,uint16_t v){return v;}static uint16_t cbfValue(uint16_t v,uint8_t){return v;}
static void calRecord(uint8_t,uint8_t,uint32_t,uint16_t,uint16_t,uint16_t,uint16_t){}
'''
main=r'''
int main(){using namespace EchoState;
 pollUltrasonic(t);assert(activeEcho==0);t=30000;rose=true;pins[0]=true;pollUltrasonic(t);assert(activeEcho==0&&shared.range[0].count==0);
 t=38000;pulseUs=38000;complete=true;pins[0]=false;pollUltrasonic(t);assert(shared.range[0].echo==NO_ECHO&&!shared.range[0].valid&&!shared.range[0].rawMm&&activeEcho==-1);
 char b[300];rangeJson(b,sizeof(b),shared.range[0],millis(),1);assert(strstr(b,"\"echo_state\":\"NO_ECHO\"")&&strstr(b,"\"mm\":null"));
 t=65000;pins[1]=true;pollUltrasonic(t);assert(shared.range[1].echo==FAULT&&activeEcho==-1);
 t=130000;pollUltrasonic(t);assert(activeEcho==2);t=175000;pollUltrasonic(t);assert(shared.range[2].echo==NO_ECHO&&activeEcho==-1);
 t=195000;pollUltrasonic(t);rose=true;complete=true;pulseUs=3000;t+=3000;pollUltrasonic(t);assert(shared.range[0].valid&&shared.range[0].lastValidMm==515);rangeJson(b,sizeof(b),shared.range[0],millis(),1);assert(strstr(b,"\"echo_state\":\"VALID\"")&&strstr(b,"\"raw_mm\":515"));
 t=260000;pins[1]=false;pollUltrasonic(t);t=305000;pollUltrasonic(t);assert(shared.range[1].echo==FAULT); // fault cannot be cleared by no echo
 t=325000;pollUltrasonic(t);rose=true;pins[2]=true;t=370000;pollUltrasonic(t);assert(shared.range[2].echo==FAULT);pins[2]=false;
 t=390000;pollUltrasonic(t);t=435000;pollUltrasonic(t);assert(shared.range[0].echo==NO_ECHO&&shared.range[0].lastValidMm==515&&!shared.range[0].valid&&shared.range[0].rawMm==0);
 t=455000;pollUltrasonic(t);rose=true;complete=true;pulseUs=3000;t+=3000;pollUltrasonic(t);assert(shared.range[1].echo==VALID);
 rangeJson(b,sizeof(b),shared.range[1],millis()+451,1);assert(strstr(b,"\"echo_state\":\"STALE\"")&&strstr(b,"\"mm\":null"));
 std::cout<<"PASS V181 actual pollUltrasonic/recordRange/rangeJson: 38ms timeout pulse, no rise, pre-high/stuck-high, fault latch, real measurement clears fault, raw JSON null, retained prior valid, cadence and stale.\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.cpp';p.write_text(pre+'\n'.join(fn(n) for n in ['recordRange','pollUltrasonic','rangeJson'])+main);o=Path(d)/'test';subprocess.run(['g++','-std=c++17','-Wformat=2','-I'+str(root),str(p),'-o',str(o)],check=True);subprocess.run([str(o)],check=True)
