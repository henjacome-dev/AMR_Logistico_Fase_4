#pragma once
#include <Arduino.h>
namespace AMRUnified {
constexpr uint8_t ModelCount=4;
inline uint8_t sanitize(uint8_t model){return model<ModelCount?model:0;}
uint8_t loadModel();
uint8_t activeModel();
constexpr uint8_t FactorialModel=3;
bool persistModel(uint8_t model);
}
namespace Engine_v1 {void setup();void loop();}
namespace Engine_v110 {void setup();void loop();}
namespace Engine_astra {void setup();void loop();}
