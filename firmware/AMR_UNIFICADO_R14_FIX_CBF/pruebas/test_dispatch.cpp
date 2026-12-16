#include <Arduino.h>
#include <Preferences.h>
#include <cassert>
#include <iostream>
#include "../firmware/AMR_Unificado/AMR_Unificado.ino"
int pins[64]{};uint32_t duty[8]{};bool fail=false;int64_t clockUs=0;
int setups[3]{},loops[3]{};
namespace Engine_v1{void setup(){assert(pins[23]==LOW);++setups[0];}void loop(){++loops[0];}}
namespace Engine_v110{void setup(){assert(pins[23]==LOW);++setups[1];}void loop(){++loops[1];}}
namespace Engine_astra{void setup(){assert(pins[23]==LOW);++setups[2];}void loop(){++loops[2];}}
int main(){assert(AMRUnified::loadModel()==0);assert(!AMRUnified::persistModel(4));
for(uint8_t m=0;m<4;++m){assert(AMRUnified::persistModel(m));assert(AMRUnified::loadModel()==m);assert(AMRUnified::activeModel()==m);pins[23]=HIGH;::setup();::loop();for(int j=0;j<3;++j){assert(setups[j]==(j<=m?(j==2&&m==3?2:1):0));assert(loops[j]==(j<=m?(j==2&&m==3?2:1):0));}}
Preferences::failWrite=true;assert(!AMRUnified::persistModel(1));assert(AMRUnified::loadModel()==3);Preferences::failWrite=false;
Preferences::failBegin=true;assert(AMRUnified::loadModel()==0);assert(!AMRUnified::persistModel(1));Preferences::failBegin=false;
Preferences n;n.begin("amr10select",false);n.putUChar("model",255);n.end();assert(AMRUnified::loadModel()==0);
std::cout<<"PASS selector: default, 4 modes, 3 engines, one setup/loop each, STBY low, invalid NVS and failed writes\n";}
