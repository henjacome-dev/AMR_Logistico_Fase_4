#pragma once
// Pruebas de escritorio. NO instalar en Arduino. Sustituye solo eFLL.
extern float testCentroid;
struct FuzzySet{ FuzzySet(float,float,float,float){} };
struct FuzzyInput{ FuzzyInput(int){} void addFuzzySet(FuzzySet*){} };
using FuzzyOutput=FuzzyInput;
struct FuzzyRuleAntecedent{ bool joinSingle(FuzzySet*){return true;} };
struct FuzzyRuleConsequent{ bool addOutput(FuzzySet*){return true;} };
struct FuzzyRule{ FuzzyRule(int,FuzzyRuleAntecedent*,FuzzyRuleConsequent*){} };
struct Fuzzy {
 bool addFuzzyInput(FuzzyInput*){return true;} bool addFuzzyOutput(FuzzyOutput*){return true;}
 bool addFuzzyRule(FuzzyRule*){return true;} bool setInput(int,float){return true;}
 bool fuzzify(){return true;} float defuzzify(int){return testCentroid;}
};
