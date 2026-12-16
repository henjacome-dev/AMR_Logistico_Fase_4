// Unidad privada astra / NavWire.h
#pragma once
// dependencia global: stdint.h
// dependencia global: stddef.h
// dependencia global: string.h
namespace NavWire {
// Exact ASCII commands; bounded length, no String allocations, no trailing data.
inline bool args(const uint8_t* p,size_t len,const char* verb,uint32_t* out,size_t count){
  size_t k=strlen(verb);if(len>96||len<=k||memcmp(p,verb,k)!=0)return false;
  for(size_t i=0;i<count;i++){
    if(k>=len||p[k++]!=' ')return false;
    uint32_t v=0;size_t digits=0;
    while(k<len&&p[k]>='0'&&p[k]<='9'){
      uint32_t d=p[k++]-'0';if(++digits>10||v>(UINT32_MAX-d)/10)return false;v=v*10+d;
    }
    if(!digits)return false;out[i]=v;
  }
  return k==len;
}
enum NetOp : uint8_t { WS_POLL=0, ACK_SEND=1, STATUS_SEND=2, NET_OP_COUNT=3 };
struct NetTiming {
 uint32_t maxUs[NET_OP_COUNT]={},maxAtMs[NET_OP_COUNT]={},lastSlowUs=0,lastSlowAtMs=0,slowCount=0;
 uint8_t lastSlowOp=255;
 void observe(NetOp op,uint32_t elapsedUs,uint32_t atMs){
  if(op>=NET_OP_COUNT)return;
  if(elapsedUs>maxUs[op]){maxUs[op]=elapsedUs;maxAtMs[op]=atMs;}
  if(elapsedUs>=100000){lastSlowUs=elapsedUs;lastSlowAtMs=atMs;lastSlowOp=op;++slowCount;}
 }
};
// Retained bounded diagnostic history, single writer under appMutex. No control authority.
struct HeartbeatDiag {
 enum Outcome : uint8_t { ACCEPTED=0, BAD_TOKEN=1, BAD_OWNER_OR_SEQ=2, MOTOR_REJECT=3, MALFORMED=4, ACK_FAILED=5 };
 struct Entry {uint32_t ms,seq;uint8_t outcome;};
 static constexpr uint16_t CAP=64;
 Entry rows[CAP]={};uint32_t total=0,received=0,denied=0,ackSent=0,ackFailed=0,malformed=0,lastRxMs=0;
 uint32_t pollUs=0,pollGapMax=0,pollGapAt=0,mutexMax=0,mutexAt=0,polls=0;
 uint32_t terminalMs=0,terminalLeaseAge=0,observedStopMs=0;bool tracking=false,finished=false;
 void begin(){*this=HeartbeatDiag{};tracking=true;}
 void push(uint32_t ms,uint32_t seq,Outcome o){rows[total%CAP]={ms,seq,uint8_t(o)};++total;}
 void rx(uint32_t ms,uint32_t seq,Outcome o){++received;lastRxMs=ms;if(o!=ACCEPTED)++denied;if(o==MALFORMED)++malformed;push(ms,seq,o);}
 void ack(uint32_t ms,uint32_t seq,bool ok){if(ok)++ackSent;else{++ackFailed;push(ms,seq,ACK_FAILED);}}
 void poll(uint32_t us,uint32_t ms){if(!tracking)return;if(polls){uint32_t gap=us-pollUs;if(gap>pollGapMax){pollGapMax=gap;pollGapAt=ms;}}pollUs=us;++polls;}
 void mutex(uint32_t us,uint32_t ms){if(tracking&&us>mutexMax){mutexMax=us;mutexAt=ms;}}
 void finish(uint32_t ms,uint32_t age,uint32_t seen){if(!tracking)return;terminalMs=ms;terminalLeaseAge=age;observedStopMs=seen;tracking=false;finished=true;}
 uint32_t count()const{return total<CAP?total:CAP;}
 const Entry& at(uint32_t i)const{return rows[(total-count()+i)%CAP];}
};
struct Lease {
  int16_t client=-1;uint32_t id=0,seq=0,accepted=0,last=0,maxGap=0,rejected=0;
  bool routeMode=false,statusPending=false;
  uint32_t began=0,httpDeferred=0;NetTiming net;HeartbeatDiag diag;
  static constexpr uint32_t ROUTE_STATUS_MS=500;
  void requestStatus(){if(routeMode&&client>=0)statusPending=true;}
  bool takeStatus(uint8_t& c){if(!statusPending||client<0)return false;statusPending=false;c=uint8_t(client);return true;}
  void begin(uint8_t c,uint32_t i,uint32_t now,bool route=false){client=c;id=i;seq=accepted=maxGap=rejected=0;last=began=now;httpDeferred=0;net=NetTiming{};diag.begin();routeMode=route;statusPending=false;}
  bool matches(uint8_t c,uint32_t i)const{return client==c&&id==i&&i!=0;}
  bool eligible(uint8_t c,uint32_t i,uint32_t n)const{return matches(c,i)&&n>seq;}
  void accept(uint32_t n,uint32_t now){uint32_t gap=now-last;if(gap>maxGap)maxGap=gap;last=now;seq=n;++accepted;}
  void release(){client=-1;statusPending=false;routeMode=false;}
};
struct StartGate {
  static constexpr uint32_t TTL_MS=1000;
  int16_t client=-1; uint32_t guard=0, nonce=0, at=0;
  bool live(uint32_t now) const {return client>=0&&uint32_t(now-at)<TTL_MS;}
  void clear(){client=-1;guard=nonce=at=0;}
  void arm(uint8_t c,uint32_t g,uint32_t n,uint32_t now){client=c;guard=g;nonce=n;at=now;}
  bool consume(uint8_t c,uint32_t g,uint32_t n,uint32_t now){
    if(!live(now)||client!=c||guard!=g||!n||nonce!=n)return false;
    clear();return true;
  }
};
}
