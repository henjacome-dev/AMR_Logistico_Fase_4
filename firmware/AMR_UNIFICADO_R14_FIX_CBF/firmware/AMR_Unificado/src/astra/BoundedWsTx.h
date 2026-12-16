// Unidad privada astra / BoundedWsTx.h
#pragma once
// dependencia global: stdint.h
// dependencia global: stddef.h
// dependencia global: string.h
// Server->browser RFC6455 text, unmasked, FIN, length <=5120. One contiguous
// frame, one nonblocking send. Never retry or append after a partial frame.
namespace BoundedWsTx {
constexpr size_t MAX_PAYLOAD=5120, MAX_FRAME=MAX_PAYLOAD+4;
inline size_t encode(uint8_t* dst,size_t cap,const uint8_t* payload,size_t n){
 if(!dst||!payload||!n||n>MAX_PAYLOAD)return 0;
 const size_t h=n<=125?2:4;if(cap<h+n)return 0;
 dst[0]=0x81;dst[1]=n<=125?uint8_t(n):126;
 if(h==4){dst[2]=uint8_t(n>>8);dst[3]=uint8_t(n);}
 memcpy(dst+h,payload,n);return h+n;
}
enum Outcome:uint8_t { SENT, RETRY_LATER, CLOSE };
inline Outcome outcome(int64_t written,size_t total,bool transient){
 if(written==int64_t(total)&&total)return SENT;
 if(written<0&&transient)return RETRY_LATER; // no bytes written
 return CLOSE; // partial or fatal: never corrupt subsequent frames
}
}
