#include <Arduino.h>
#include "MamdaniV2.h"
// Sin GPIO de locomoción: desconectar físicamente potencia de motores.
const uint16_t mm[]={0,200,300,350,450,600,650,800,360,1200};
const uint8_t alpha10[]={10,10,10,10,10,10,10,10,8,12};
void setup(){Serial.begin(115200); if(!MamdaniV2::begin()) Serial.println("INIT_ERROR"); else Serial.println("READY_B");}
void loop(){
 if(!Serial.available()) return;
 String cmd=Serial.readStringUntil('\n'); cmd.trim();
 if(cmd!="RUN")return;
 Serial.println("BEGIN_B");
 for(int i=0;i<10;i++){
  uint32_t t=micros();float v=MamdaniV2::evaluate(mm[i],alpha10[i]);uint32_t dt=micros()-t;
  Serial.printf("%d,%u,%u,%.9f,%lu\n",i+1,(unsigned)mm[i],(unsigned)alpha10[i],(double)v,(unsigned long)dt);
 }
 Serial.println("END_B");
}
