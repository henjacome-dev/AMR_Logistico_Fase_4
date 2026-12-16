/* AMR R14 - cuatro modos, tres motores aislados. ESP32 clasico. */
#include <Arduino.h>
#include "src/UnifiedSelect.h"
static uint8_t selectedModel=0;
void setup(){
  // Antes de consultar NVS, deshabilitar fisicamente ambos motores.
  pinMode(23,OUTPUT);digitalWrite(23,LOW);
  const uint8_t pins[]={25,16,17,26,4,22};for(auto p:pins){pinMode(p,OUTPUT);digitalWrite(p,LOW);}
  selectedModel=AMRUnified::loadModel();
  switch(selectedModel){case 1:Engine_v110::setup();break;case 3: case 2:Engine_astra::setup();break;default:Engine_v1::setup();break;}
}
void loop(){switch(selectedModel){case 1:Engine_v110::loop();break;case 3: case 2:Engine_astra::loop();break;default:Engine_v1::loop();break;}}
