// Unidad privada astra / HttpTimingDiag.h
#pragma once
// dependencia global: stdint.h
namespace HttpTimingDiag {
constexpr uint32_t CAP=256;
enum Kind:uint8_t { OTHER=0, STATUS=1, HEARTBEAT=2, PREVIEW=3, TRACE=4, STOP=5, RUNTIME=6 };
struct Record {uint32_t serial,tag,atUs,waitUs,handlerUs,totalUs;uint8_t kind,outcome;};
// Single writer and reader: HTTP worker. outcome=0 handler dispatched (not HTTP status), 1 mutex timeout, 2 admission denied.
struct Ring {
 Record rows[CAP]{};uint32_t next=0;
 void push(uint32_t tag,uint32_t at,uint32_t wait,uint32_t handler,uint8_t kind,uint8_t outcome){rows[next%CAP]={next,tag,at,wait,handler,0,kind,outcome};++next;}
 void finish(uint32_t before,uint32_t total){if(next!=before)rows[(next-1)%CAP].totalUs=total;}
 uint32_t oldest()const{return next>CAP?next-CAP:0;}
 const Record& at(uint32_t n)const{return rows[n%CAP];}
};
}
