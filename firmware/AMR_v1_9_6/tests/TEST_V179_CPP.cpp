#include "MotorBench.h"
#include "ProfileStore.h"
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using namespace MotorBench;
static uint32_t seq=0;static LineFollower::Sample sample{};
static LineFollower::Sample readSample(){return sample;}
static uint16_t pwmCounts(unsigned p){return (p*1023+50)/100;}
static void feed(uint8_t bits,uint32_t ms,bool hb=true,bool fresh=true){sample.bits=bits;for(uint32_t t=0;t<ms;t+=10){clockUs+=10000;if(fresh)sample.irSeq=++seq;if(hb&&t%100==0)heartbeat(1);checkLocked(clockUs);}}
static bool go(const NavProfile::Config& p,uint8_t slot=0,bool atNode=true,uint8_t goal=2){stop(MANUAL);sample={uint8_t(atNode?7:2),true,true,500,++seq,true,true,500,500};auto a=pwmCounts(atNode?p.launchD:p.follow2D),b=pwmCounts(atNode?p.launchI:p.follow2I);return startLoc(1,a,b,true,false,true,51,20,true,200,p.duration,false,readSample,NavProfile::base(slot),goal,atNode,false,NavProfile::experimental(slot),&p,slot,7);}
int main(){assert(init());ProfileStore::load();
 for(unsigned i=0;i<5;i++){auto p=NavProfile::factory(i);assert(!NavProfile::validate(p));assert(NavProfile::validStored(ProfileStore::slots[i]));assert(p.entry101==120&&p.exit101==120);assert(p.follow2I==(i==0?25:i==1?30:i==2?35:i==3?40:40));assert(p.follow2D==p.follow2I);if(i<4){assert(p.confirmSamples==2&&p.period==10&&p.duration==0);for(uint8_t bits:{1,2,3,4,6}){auto c=NavProfile::command(p,bits,0),a=LineFollower::patternCommand(bits,25);assert(c.left==a.left+p.follow2I-25&&c.right==a.right+p.follow2D-25);}}}
 auto p=NavProfile::factory(0);assert(p.speedMmS==90&&p.segment==5000);p.follow2I=31;p.follow2D=28;p.duration=0;p.entry101=200;p.exit101=190;p.nodeI=33;p.nodeD=29;p.cross2I=30;p.cross2D=26;p.confirmSamples=3;p.confirmMs=30;
 assert(!NavProfile::validate(p));assert(!ProfileStore::apply(0,p,true));auto saved=ProfileStore::slots[0];assert(saved.revision==2);ProfileStore::load();assert(ProfileStore::slots[0].config.follow2I==31&&ProfileStore::slots[0].revision==2);
 auto temp=p;temp.follow2I=33;assert(!ProfileStore::apply(0,temp,false));assert(ProfileStore::temporary[0]);ProfileStore::load();assert(ProfileStore::slots[0].config.follow2I==31);assert(!ProfileStore::temporary[0]);
 Preferences::failWrite=true;assert(ProfileStore::apply(0,temp,true));assert(ProfileStore::slots[0].config.follow2I==31);Preferences::failWrite=false;
 auto invalid=p;invalid.follow2I=61;assert(NavProfile::validate(invalid));invalid=p;invalid.frontMm=199;assert(NavProfile::validate(invalid));invalid=p;invalid.segmentMax=1000;assert(NavProfile::validate(invalid));invalid=p;invalid.duration=1;assert(NavProfile::validate(invalid));invalid=p;invalid.entry101=301;assert(NavProfile::validate(invalid));invalid=p;invalid.irAge=101;assert(NavProfile::validate(invalid));invalid=p;invalid.minI=40;assert(NavProfile::validate(invalid));
 // Corruption fails closed to factory and only affects one slot.
 Preferences::data["navprofiles180:p0"][5]^=1;ProfileStore::load();assert(ProfileStore::slots[0].config.follow2I==25);assert(NavProfile::validStored(ProfileStore::slots[0]));
 // Independent PWM, immutable copy and unlimited deadline with watchdog.
 assert(go(p));p.follow2I=45;feed(7,250);feed(2,250);assert(!nodes.exiting);feed(2,100);assert(st.targetB==pwmCounts(31)&&st.targetA==pwmCounts(28));assert(missionConfig.follow2I==31);feed(2,4200);assert(st.result==RUNNING);feed(5,140);assert(nodes.entryPending&&nodes.count==0&&pins[STBY]);feed(7,20);assert(nodes.count==0);feed(7,20);assert(nodes.count==1);assert(st.targetA==pwmCounts(29)&&st.targetB==pwmCounts(33));feed(5,140);assert(nodes.count==1&&pins[STBY]);feed(2,180);assert(!nodes.exiting);feed(2,200);feed(7,40);assert(nodes.count==2&&st.result==LINE_JUNCTION&&!pins[STBY]);Calibration r;assert(calibrationGet(0,r));assert(r.config.follow2I==31&&r.config.duration==0&&r.revision==7&&r.count==2&&r.maxEntry>=120&&r.maxExit>=120);
 p.follow2I=31;assert(go(p));feed(7,200);feed(2,300);clockUs+=500000;checkLocked(clockUs);assert(st.result==LEASE_LOST&&!pins[STBY]);
 assert(go(p));feed(7,200);feed(2,14900);assert(st.result==LINE_SEGMENT_TIMEOUT&&!pins[STBY]);
 p.duration=1000;assert(go(p));feed(7,200);feed(2,1000);assert(st.result==COMPLETE&&!pins[STBY]);
 p.duration=0;p.frontMm=400;assert(go(p));sample.frontMm=350;feed(7,30);assert(st.result==LINE_OBSTACLE&&!pins[STBY]);p.frontMm=200;p.irAge=30;assert(go(p));sample.irAgeMs=31;feed(7,30);assert(st.result==LINE_STALE&&!pins[STBY]);
 // Custom factory variants actual MotorBench path: count 3 nodes, no origin count, PWM and modes.
 for(uint8_t slot=0;slot<5;++slot){p=NavProfile::factory(slot);p.duration=0;assert(go(p,slot,true,3));feed(7,200);feed(2,300);assert(!nodes.exiting&&nodes.count==0);for(uint8_t i=1;i<=3;++i){feed(7,100);assert(nodes.count==i);if(i<3)feed(2,300);}assert(st.result==LINE_JUNCTION&&!pins[STBY]);}
 assert(calibrationGet(7,r)&&!calibrationGet(8,r));std::cout<<"PASS V179 5 factories, NVS mock save/reboot/temp/failure/corruption, independent PWM, immutable config, custom entry/exit, confirmation, unlimited goal/watchdog/segment timeout, strict safety, bounded logs. Config bytes="<<sizeof(NavProfile::Config)<<", record bytes="<<sizeof(Calibration)<<".\n";
}
