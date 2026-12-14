#pragma once
#include <cstdint>
#include <cstddef>
extern int pins[64]; extern uint32_t duty[8]; extern bool fail; extern int64_t clockUs;
#define EXTERNAL 0 // Arduino ESP32 3.3.11 compatibility regression
#define HIGH 1
#define LOW 0
#define OUTPUT 1
inline void pinMode(int,int){}
inline void digitalWrite(int p,int v){pins[p]=v;}
