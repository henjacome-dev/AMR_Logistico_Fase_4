#pragma once
#include "MLP_Model.h"
#include <stdio.h>
namespace MLPObserver {
// Observacion independiente: no toca sensores, actuadores ni estado de navegacion.
struct Sample { uint16_t r,g,b,c; uint32_t count,age_ms; bool valid; int mode,applied; bool requested; };
struct Observation { MLP::Result result; const char* status; };
inline Observation evaluate(const Sample& s){
  Observation o={{-1,{0,0,0,0}},"no_data"};
  if(!s.count || !s.valid) return o;
  if(s.age_ms>180){o.status="stale";return o;}
  if(s.mode!=1 || s.applied!=1 || !s.requested){o.status="wrong_mode";return o;}
  if(!MLP::valid(s.r,s.g,s.b,s.c)){o.status="out_of_range";return o;}
  o.result=MLP::infer(s.r,s.g,s.b,s.c);o.status="predicted";return o;
}
inline const char* color(int cls){static const char* const colors[]={"azul","amarillo","verde","rojo"};return cls>=0&&cls<4?colors[cls]:"desconocido";}
inline int format(char* out,size_t capacity,const Sample& s,const Observation& o,unsigned model,unsigned long us,unsigned long heapBefore,unsigned long heapAfter,unsigned long minHeap,unsigned long sketch){
  const bool ok=o.result.cls>=0;
  char probabilities[96];
  if(ok)snprintf(probabilities,sizeof(probabilities),"[%.8f,%.8f,%.8f,%.8f]",o.result.prob[0],o.result.prob[1],o.result.prob[2],o.result.prob[3]);
  else snprintf(probabilities,sizeof(probabilities),"null");
  return snprintf(out,capacity,"{\"model\":\"MLP-3-8-4\",\"engine\":%u,\"status\":\"%s\",\"valid\":%s,\"station\":\"%s\",\"color\":\"%s\",\"probabilities\":%s,\"r\":%u,\"g\":%u,\"b\":%u,\"c\":%u,\"samples\":%lu,\"age_ms\":%lu,\"sample_mode\":%d,\"inference_us\":%lu,\"parameter_bytes\":%u,\"scaler_bytes\":%u,\"heap_before_bytes\":%lu,\"heap_after_bytes\":%lu,\"min_heap_bytes\":%lu,\"sketch_bytes\":%lu}",model,o.status,ok?"true":"false",MLP::label(o.result.cls),color(o.result.cls),probabilities,(unsigned)s.r,(unsigned)s.g,(unsigned)s.b,(unsigned)s.c,(unsigned long)s.count,(unsigned long)s.age_ms,s.mode,us,MLP::PARAM_BYTES,MLP::SCALER_BYTES,heapBefore,heapAfter,minHeap,sketch);
}
}
