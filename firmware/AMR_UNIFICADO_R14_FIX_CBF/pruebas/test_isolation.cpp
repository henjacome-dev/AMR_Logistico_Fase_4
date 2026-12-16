#include <Arduino.h>
#include <Preferences.h>
#include <driver/ledc.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <atomic>
#include <new>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <math.h>
#include <initializer_list>
#include <Fuzzy.h>
#include <cassert>
#include <iostream>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;float testCentroid=17.254f;
namespace V1 {
#include "../firmware/AMR_Unificado/src/v1/MotorBench.h"
#include "../firmware/AMR_Unificado/src/v1/ProfileStore.h"
}
namespace RC1 {
#include "../firmware/AMR_Unificado/src/v110/MotorBench.h"
#include "../firmware/AMR_Unificado/src/v110/ProfileStore.h"
}
namespace Astra {
#include "../firmware/AMR_Unificado/src/astra/MotorBench.h"
#include "../firmware/AMR_Unificado/src/astra/ProfileStore.h"
}
int main(){
 // Admission test of all 9 combinations using actual firmware helper.
 Astra::MissionRoute::Plan plan;plan.hybrid=true;plan.irOnly=true;plan.reverseAllowed=true;plan.recoveryCenterMs=500;plan.fuzzyStopMm=120;plan.settings.adtMode=1;
 for(uint8_t slot=1;slot<=3;++slot)for(uint8_t a:{8,10,12}){plan.fuzzyAlpha10=a;assert(Astra::MissionRoute::factorialAllowed(plan,slot));}
 plan.fuzzyAlpha10=9;assert(!Astra::MissionRoute::factorialAllowed(plan,1));plan.fuzzyAlpha10=12;assert(!Astra::MissionRoute::factorialAllowed(plan,0));plan.fuzzyStopMm=200;assert(!Astra::MissionRoute::factorialAllowed(plan,1));plan.fuzzyStopMm=120;plan.reverseAllowed=false;assert(!Astra::MissionRoute::factorialAllowed(plan,1));
 std::cout<<"PASS factorial admission 9/9 and invalid parameters\n";
 assert(!V1::MotorBench::navTrace&&!RC1::MotorBench::navTrace&&!Astra::MotorBench::navTrace);
 assert(!V1::MotorBench::routeEvents&&!RC1::MotorBench::routeEvents&&!Astra::MotorBench::routeEvents);
 assert(!V1::MotorBench::calibrationLog&&!RC1::MotorBench::calibrationLog&&!Astra::MotorBench::calibrationLog);
 // R11: invalid/missing echo uses LOW, without fabricating a distance.
 RC1::MotorBench::route.enabled=true;RC1::MotorBench::route.plan.fuzzyAlpha10=12;RC1::MotorBench::route.fuzzy.profile=3;
 RC1::MotorBench::lastLine.frontFresh=false;
 assert(RC1::MotorBench::fuzzySpeed());assert(RC1::MotorBench::route.fuzzy.profile==1);assert(RC1::MotorBench::route.fuzzy.filteredMm==0);
 Astra::MotorBench::route.enabled=true;Astra::MotorBench::route.plan.fuzzyAlpha10=12;Astra::MotorBench::route.fuzzy.profile=3;
 Astra::MotorBench::lastLine.frontFresh=false;
 assert(Astra::MotorBench::fuzzySpeed());assert(Astra::MotorBench::route.fuzzy.profile==1);assert(Astra::MotorBench::route.fuzzy.filteredMm==0);
 RC1::MotorBench::route.enabled=false;Astra::MotorBench::route.enabled=false;
 V1::ProfileStore::load();RC1::ProfileStore::load();Astra::ProfileStore::load();
 auto a=V1::NavProfile::factory(2);auto b=RC1::NavProfile::factory(2);auto c=Astra::NavProfile::factory(2);
 a.follow2I=36;b.follow2I=37;c.follow2I=38;
 assert(!V1::ProfileStore::apply(2,a,true));assert(!RC1::ProfileStore::apply(2,b,true));assert(!Astra::ProfileStore::apply(2,c,true));
 V1::ProfileStore::load();RC1::ProfileStore::load();Astra::ProfileStore::load();
 assert(V1::ProfileStore::slots[2].config.follow2I==36);assert(RC1::ProfileStore::slots[2].config.follow2I==37);assert(Astra::ProfileStore::slots[2].config.follow2I==38);
 assert(!V1::MotorBench::active.load()&&!RC1::MotorBench::active.load()&&!Astra::MotorBench::active.load());
 assert(V1::MotorBench::init());assert(!RC1::MotorBench::initialized&&!Astra::MotorBench::initialized);
 assert(V1::MotorBench::navTrace&&V1::MotorBench::routeEvents&&V1::MotorBench::calibrationLog);
 assert(!RC1::MotorBench::navTrace&&!RC1::MotorBench::routeEvents&&!RC1::MotorBench::calibrationLog);
 assert(!Astra::MotorBench::navTrace&&!Astra::MotorBench::routeEvents&&!Astra::MotorBench::calibrationLog);
 auto* previous=V1::MotorBench::routeEvents;assert(V1::MotorBench::reserveBuffers());assert(previous==V1::MotorBench::routeEvents);
 previous[V1::MissionRoute::EVENT_CAP-1].ms=123;assert(previous[V1::MissionRoute::EVENT_CAP-1].ms==123);
 std::cout<<"PASS lazy buffers, inactive models unallocated, original capacities and idempotence\n";
 V1::MotorBench::earlySafe();assert(pins[23]==LOW);
 std::cout<<"PASS three real controller headers compiled together, independent NVS, only V1 initialized\n";
}
