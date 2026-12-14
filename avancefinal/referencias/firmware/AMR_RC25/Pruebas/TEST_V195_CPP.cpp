#include "ProfileStore.h"
#include "NavWire.h"
#include "RuntimeOpt.h"
#include "BoundedWsTx.h"
#include <cassert>
#include <iostream>
#include <vector>
int main(){
 using namespace NavProfile;
 const auto base=factory(2);assert(!validate(base));
 assert(base.follow2I==35&&base.follow2D==35);
 assert(base.cross1I==35&&base.cross1D==50&&base.cross2I==35&&base.cross2D==35);
 assert(base.cross3I==35&&base.cross3D==48&&base.cross4I==42&&base.cross4D==30&&base.cross6I==42&&base.cross6D==30);
 assert(base.follow3D==45&&base.follow4I==45&&base.follow6I==40);
 for(uint8_t i=0;i<COUNT;i++)assert(validStored(fresh(i)));
 // Stored known V194 factory lineage migrates only in RAM; NVS unchanged.
 auto old=base;old.cross3D=45;old.cross4I=45;old.cross6I=40;
 ProfileStore::load();assert(!ProfileStore::apply(2,old,true));auto raw=Preferences::data;
 ProfileStore::load();assert(ProfileStore::temporary[2]);assert(ProfileStore::slots[2].config.cross3D==48&&ProfileStore::slots[2].config.cross4I==42&&ProfileStore::slots[2].config.cross6I==42);assert(validStored(ProfileStore::slots[2]));assert(Preferences::data==raw);
 assert(!ProfileStore::reload(2)&&ProfileStore::temporary[2]);
 assert(!ProfileStore::apply(2,base,true));ProfileStore::load();assert(!ProfileStore::temporary[2]);
 // Preserve a true custom profile, including unrelated fields and unknown cross values.
 auto custom=old;custom.follow2I=36;assert(!ProfileStore::apply(2,custom,true));raw=Preferences::data;ProfileStore::load();assert(!ProfileStore::temporary[2]&&ProfileStore::slots[2].config.follow2I==36&&ProfileStore::slots[2].config.cross3D==45&&Preferences::data==raw);
 custom=old;custom.cross6I=44;assert(!ProfileStore::apply(2,custom,true));ProfileStore::load();assert(ProfileStore::slots[2].config.cross6I==44&&!ProfileStore::temporary[2]);
 // Per-lease diagnostic reset and retained terminal values.
 NavWire::Lease l;l.begin(1,42,100,true);l.accept(1,110);l.net.observe(NavWire::WS_POLL,937490,30800);l.net.observe(NavWire::ACK_SEND,120,30801);l.net.observe(NavWire::STATUS_SEND,200000,30802);++l.httpDeferred;
 assert(l.net.maxUs[0]==937490&&l.net.maxAtMs[0]==30800&&l.net.slowCount==2&&l.net.lastSlowOp==NavWire::STATUS_SEND);l.release();assert(l.id==42&&l.net.maxUs[0]==937490);l.begin(2,43,500,true);assert(!l.net.maxUs[0]&&!l.net.slowCount&&!l.httpDeferred&&l.began==500);
 RuntimeOpt::AtomicTiming a;a.observe(937490);a.observe(20);assert(a.maxUs==937490&&a.lastUs==20&&a.count==2);
 // Unmasked server text, lengths 125/126 and max; reject invalid buffer.
 uint8_t payload[BoundedWsTx::MAX_PAYLOAD],frame[BoundedWsTx::MAX_FRAME];memset(payload,0x41,sizeof(payload));
 for(size_t n:{size_t(1),size_t(125),size_t(126),size_t(1698),sizeof(payload)}){size_t total=BoundedWsTx::encode(frame,sizeof(frame),payload,n);size_t h=n<=125?2:4;assert(total==n+h&&frame[0]==0x81&&frame[1]==(n<=125?n:126));if(h==4)assert((size_t(frame[2])<<8|frame[3])==n);assert(!memcmp(frame+h,payload,n));}
 assert(!BoundedWsTx::encode(frame,4,payload,4)&&!BoundedWsTx::encode(frame,sizeof(frame),payload,0)&&!BoundedWsTx::encode(frame,sizeof(frame),payload,5121));
 using namespace BoundedWsTx;assert(outcome(10,10,false)==SENT&&outcome(-1,10,true)==RETRY_LATER&&outcome(-1,10,false)==CLOSE&&outcome(5,10,false)==CLOSE&&outcome(0,10,true)==CLOSE);
 std::cout<<"PASS V195: MEDIUM factory, non-destructive legacy migration, custom NVS preserved, session timings, atomic HTTP metrics, bounded WebSocket TX frame and failure policy.\n";
}
