// Unidad privada astra / StopDiagnostics.h
#pragma once
// dependencia global: stdint.h
namespace StopDiagnostics {
enum Origin:uint8_t { NONE, BUTTON, HIDDEN, PAGEHIDE, ACK_TIMEOUT, STATUS_TIMEOUT, START_TIMEOUT, START_REJECTED, ORIGIN_EXTERNAL_STOP };
enum Transport:uint8_t { LOCAL, WS, HTTP };
constexpr uint32_t UNKNOWN=UINT32_MAX;
struct Info { Origin origin=NONE; Transport transport=LOCAL; uint32_t ackAge=UNKNOWN,pending=UNKNOWN,statusAge=UNKNOWN,rtt=UNKNOWN; };
inline const char* originLabel(Origin o){static const char* const v[]={"none","button","ui_hidden","ui_pagehide","ack_timeout","status_timeout","start_timeout","start_rejected","external_stop"};return unsigned(o)<=ORIGIN_EXTERNAL_STOP?v[o]:"external_stop";}
inline const char* transportLabel(Transport t){return t==WS?"ws":t==HTTP?"http":"local";}
inline Info decode(uint32_t origin,uint32_t ack,uint32_t pending,uint32_t status,uint32_t rtt,Transport t){Info x;x.transport=t;x.origin=origin>=BUTTON&&origin<=START_REJECTED?Origin(origin):ORIGIN_EXTERNAL_STOP;x.ackAge=ack;x.pending=pending;x.statusAge=status;x.rtt=rtt;return x;}
}
