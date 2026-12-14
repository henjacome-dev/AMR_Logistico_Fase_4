#pragma once
// Include after the original AMR State, Range, snapshot() and otaBusy declarations.
// Read-only telemetry. Never call motor functions or modify WiFi.mode().
#include <micro_ros_arduino.h>
#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rmw_microros/rmw_microros.h>
#include <sensor_msgs/msg/range.h>
#include <WiFiUdp.h>
#include <math.h>

namespace MicroROS_AP {
static const IPAddress AGENT_IP(192,168,4,2); // Windows Wi-Fi; change if DHCP changes
static constexpr uint16_t AGENT_PORT=8888, LOCAL_PORT=8890;
static const char* const TOPICS[3]={"/rango_frontal","/rango_izq","/rango_der"};
static char FRAME[3][20]={"ultrasonico_frontal","ultrasonico_izq","ultrasonico_der"};
static WiFiUDP udp;
static bool openUdp(struct uxrCustomTransport*) {
  udp.stop();
  return udp.begin(LOCAL_PORT)==1;
}
static bool closeUdp(struct uxrCustomTransport*) { udp.stop(); return true; }
static size_t writeUdp(struct uxrCustomTransport*,const uint8_t* buf,size_t len,uint8_t* err) {
  if(err) *err=0;
  if(!udp.beginPacket(AGENT_IP,AGENT_PORT)) { if(err) *err=1; return 0; }
  size_t n=udp.write(buf,len);
  bool sent=udp.endPacket()==1;
  if(n!=len || !sent){if(err) *err=1;return 0;}
  return n;
}
static size_t readUdp(struct uxrCustomTransport*,uint8_t* buf,size_t len,int timeout,uint8_t* err) {
  if(err) *err=0;
  const uint32_t startMs=millis();
  const uint32_t limit=timeout>0?static_cast<uint32_t>(timeout):0;
  do {
    const int n=udp.parsePacket();
    if(n>0) {
      if(udp.remoteIP()==AGENT_IP && udp.remotePort()==AGENT_PORT && static_cast<size_t>(n)<=len){
        const int got=udp.read(buf,static_cast<size_t>(n));
        if(got==n) return static_cast<size_t>(got);
        if(err) *err=1;
        return 0;
      }
      // Discard foreign or oversized datagram in its entirety.
      uint8_t discard[64];
      while(udp.available()>0){if(udp.read(discard,sizeof(discard))<=0)break;}
    }
    if(static_cast<uint32_t>(millis()-startMs)>=limit) break;
    vTaskDelay(1);
  } while(true);
  return 0; // timeout, not a fabricated message
}

static rclc_support_t support{};
static rcl_node_t node{};
static rcl_publisher_t pub[3]{};
static rcl_allocator_t allocator;
static bool haveSupport=false,haveNode=false;
static uint8_t havePubs=0;
static uint32_t lastCount[3]{};
static sensor_msgs__msg__Range msg[3]{};
static void releaseEntities(){
  if(haveSupport){
    rmw_context_t* ctx=rcl_context_get_rmw_context(&support.context);
    if(ctx) (void)rmw_uros_set_context_entity_destroy_session_timeout(ctx,0);
  }
  while(havePubs>0){--havePubs;(void)rcl_publisher_fini(&pub[havePubs],&node);}
  if(haveNode){(void)rcl_node_fini(&node);haveNode=false;}
  if(haveSupport){(void)rclc_support_fini(&support);haveSupport=false;}
  udp.stop();
  rcl_reset_error();
}
static bool createEntities(){
  support={}; node=rcl_get_zero_initialized_node();
  for(uint8_t i=0;i<3;i++) pub[i]=rcl_get_zero_initialized_publisher();
  allocator=rcl_get_default_allocator();
  if(rclc_support_init(&support,0,nullptr,&allocator)!=RCL_RET_OK) return false;
  haveSupport=true;
  if(rclc_node_init_default(&node,"amr_001","",&support)!=RCL_RET_OK)return false;
  haveNode=true;
  for(uint8_t i=0;i<3;i++){
    if(rclc_publisher_init_default(&pub[i],&node,
         ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs,msg,Range),TOPICS[i])!=RCL_RET_OK) return false;
    ++havePubs;
    rmw_publisher_t* handle=rcl_publisher_get_rmw_handle(&pub[i]);
    if(handle) (void)rmw_uros_set_publisher_session_timeout(handle,60);
    msg[i]={};
    // Static strings: no allocator ownership, no generated __fini() call.
    msg[i].header.frame_id.data=FRAME[i];
    msg[i].header.frame_id.size=strlen(FRAME[i]);
    msg[i].header.frame_id.capacity=sizeof(FRAME[i]);
    msg[i].radiation_type=0; // ULTRASOUND per sensor_msgs/Range
    msg[i].field_of_view=0.2617994f; // nominal 15 degrees, not measured
    msg[i].min_range=0.02f; msg[i].max_range=4.0f;
    lastCount[i]=0;
  }
  (void)rmw_uros_sync_session(100);
  return true;
}
static bool publishNew(){
  const State state=snapshot();
  for(uint8_t i=0;i<3;i++){
    if(otaBusy.load())return true;
    const Range& r=state.range[i];
    if(!r.count || r.count==lastCount[i])continue;
    lastCount[i]=r.count;
    uint32_t age=millis()-r.ms;
    // A04 uses the existing median of up to five valid samples, in metres.
    // Invalid echoes are explicit NaN, never falsely reported as 0 m or clear.
    msg[i].range=(r.valid && age<=450)?r.medianMm*0.001f:NAN;
    msg[i].header.stamp.sec=0; msg[i].header.stamp.nanosec=0;
    if(rmw_uros_epoch_synchronized()){
      const int64_t ns=rmw_uros_epoch_nanos()-static_cast<int64_t>(age)*1000000LL;
      if(ns>0){msg[i].header.stamp.sec=static_cast<int32_t>(ns/1000000000LL);msg[i].header.stamp.nanosec=static_cast<uint32_t>(ns%1000000000LL);}
    }
    if(rcl_publish(&pub[i],&msg[i],nullptr)!=RCL_RET_OK) return false;
  }
  return true;
}
static void task(void*){
  if(rmw_uros_set_custom_transport(false,nullptr,openUdp,closeUdp,writeUdp,readUdp)!=RMW_RET_OK){
    Serial.println("uROS: error registrando transporte; telemetria deshabilitada");
    rosRequested.store(false);rosTaskRunning.store(false);vTaskDelete(nullptr);return;
  }
  bool connected=false;
  uint32_t lastPing=0,lastSync=0;
  while(rosRequested.load()&&!otaBusy.load()){
    if(!connected){
      if(WiFi.softAPgetStationNum()>0 && rmw_uros_ping_agent(100,1)==RMW_RET_OK){
        if(createEntities()){
          connected=true;lastPing=lastSync=millis();
          Serial.printf("uROS: conectado; 3 publicadores; heap=%lu\n",(unsigned long)ESP.getFreeHeap());
        }else{Serial.println("uROS: error creando entidades; reintento");releaseEntities();}
      }
      if(!connected){for(int i=0;i<10&&rosRequested.load()&&!otaBusy.load();++i)vTaskDelay(pdMS_TO_TICKS(100)+1);continue;}
    }
    const uint32_t now=millis();
    bool ok=publishNew();
    if(ok && now-lastPing>=1000){lastPing=now;ok=rmw_uros_ping_agent(100,1)==RMW_RET_OK;}
    if(ok && now-lastSync>=30000){lastSync=now;(void)rmw_uros_sync_session(100);}
    if(!ok){Serial.println("uROS: enlace perdido; reconectando");releaseEntities();connected=false;}
    vTaskDelay(pdMS_TO_TICKS(20)+1);
  }
  releaseEntities();
  Serial.println("uROS: tarea finalizada");
  rosTaskRunning.store(false);vTaskDelete(nullptr);
}
static void start(){
  static uint32_t retryAt=0;
  if(!rosRequested.load()||rosTaskRunning.load()||static_cast<int32_t>(millis()-retryAt)<0)return;
  rosTaskRunning.store(true);
  // Low-priority networking task on core 0. Original sensor tasks remain on core 1.
  if(xTaskCreatePinnedToCore(task,"amr_uros",12288,nullptr,1,nullptr,0)==pdPASS){
    Serial.println("uROS: tarea de telemetria iniciada");
  }else{rosTaskRunning.store(false);retryAt=millis()+5000;Serial.println("uROS: sin memoria para tarea; reintento");}
}
} // namespace MicroROS_AP
