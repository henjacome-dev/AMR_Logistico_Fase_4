// Unidad privada astra / MamdaniV2.h
#pragma once
// dependencia global: Fuzzy.h
// dependencia global: math.h
// dependencia global: new
#include "ObstacleV2.h"
namespace MamdaniV2 {
// Build once, before STBY is enabled. Only motor guard evaluates this instance.
static Fuzzy* engine=nullptr;
static bool initialized=false;
inline bool begin(){
 if(engine)return initialized;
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
 if(!initialized||(alpha10!=8&&alpha10!=10&&alpha10!=12))return NAN;
 float cm=physicalMm/alpha10;if(cm<0)cm=0;if(cm>100)cm=100;
 if(!engine->setInput(1,cm)||!engine->fuzzify())return NAN;
 return engine->defuzzify(1);
}
}
