#pragma once
#include <Fuzzy.h>
#include <math.h>
#include <new>
#include <stdint.h>
#include <stdio.h>
// Diagnostico independiente, inicializado solo al solicitarlo en reposo.
// Mismas reglas y conjuntos de astra/v110 MamdaniV2.h. Nunca usa su instancia.
namespace FuzzyObserver {
inline bool valid(uint32_t mm,uint32_t a){return mm<=4000&&(a==8||a==10||a==12);}
inline float normalized(float mm,uint8_t a){float x=mm/a;return x<0?0:x>100?100:x;}
inline float trap(float x,float a,float b,float c,float d){if(x<a||x>d)return 0;if(x>=b&&x<=c)return 1;if(x<b)return (x-a)/(b-a);return (d-x)/(d-c);}
inline void memberships(float x,float (&mu)[3]){mu[0]=trap(x,0,0,20,40);mu[1]=trap(x,25,45,45,70);mu[2]=trap(x,55,80,100,100);}
inline Fuzzy*& engineRef(){static Fuzzy* e=nullptr;return e;}
inline bool& initializedRef(){static bool v=false;return v;}
inline bool begin(){
 auto& engine=engineRef(); auto& initialized=initializedRef();
 static bool attempted=false; if(attempted)return initialized; attempted=true;
 engine=new(std::nothrow) Fuzzy(); if(!engine)return false;
 auto in=new(std::nothrow) FuzzyInput(1);auto out=new(std::nothrow) FuzzyOutput(1);
 if(!in||!out)return false;
 FuzzySet* inputs[]={new(std::nothrow) FuzzySet(0,0,20,40),new(std::nothrow) FuzzySet(25,45,45,70),new(std::nothrow) FuzzySet(55,80,100,100)};
 FuzzySet* outputs[]={new(std::nothrow) FuzzySet(8.055624f,11.121749f,11.121749f,14.187874f),new(std::nothrow) FuzzySet(11.121749f,14.187874f,14.187874f,17.253999f),new(std::nothrow) FuzzySet(14.187874f,17.253999f,17.253999f,20.320124f)};
 for(int i=0;i<3;i++){if(!inputs[i]||!outputs[i])return false;in->addFuzzySet(inputs[i]);out->addFuzzySet(outputs[i]);}
 if(!engine->addFuzzyInput(in)||!engine->addFuzzyOutput(out))return false;
 for(int i=0;i<3;i++){
  auto a=new(std::nothrow) FuzzyRuleAntecedent();auto c=new(std::nothrow) FuzzyRuleConsequent();
  if(!a||!c||!a->joinSingle(inputs[i])||!c->addOutput(outputs[i]))return false;
  auto r=new(std::nothrow) FuzzyRule(i+1,a,c);if(!r||!engine->addFuzzyRule(r))return false;
 }
 initialized=true;return true;
}
inline float evaluate(float physicalMm,uint8_t alpha10){
 auto& engine=engineRef(); auto& initialized=initializedRef();
 if(!initialized||(alpha10!=8&&alpha10!=10&&alpha10!=12))return NAN;
 float cm=physicalMm/alpha10;if(cm<0)cm=0;if(cm>100)cm=100;
 if(!engine->setInput(1,cm)||!engine->fuzzify())return NAN;
 return engine->defuzzify(1);
}
inline int format(char* out,size_t cap,uint32_t mm,uint8_t a,unsigned model,float y,unsigned long us){
 const float x=normalized(mm,a);float mu[3];memberships(x,mu);
 return snprintf(out,cap,"{\"model\":\"MamdaniV2-eFLL-diagnostic\",\"engine\":%u,\"mm\":%lu,\"alpha10\":%u,\"cm_normalizado\":%.6f,\"mu_cerca\":%.6f,\"mu_media\":%.6f,\"mu_lejos\":%.6f,\"efll_cm_s\":%.8f,\"latencia_us\":%lu,\"actuacion\":false}",model,(unsigned long)mm,(unsigned)a,(double)x,(double)mu[0],(double)mu[1],(double)mu[2],(double)y,us);
}
}
