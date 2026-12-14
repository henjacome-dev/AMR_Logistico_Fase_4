#define main previous_v190_main
#include "TEST_V190_CPP.cpp"
#undef main
int main(){assert(init());using namespace StopDiagnostics;
 static_assert(EXTERNAL==0, "Arduino macro must remain defined");
 static_assert(ORIGIN_EXTERNAL_STOP==8, "STOP wire code must remain unchanged");
 assert(decode(0,0,0,0,0,WS).origin==ORIGIN_EXTERNAL_STOP);
 assert(decode(99,0,0,0,0,HTTP).origin==ORIGIN_EXTERNAL_STOP);
 assert(std::string(originLabel(ORIGIN_EXTERNAL_STOP))=="external_stop");
 const Origin origins[]={BUTTON,HIDDEN,PAGEHIDE,StopDiagnostics::ACK_TIMEOUT,StopDiagnostics::STATUS_TIMEOUT,START_TIMEOUT,START_REJECTED,ORIGIN_EXTERNAL_STOP};
 const Result results[]={MANUAL,UI_HIDDEN,UI_PAGEHIDE,MotorBench::ACK_TIMEOUT,MotorBench::STATUS_TIMEOUT,UI_START_TIMEOUT,UI_START_REJECTED,EXTERNAL_STOP};
 for(unsigned i=0;i<8;++i){toTurn(2,3);const auto id=st.id;auto x=decode(origins[i],725,7,400,310,WS);
  assert(stopFromUI(id,x)&&st.result==results[i]&&!pins[STBY]);assert(route.failure.captured&&route.failure.stop.origin==origins[i]&&route.failure.stop.ackAge==725&&route.failure.stop.pending==7&&route.failure.stop.statusAge==400&&route.failure.stop.rtt==310);
  assert(!stopFromUI(id,decode(HIDDEN,0,0,0,0,HTTP)));assert(route.failure.stop.origin==origins[i]);}
 toTurn(2,3);assert(!stopFromUI(st.id+1,decode(HIDDEN,10,1,20,30,WS))&&active.load());assert(stopFromUI(st.id+1,decode(BUTTON,10,1,20,30,WS))&&!pins[STBY]);
 toTurn(2,3);clockUs=lastLeaseUs+499000;assert(heartbeat(st.id));clockUs=lastLeaseUs+500000;assert(!heartbeat(st.id)&&st.result==LEASE_LOST&&!pins[STBY]);assert(route.failure.stop.origin==StopDiagnostics::NONE);
 std::cout<<"PASS V192: all stop origins, first cause preserved, stale scoped STOP rejected, emergency button global, unchanged 500ms watchdog.\n";
}
