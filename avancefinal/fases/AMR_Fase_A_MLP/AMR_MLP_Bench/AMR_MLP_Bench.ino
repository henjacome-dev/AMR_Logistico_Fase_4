#include <Arduino.h>
#include <Wire.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include "MLP_Model.h"
// RC25: STBY low first, all motor pins low. No motor or network commands.
constexpr uint8_t TCS=0x29, SDA_PIN=18,SCL_PIN=19;
bool ready=false; char cmd[100]; unsigned pos=0; bool overflow=false;
void disableMotors(){digitalWrite(23,LOW);pinMode(23,OUTPUT);digitalWrite(23,LOW);const int pins[]={25,16,17,26,4,22};for(int p:pins){digitalWrite(p,LOW);pinMode(p,OUTPUT);digitalWrite(p,LOW);}}
bool wr(uint8_t reg,uint8_t v){Wire.beginTransmission(TCS);Wire.write(0x80|reg);Wire.write(v);return Wire.endTransmission()==0;}
bool rd(uint8_t reg,uint8_t* b,uint8_t n){Wire.beginTransmission(TCS);Wire.write((n>1?0xA0:0x80)|reg);if(Wire.endTransmission(false))return false;if(Wire.requestFrom(TCS,n)!=n){while(Wire.available())Wire.read();return false;}for(int i=0;i<n;i++)b[i]=Wire.read();return true;}
bool initTCS(){uint8_t id=0,v=0,w=0,a=0,g=0,c=0;if(!rd(0x12,&id,1)||(id!=0x44&&id!=0x4D))return false;if(!wr(0,0)||!wr(1,0xEB)||!wr(0x0F,1)||!wr(0x0D,0)||!wr(3,0xFE)||!wr(0,1))return false;delay(3);if(!wr(0,0x0B))return false;return rd(0,&v,1)&&((v&0x0B)==0x0B)&&rd(3,&w,1)&&w==0xFE&&rd(1,&a,1)&&a==0xEB&&rd(0x0F,&g,1)&&(g&3)==1&&rd(0x0D,&c,1)&&!(c&2);}
uint16_t le(const uint8_t* p){return uint16_t(p[0])|(uint16_t(p[1])<<8);}
void predict(const char* type,uint16_t R,uint16_t G,uint16_t B,uint16_t C){int64_t t=esp_timer_get_time();auto r=MLP::infer(R,G,B,C);int64_t us=esp_timer_get_time()-t;Serial.printf("%s,%u,%u,%u,%u,%s,%.9g,%.9g,%.9g,%.9g,%lld\n",type,R,G,B,C,MLP::label(r.cls),r.prob[0],r.prob[1],r.prob[2],r.prob[3],(long long)us);}
void capture(int n){if(!ready){Serial.println("ERR,TCS_NOT_READY");return;}for(int i=0;i<n;i++){delay(60);uint8_t b[9];if(!rd(0x13,b,9)||!(b[0]&1)){Serial.println("S,0,0,0,0,INVALID,0,0,0,0,0");continue;}predict("S",le(b+3),le(b+5),le(b+7),le(b+1));}Serial.println("DONE");}
volatile float sink=0; static uint32_t times[1000];
void bench(){for(int i=0;i<100;i++){auto r=MLP::infer(26+i%3,35,45,88);sink+=r.prob[i%4];}uint32_t before=ESP.getFreeHeap(), lowBefore=ESP.getMinFreeHeap();uint64_t total=0;for(int i=0;i<1000;i++){int64_t t=esp_timer_get_time();auto r=MLP::infer(26+i%3,35,45,88);sink+=r.prob[i%4];times[i]=uint32_t(esp_timer_get_time()-t);total+=times[i];}uint32_t after=ESP.getFreeHeap(),lowAfter=ESP.getMinFreeHeap();for(int i=1;i<1000;i++){uint32_t x=times[i];int j=i-1;while(j>=0&&times[j]>x){times[j+1]=times[j];--j;}times[j+1]=x;}Serial.printf("BENCH,1000,%.3f,%.3f,%lu,%lu,%lu,%lu,%lu,%u,%u,%lu\n",total/1000.0,(times[499]+times[500])/2.0,(unsigned long)times[949],(unsigned long)before,(unsigned long)after,(unsigned long)lowBefore,(unsigned long)lowAfter,MLP::PARAM_BYTES,MLP::SCALER_BYTES,(unsigned long)ESP.getSketchSize());}
void handle(){unsigned r,g,b,c;int n;char extra;if(!strcmp(cmd,"INFO")){Serial.printf("INFO,%s,%u,%u,%lu\n",ready?"READY":"TCS_ERROR",MLP::PARAM_BYTES,MLP::SCALER_BYTES,(unsigned long)ESP.getFreeHeap());}else if(!strcmp(cmd,"BENCH"))bench();else if(!strcmp(cmd,"INIT")){ready=initTCS();Serial.println(ready?"READY":"ERR,TCS_INIT");}else if(sscanf(cmd,"P %u %u %u %u %c",&r,&g,&b,&c,&extra)==4&&r<=65535&&g<=65535&&b<=65535&&c<=65535)predict("P",r,g,b,c);else if(sscanf(cmd,"CAP %d %c",&n,&extra)==1&&n>=1&&n<=500)capture(n);else Serial.println("ERR,COMMAND");}
void setup(){disableMotors();Serial.begin(115200);Wire.begin(SDA_PIN,SCL_PIN,100000);Wire.setTimeOut(25);ready=initTCS();Serial.println(ready?"READY":"ERR,TCS_INIT");}
void loop(){while(Serial.available()){char ch=Serial.read();if(ch=='\r')continue;if(ch=='\n'){if(!overflow&&pos){cmd[pos]=0;handle();}pos=0;overflow=false;}else if(pos<sizeof(cmd)-1&&!overflow)cmd[pos++]=ch;else overflow=true;}delay(1);}
