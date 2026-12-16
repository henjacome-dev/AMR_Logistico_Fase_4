#include "GlobalDeps.h"
#include "../UnifiedSelect.h"
#include "../DashboardAssets.h"
#include "../MLP_Observer.h"
#include "../FuzzyObserver.h"
namespace Engine_astra {
static constexpr uint8_t MODEL_INDEX=2;
/* AMR v1.9.6 - SRE · Locomotion Control Edition. ESP32 clasico.
   Basado en V1.4.3. Requiere WebSockets (Markus Sattler / Links2004). Sensores, AP, OTA, panel original. Banco de motores temporizado; sin navegacion autonoma.
   ZK 5 V -> VIN compatible. No alimentar VIN y USB simultaneamente.
   ECHO 5 V: adaptar a 3.3 V. Conservar pinout y GND validados. */
// dependencia global: Arduino.h
#include "ACI_Model.h"
#include "MotorBench.h"
#include "Locomotion.h"
#include "WebAssets.h"
#include "NavWire.h"
#include "ProfileStore.h"
// dependencia global: WiFi.h
// dependencia global: WebServer.h
#include "AmrWebSocket.h"
// dependencia global: ArduinoOTA.h
// dependencia global: Wire.h
// dependencia global: esp32-hal-cpu.h
// dependencia global: esp_system.h
// dependencia global: esp_attr.h
// dependencia global: atomic
// dependencia global: stdlib.h
// dependencia global: esp_timer.h
// dependencia global: esp_heap_caps.h
// dependencia global: new
#include "RuntimeOpt.h"
#include "CsvBlocks.h"
// dependencia global: esp_pm.h
// dependencia global: esp_err.h
// dependencia global: esp_idf_version.h
#if ESP_IDF_VERSION_MAJOR >= 5
// dependencia global: esp_random.h
#endif

// Ejecutar preparar_rc25.py con el proyecto RC24 local antes de compilar.
#include "../../Credenciales.h"
static constexpr uint8_t N = 3, TCS = 0x29;
struct Range { uint16_t rawMm, medianMm, normMm, baseMm; uint32_t ms, count, failures; bool valid; EchoState::Status echo; uint16_t lastValidMm; };
struct Color { uint16_t c,r,g,b; uint32_t ms,count,failures; bool valid; uint8_t id; int8_t sampleMode; ACI::Result aci; };
struct IrAdc { uint32_t count,ms; uint64_t sum; uint16_t raw,mv,lo,hi; bool stable,saturated; };
struct State { Range range[N]; Color color; uint8_t ir; uint32_t irMs, irCount, maxGapUs; uint32_t maxIrGapUs, maxColorGapUs, maxRangeGapUs[3]; uint32_t irTransitions[3],irChangeMs[3]; IrAdc adc[3]; };

// Prototipos explicitos: evita que Arduino los genere antes de conocer los tipos.
static State snapshot();
static bool calTokenOK();
static int appendAci(char* b,size_t cap,int len,const Color& c,bool fresh);
static void wsEvent(uint8_t client,WStype_t type,uint8_t* payload,size_t length);
static void navEvent(uint8_t client,WStype_t type,uint8_t* payload,size_t length);
static NavWire::Lease navLease;
static NavWire::StartGate navGate;
static std::atomic<bool> rosRequested{false}, rosTaskRunning{false};
static char (*dashboardStorage)[5120]=nullptr; // solo loop/callback WS; no uso desde tareas
static uint32_t navLastStatus=0;
static RuntimeOpt::StartDiag startDiag;
static RuntimeOpt::Timing navEncodeTiming,loopTiming,wsLoopTiming,otaLoopTiming,routeStatusTiming;
static RuntimeOpt::AtomicTiming httpLoopTiming;
#include "HttpTimingDiag.h"
static HttpTimingDiag::Ring* httpDiagStorage=nullptr;
static RuntimeOpt::AtomicTiming appLoopHoldTiming;
// HTTP owns its WebServer/socket; application handlers and the WS/OTA loop
// serialize access to shared state. No normal HTTP handler during WS motion.
static SemaphoreHandle_t appMutex=nullptr;
static TaskHandle_t httpHandle=nullptr;
static bool httpWorkerAttempted=false;
static std::atomic<uint32_t> httpBusyRejects{0};
static uint32_t navBytes=0,navMaxBytes=0;
static bool detailedNextNav=false;
static bool navActive(){return navLease.client>=0&&MotorBench::active.load()&&MotorBench::status().id==navLease.id;}
static void rangeJson(char* b,size_t n,const Range& r,uint32_t now,uint8_t mode);

// Barrera de compilacion para no perder el acceso OTA por claves de ejemplo.
constexpr bool sameText(const char* a,const char* b){return *a==*b && (*a==0 || sameText(a+1,b+1));}
static_assert(sizeof(AP_PASSWORD)>=9 && sizeof(AP_PASSWORD)<=64 && !sameText(AP_PASSWORD,"REEMPLAZAR_WIFI"),"Copiar la clave WiFi actual (8-63 caracteres)");
static_assert(!sameText(OTA_PASSWORD,"REEMPLAZAR_OTA"),"Copiar la clave OTA actual, o cadena vacia si no tenia clave");
static const char HOST[] = "AMR-001";
static const char VERSION[] = "1.10.0-rc25-adt-precision";
// Perfiles de ensayo: 0=referencia, 1=EOE (predeterminado), 2=EOE+DFS experimental,
// 3=EOE+160 MHz fijo experimental. Seleccion web para un arranque SW.
static constexpr uint8_t DEFAULT_PROFILE = 1;
// Solo setup modifica estas variables, antes de crear tareas/ISR.
static uint8_t ENERGY_PROFILE = DEFAULT_PROFILE;
static bool EVENT_SENSORS = true;
static uint32_t CPU_MHZ = 240, I2C_HZ = 100000;
// Solicitud de un solo uso en memoria RTC no inicializada (sin escritura flash).
static constexpr uint32_t PROFILE_MAGIC = 0x454F3100UL;
RTC_NOINIT_ATTR static uint32_t rtcProfileRequest;
static uint32_t profileToken=0, profileRestartAt=0;
static int pendingProfile=-1;
static constexpr bool I2C_AUTO_FALLBACK = true;
static constexpr bool PREVENTIVE_COLD_RESTART = true; // ensayo independiente; false para A/B energetico
// Serial: 0=silencioso periodico, 1=diagnostico completo. Eventos criticos siempre.
static uint8_t serialMode = 0;
static bool dfsActive=false;
static const char* dfsStatus="no solicitado";
static esp_pm_lock_handle_t otaCpuLock=nullptr;
static bool otaCpuLocked=false;
static std::atomic<uint32_t> i2cActualHz{100000};
static std::atomic<uint32_t> fastWakes{0}, colorWakes{0}, timerFallbacks{0};
static TaskHandle_t fastHandle=nullptr, colorHandle=nullptr;
static esp_timer_handle_t fastTimer=nullptr, colorTimer=nullptr;
static constexpr uint32_t US_PERIOD = 65000, ECHO_TIMEOUT = EchoState::TIMEOUT_US;
static constexpr uint32_t IR_PERIOD = 10000, COLOR_PERIOD = 60000;
static const uint8_t TRIG[N] = {13,14,27}; // frontal, izquierdo, derecho
static const uint8_t ECHO[N] = {34,35,21};
static constexpr uint8_t IR[N] = {39,33,32}; // I/C/D fisicos, corregidos V1.6.4
static constexpr uint8_t IR_ADC_INDEX[3] = {0,1,2}; // ADC1 GPIO39, GPIO33, GPIO32
static constexpr int SDA_PIN = 18, SCL_PIN = 19;
static const IPAddress IP(192,168,4,1), MASK(255,255,255,0);
static WebServer* serverStorage=nullptr;
static AmrWebSocketServer* wsServerStorage=nullptr;
// WS: telemetria y navegacion; configuracion de mantenimiento por HTTP.
static uint32_t httpFrames=0, wsFrames=0;
static std::atomic<bool> tcsWaitRequested{true}; // WAIT por defecto: todos los CSV ACI se obtuvieron en este modo; sin flash
static std::atomic<int> tcsWaitApplied{-1}; // -1 no confirmado, 0 continuo, 1 WAIT
static constexpr uint8_t TCS_WAIT_REG=0xFE; // 2 pasos x 2.4 ms = 4.8 ms

static std::atomic<bool> otaBusy{false};
static bool networkReady=false;
// Cold Boot Fix: sin cambios en la adquisicion ni en el consumo nominal.
static constexpr uint32_t BOOT_SETTLE_MS = 2000;
static constexpr uint32_t RADIO_OFF_MS = 200;
static constexpr uint32_t AP_RETRY_MS = 1000;
static constexpr uint32_t AP_BACKOFF_MS = 5000;
static constexpr uint32_t SENSOR_SETTLE_MS = 250;
static constexpr uint8_t AP_INITIAL_ATTEMPTS = 5;
static esp_reset_reason_t bootReason = ESP_RST_UNKNOWN;
static uint32_t apAttempts=0, apReadyMs=0, nextApRetry=0;
static bool apCredentialsValid=false, sensorsStarted=false;
static bool fastTaskStarted=false, colorTaskStarted=false;
static bool wireStarted=false;
static portMUX_TYPE echoMux = portMUX_INITIALIZER_UNLOCKED;
static portMUX_TYPE dataMux = portMUX_INITIALIZER_UNLOCKED;
static volatile int8_t activeEcho = -1;
static volatile bool rose = false, complete = false;
static volatile uint32_t riseUs = 0, pulseUs = 0;
static State shared{};
// Diagnostico ADC exclusivamente ADC1, opt-in. No modificar alimentacion o muestreo IR.
static std::atomic<bool> irAdcOn{false};
static std::atomic<uint32_t> irAdcEpoch{0};
static uint32_t irAdcDeadline=0; // loop
static uint32_t irAdcSeenEpoch=0,nextIrAdc=0; // tarea rapida
// Resultados de prueba guiada en RAM; solo loop modifica estos campos.
static uint8_t irPhase=0,irHealth[3]={0,0,0},irPolarity[3]={1,1,1}; // 0 pendiente,1 OK,2 anomalia
static uint16_t irHigh[6][3]{},irPhaseCount[6]{};
static bool irGuidedRunning=false,irPolarityApplied=false;
static void irGuidedFinish();
static void serveIrControl();
static void serveIrCsv();
static uint16_t history[N][5]{};
static uint8_t histCount[N]{}, histPos[N]{};
// CBF: selector global; historial separado por sensor. No escritura flash.
static constexpr uint8_t DEFAULT_CBF=1;
static std::atomic<uint8_t> cbfMode{DEFAULT_CBF}; // shared dashboard/motor task selector
static constexpr uint32_t CBF_FACTOR[3]={980000,967642,954000};
static uint16_t normHistory[N][3]{};
static uint8_t normCount[N]{},normPos[N]{};
static uint32_t normSum[N]{};
static void resetNorm(uint8_t i){normCount[i]=0;normPos[i]=0;normSum[i]=0;}
// Coeficientes provisionales, en mm; limitar la magnitud de la correccion fuera
// del intervalo bruto observado (I:97-962, D:98-962), sin extrapolar la pendiente.
static uint16_t normalizeRange(uint8_t i,uint16_t mm){
  if(i==0) return mm; // frontal: identidad
  const int32_t lo=i==1?97:98, hi=962;
  const int32_t x=mm<lo?lo:mm>hi?hi:mm;
  const int32_t delta=i==1?52006*x-4168994:44930*x+1864101;
  const int32_t rounded=(delta>=0?delta+500000:delta-500000)/1000000;
  const int32_t v=(int32_t)mm+rounded;
  return (uint16_t)(v<0?0:v);
}
static uint16_t updateCbfBase(uint8_t i,uint16_t norm){
  const uint8_t p=normPos[i];
  if(normCount[i]==3) normSum[i]-=normHistory[i][p]; else ++normCount[i];
  normHistory[i][p]=norm; normSum[i]+=norm; normPos[i]=(p+1)%3;
  const uint16_t avg=(uint16_t)(normSum[i]/normCount[i]);
  return norm<avg?norm:avg;
}
static uint16_t cbfValue(uint16_t base,uint8_t mode){
  if(mode>2) mode=DEFAULT_CBF;
  // max base ~4045 mm; producto < 2^32. Truncar hacia abajo es conservador.
  return (uint16_t)(((uint32_t)base*CBF_FACTOR[mode])/1000000UL);
}
static uint32_t triggerAt=0, nextUs=0, nextIr=0, nextColor=0, retryColor=0;
static uint8_t nextSensor=0, colorErrors=0;
static bool tcsReady=false;
static uint8_t busErrors=0;
static uint32_t lastIrUs=0,lastColorUs=0,lastRangeUs[N]{};
static bool lastIrSeen=false,lastColorSeen=false,lastRangeSeen[N]{};

// SRE: calibration recorder, RAM only, no correction applied. Types F/I/D, RGB/C, IR.
struct CalRow { uint32_t us; uint32_t pulse; uint16_t a,b,c,d; uint8_t status; };
static constexpr size_t CAL_CAP=200;
static CalRow* calRows=nullptr; // allocated by loop before capture, retained until explicit release
static portMUX_TYPE calMux=portMUX_INITIALIZER_UNLOCKED;
static std::atomic<bool> calActive{false};
static uint8_t calKind=0,calResult=0,calProfile=0; // 0 idle,1 running,2 done,3 cancelled,4 timeout
static int calTcsMode=-1;
static uint16_t calCount=0,calTarget=0;
static uint32_t calStartUs=0,calStartMs=0;
static char calRef[33]="";
static const char* calNames[]={"US_F","US_I","US_D","TCS","IR"};
static void calRecord(uint8_t kind,uint8_t status,uint32_t pulse,uint16_t a,uint16_t b,uint16_t c,uint16_t d){
  if(!calActive.load()) return;
  portENTER_CRITICAL(&calMux);
  if(calActive.load() && calRows && kind==calKind && calCount<calTarget){
    CalRow &r=calRows[calCount++]; r.us=micros()-calStartUs; r.pulse=pulse; r.a=a;r.b=b;r.c=c;r.d=d;r.status=status;
    if(calCount==calTarget){calResult=2;calActive.store(false);}
  }
  portEXIT_CRITICAL(&calMux);
}
static void calStop(uint8_t reason){
  portENTER_CRITICAL(&calMux);
  if(calActive.load()){calResult=reason;calActive.store(false);}
  portEXIT_CRITICAL(&calMux);
}

static RuntimeOpt::Mode currentMode(const MotorBench::Snapshot& m){
  return RuntimeOpt::mode(otaBusy.load(),pendingProfile>=0,rosRequested.load()||rosTaskRunning.load(),MotorBench::active.load(),m.line.mode,navGate.live(millis()),calActive.load()||irGuidedRunning||irAdcOn.load());
}
static RuntimeOpt::Mode currentMode(){return currentMode(MotorBench::combined());}
static bool requireMaintenance(){if(!MotorBench::active.load()&&RuntimeOpt::maintenanceAllowed(currentMode()))return true;(*serverStorage).send(409,"text/plain","Modo operativo incompatible; detenga la actividad actual");return false;}
static bool ensureCalRows(){if(calRows)return true;calRows=new(std::nothrow) CalRow[CAL_CAP];return calRows!=nullptr;}
static void serveCalRelease(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  if(!requireMaintenance())return;
  irGuidedFinish();
  portENTER_CRITICAL(&calMux);
  if(calActive.load()||irGuidedRunning){portEXIT_CRITICAL(&calMux);(*serverStorage).send(409,"text/plain","Captura activa");return;}
  CalRow* old=calRows;calRows=nullptr;calCount=calTarget=0;calResult=0;calRef[0]=0;
  portEXIT_CRITICAL(&calMux);delete[] old;(*serverStorage).send(200,"application/json","{\"ok\":true}");
}
static void loadEnergyProfile(){
  const uint32_t req=rtcProfileRequest;
  rtcProfileRequest=0; // consumir incluso si es invalida o el reset no es SW
  ENERGY_PROFILE=DEFAULT_PROFILE;
  if(bootReason==ESP_RST_SW && (req & 0xFFFFFFFCUL)==PROFILE_MAGIC)
    ENERGY_PROFILE=(uint8_t)(req & 3UL);
  EVENT_SENSORS=ENERGY_PROFILE!=0;
  CPU_MHZ=ENERGY_PROFILE==3?160:240;
  I2C_HZ=ENERGY_PROFILE==0?10000:100000;
  i2cActualHz.store(I2C_HZ);
  serialMode=ENERGY_PROFILE==0?1:0;
}
static bool due(uint32_t now,uint32_t deadline){ return (int32_t)(now-deadline)>=0; }
static State snapshot(){ portENTER_CRITICAL(&dataMux); State s=shared; portEXIT_CRITICAL(&dataMux); return s; }

// La ISR solo captura flancos. Sin espera activa durante el eco.
void ARDUINO_ISR_ATTR onEcho(void* arg){
  const uint8_t i=(uintptr_t)arg;
  const bool high=digitalRead(ECHO[i]);
  const uint32_t now=micros();
  bool wake=false;
  portENTER_CRITICAL_ISR(&echoMux);
  if(activeEcho==i && !complete){
    if(high && !rose){ riseUs=now; rose=true; }
    else if(!high && rose){ pulseUs=now-riseUs; complete=true; wake=true; }
  }
  portEXIT_CRITICAL_ISR(&echoMux);
  if(EVENT_SENSORS && wake && fastHandle){
    BaseType_t higher=pdFALSE;
    vTaskNotifyGiveFromISR(fastHandle,&higher);
    if(higher) portYIELD_FROM_ISR();
  }
}
static uint16_t median(uint8_t i,uint16_t value){
  history[i][histPos[i]]=value;
  histPos[i]=(histPos[i]+1)%5;
  if(histCount[i]<5) ++histCount[i];
  uint16_t a[5]; const uint8_t n=histCount[i];
  for(uint8_t j=0;j<n;++j) a[j]=history[i][j];
  for(uint8_t j=1;j<n;++j){ uint16_t x=a[j]; int k=j-1; while(k>=0 && a[k]>x){ a[k+1]=a[k]; --k; } a[k+1]=x; }
  return n%2?a[n/2]:(uint16_t)(((uint32_t)a[n/2-1]+a[n/2])/2);
}
static void recordRange(uint8_t i,uint32_t pulse,bool captured,EchoState::Status status){
  const uint32_t mm=EchoState::mm(pulse);
  const bool ok=status==EchoState::VALID;
  uint16_t filtered=0,norm=0,cbfBase=0;
  if(lastRangeSeen[i] && micros()-lastRangeUs[i]>450000UL){resetNorm(i);histCount[i]=0;histPos[i]=0;}
  if(ok){filtered=median(i,(uint16_t)mm);norm=normalizeRange(i,(uint16_t)mm);cbfBase=updateCbfBase(i,norm);}
  else { histCount[i]=0; histPos[i]=0; resetNorm(i); } // no reutilizar valores antiguos tras fallo
  portENTER_CRITICAL(&dataMux);
  const uint32_t ts=micros();
  if(lastRangeSeen[i] && ts-lastRangeUs[i]>shared.maxRangeGapUs[i]) shared.maxRangeGapUs[i]=ts-lastRangeUs[i];
  lastRangeUs[i]=ts; lastRangeSeen[i]=true;
  Range &r=shared.range[i]; r.valid=ok; r.ms=millis(); ++r.count;
  // Detected fault remains blocking until a real valid measurement.
  if(status==EchoState::NO_ECHO&&r.echo==EchoState::FAULT)status=EchoState::FAULT;
  r.echo=status;if(ok)r.lastValidMm=(uint16_t)mm;
  r.rawMm=ok?(uint16_t)mm:0; r.medianMm=filtered; r.normMm=norm; r.baseMm=cbfBase; if(!ok) ++r.failures;
  portEXIT_CRITICAL(&dataMux);
  calRecord(i,ok?1:(captured?2:0),captured?pulse:0,ok?(uint16_t)mm:0,filtered,0,0);
}
static void pollUltrasonic(uint32_t now){
  int8_t i; bool done,sawRise; uint32_t p;
  portENTER_CRITICAL(&echoMux);
  i=activeEcho; done=complete; sawRise=rose; p=pulseUs;
  const bool expired=i>=0 && (uint32_t)(now-triggerAt)>=ECHO_TIMEOUT;
  if(i>=0 && (done||expired)) activeEcho=-1;
  portEXIT_CRITICAL(&echoMux);
  if(i>=0){ if(done||expired) recordRange(i,p,done,EchoState::classify(p,done,sawRise,digitalRead(ECHO[i]))); return; }
  if(!due(now,nextUs)) return;
  const uint8_t j=nextSensor; nextSensor=(nextSensor+1)%N;
  nextUs=now+US_PERIOD; // no disparar en rafaga si se perdio un plazo
  if(digitalRead(ECHO[j])){ recordRange(j,0,false,EchoState::FAULT); return; }
  triggerAt=micros();
  portENTER_CRITICAL(&echoMux); rose=false; complete=false; pulseUs=0; activeEcho=j; portEXIT_CRITICAL(&echoMux);
  digitalWrite(TRIG[j],HIGH); delayMicroseconds(12); digitalWrite(TRIG[j],LOW);
}
static bool writeReg(uint8_t reg,uint8_t v){
  Wire.beginTransmission(TCS); Wire.write(0x80|reg); Wire.write(v); return Wire.endTransmission()==0;
}
static bool readRegs(uint8_t reg,uint8_t* b,uint8_t n){
  Wire.beginTransmission(TCS); Wire.write((n>1?0xA0:0x80)|reg);
  if(Wire.endTransmission(false)!=0) return false;
  if(Wire.requestFrom((uint8_t)TCS,(uint8_t)n)!=n){ while(Wire.available()) Wire.read(); return false; }
  for(uint8_t i=0;i<n;++i) b[i]=Wire.read(); return true;
}
static bool initColor(){
  tcsWaitApplied.store(-1);
  const bool useWait=tcsWaitRequested.load();
  uint8_t id=0;
  if(!readRegs(0x12,&id,1)) return false;
  if(id!=0x44 && id!=0x4D) return false;
  if(!writeReg(0x00,0x00)||!writeReg(0x01,0xEB)||!writeReg(0x0F,0x01)||
     !writeReg(0x0D,0x00)||!writeReg(0x03,TCS_WAIT_REG)||!writeReg(0x00,0x01)) return false;
  delay(3); // PON antes de AEN
  const uint8_t enable=useWait?0x0B:0x03; // PON+AEN+WEN (opcional)
  if(!writeReg(0x00,enable)) return false;
  uint8_t verify=0, wait=0, config=0;
  if(!readRegs(0x00,&verify,1) || (verify&0x0B)!=enable ||
     !readRegs(0x03,&wait,1) || wait!=TCS_WAIT_REG ||
     !readRegs(0x0D,&config,1) || (config&0x02)) return false;
  tcsWaitApplied.store(useWait?1:0);
  portENTER_CRITICAL(&dataMux); shared.color.id=id; portEXIT_CRITICAL(&dataMux);
  return true;
}
static uint16_t le16(const uint8_t* p){return p[0]|((uint16_t)p[1]<<8);}
static void noteBusError(){
  if(busErrors<255) ++busErrors;
  if(I2C_AUTO_FALLBACK && i2cActualHz.load()>10000 && busErrors>=3){
    if(Wire.setClock(10000)){
      i2cActualHz.store(10000); busErrors=0; tcsReady=false; tcsWaitApplied.store(-1);
      retryColor=micros()+1000000;
      Serial.println("I2C: respaldo 10 kHz tras fallos consecutivos");
    }
  }
}
static void colorFail(){
  portENTER_CRITICAL(&dataMux); shared.color.valid=false; ++shared.color.failures; portEXIT_CRITICAL(&dataMux);
  if(++colorErrors>=3){ tcsReady=false; tcsWaitApplied.store(-1); retryColor=micros()+1000000; colorErrors=0; }
}
static void pollColor(uint32_t now){
  // Solo la tarea de color modifica Wire y registros. No se cambia en callbacks HTTP.
  if(tcsReady && tcsWaitApplied.load()!=(tcsWaitRequested.load()?1:0)){
    tcsReady=false; tcsWaitApplied.store(-1); retryColor=now;
    portENTER_CRITICAL(&dataMux); shared.color.valid=false; portEXIT_CRITICAL(&dataMux);
    lastColorSeen=false;
  }
  if(!tcsReady){
    tcsWaitApplied.store(-1);
    if(!due(now,retryColor)) return;
    tcsReady=initColor(); retryColor=micros()+1000000; nextColor=micros()+COLOR_PERIOD;
    if(!tcsReady){ colorFail(); noteBusError(); } else busErrors=0;
    return;
  }
  if(!due(now,nextColor)) return;
  nextColor=now+COLOR_PERIOD;
  uint8_t b[9]; // STATUS + C/R/G/B contiguos, una unica transaccion de lectura
  if(!readRegs(0x13,b,sizeof(b))){ calRecord(3,3,0,0,0,0,0); colorFail(); noteBusError(); return; }
  busErrors=0;
  if(!(b[0]&1)){ calRecord(3,4,0,0,0,0,0); return; } // aun integrando; no declarar fallo de transporte
  colorErrors=0;
  const int sampleMode=tcsWaitApplied.load();
  const ACI::Result chromatic=ACI::classify(le16(b+3),le16(b+5),le16(b+7),le16(b+1),sampleMode);
  portENTER_CRITICAL(&dataMux);
  const uint32_t ts=micros();
  if(lastColorSeen && ts-lastColorUs>shared.maxColorGapUs) shared.maxColorGapUs=ts-lastColorUs;
  lastColorUs=ts; lastColorSeen=true;
  Color &c=shared.color; c.c=le16(b+1); c.r=le16(b+3); c.g=le16(b+5); c.b=le16(b+7);
  c.aci=chromatic; c.sampleMode=sampleMode; c.valid=true; c.ms=millis(); ++c.count;
  portEXIT_CRITICAL(&dataMux);
  calRecord(3,1,0,le16(b+3),le16(b+5),le16(b+7),le16(b+1));
}
static void pollIR(uint32_t now){
  if(!due(now,nextIr)) return;
  nextIr=now+IR_PERIOD;
  uint8_t bits=0; for(uint8_t i=0;i<N;++i) bits|=(digitalRead(IR[i])?1:0)<<i;
  portENTER_CRITICAL(&dataMux);
  const uint32_t ts=micros();
  if(lastIrSeen && ts-lastIrUs>shared.maxIrGapUs) shared.maxIrGapUs=ts-lastIrUs;
  lastIrUs=ts; lastIrSeen=true;
  const uint32_t stamp=millis();
  for(uint8_t i=0;i<N;++i){
    if(!shared.irCount) shared.irChangeMs[i]=stamp;
    else if((shared.ir^bits)&(1U<<i)){++shared.irTransitions[i];shared.irChangeMs[i]=stamp;}
  }
  shared.ir=bits; shared.irMs=stamp; ++shared.irCount;
  portEXIT_CRITICAL(&dataMux);
  calRecord(4,1,0,bits&1,(bits>>1)&1,(bits>>2)&1,0);
}
// Una sola tarea accede a los pines IR. Restaurar INPUT tras ADC: core 3.x
// puede reasignar el pin al periferico ADC. Las dos conversiones no son simultaneas.
static void pollIrAdc(uint32_t now){
  if(!irAdcOn.load() || otaBusy.load()) return;
  const uint32_t epoch=irAdcEpoch.load();
  if(epoch!=irAdcSeenEpoch){
    irAdcSeenEpoch=epoch; nextIrAdc=now;
    analogReadResolution(12); analogSetAttenuation(ADC_11db);
    portENTER_CRITICAL(&dataMux); for(uint8_t i=0;i<3;++i) shared.adc[i]=IrAdc{}; portEXIT_CRITICAL(&dataMux);
  }
  if(!due(now,nextIrAdc)) return;
  nextIrAdc=now+100000;
  for(uint8_t i=0;i<3;++i){
    const bool before=digitalRead(IR[IR_ADC_INDEX[i]]);
    const uint16_t raw=(uint16_t)analogRead(IR[IR_ADC_INDEX[i]]);
    const uint32_t mv=analogReadMilliVolts(IR[IR_ADC_INDEX[i]]);
    pinMode(IR[IR_ADC_INDEX[i]],INPUT);
    const bool after=digitalRead(IR[IR_ADC_INDEX[i]]);
    if(!irAdcOn.load() || epoch!=irAdcEpoch.load()) continue;
    portENTER_CRITICAL(&dataMux);
    IrAdc &a=shared.adc[i];a.raw=raw;a.mv=(uint16_t)mv;a.ms=millis();a.stable=before==after;
    a.saturated=raw>=4095;
    if(!a.count || mv<a.lo)a.lo=(uint16_t)mv;
    if(!a.count || mv>a.hi)a.hi=(uint16_t)mv;
    ++a.count;a.sum+=mv;
    portEXIT_CRITICAL(&dataMux);
  }
}
// I2C se ejecuta en una tarea de prioridad inferior al muestreo IR/ultrasonico.
// Ni una peticion HTTP ni una transaccion I2C lenta retiene el muestreo rapido.
// Temporizador de un disparo: el callback solo notifica, no lee sensores.
static void timerWake(void* arg){ xTaskNotifyGive((TaskHandle_t)arg); }
static esp_timer_handle_t createWakeTimer(TaskHandle_t task,const char* name){
  if(!EVENT_SENSORS) return nullptr;
  esp_timer_create_args_t args{}; args.callback=timerWake; args.arg=task;
  args.dispatch_method=ESP_TIMER_TASK; args.name=name;
  esp_timer_handle_t t=nullptr;
  if(esp_timer_create(&args,&t)!=ESP_OK) return nullptr;
  return t;
}
static uint32_t untilUs(uint32_t now,uint32_t deadline){
  int32_t d=(int32_t)(deadline-now); return d>0?(uint32_t)d:0;
}
static uint32_t fastWaitUs(uint32_t now){
  uint32_t wait=untilUs(now,nextIr);
  bool active,done;
  portENTER_CRITICAL(&echoMux); active=activeEcho>=0; done=complete; portEXIT_CRITICAL(&echoMux);
  if(active && done) return 0;
  uint32_t other=untilUs(now,active?triggerAt+ECHO_TIMEOUT:nextUs);
  return other<wait?other:wait;
}
static void waitDeadline(esp_timer_handle_t timer,uint32_t us){
  if(!EVENT_SENSORS){ vTaskDelay(1); return; }
  if(us==0) return;
  if(!timer){ ++timerFallbacks; vTaskDelay(1); return; }
  // Una notificacion pendiente (ECHO, OTA o timer) no se descarta.
  esp_timer_stop(timer); // ESP_ERR_INVALID_STATE si ya vencio: normal
  if(esp_timer_start_once(timer,us<50?50:us)!=ESP_OK){ ++timerFallbacks; vTaskDelay(1); return; }
  // Timeout de respaldo evita perder una tarea si el temporizador no entrega el evento.
  TickType_t timeout=pdMS_TO_TICKS((us+999)/1000+20)+1;
  ulTaskNotifyTake(pdTRUE,timeout);
  esp_timer_stop(timer);
}
static void wakeSensors(){
  // Los handles se publican por setup/startSensors antes de permitir nuevas operaciones OTA.
  if(fastHandle) xTaskNotifyGive(fastHandle);
  if(colorHandle) xTaskNotifyGive(colorHandle);
}
static void fastTask(void*){
  fastTimer=createWakeTimer(xTaskGetCurrentTaskHandle(),"amr_fast_wake");
  uint32_t prev=micros(), maxGap=0;
  bool paused=false;
  for(;;){
    ++fastWakes;
    if(otaBusy.load()){
      if(!paused){portENTER_CRITICAL(&echoMux); activeEcho=-1; portEXIT_CRITICAL(&echoMux); paused=true;}
      prev=micros(); vTaskDelay(pdMS_TO_TICKS(20)+1); continue;
    }
    uint32_t now=micros();
    if(paused){nextUs=now+US_PERIOD; nextIr=now; prev=now; paused=false; lastIrSeen=false; for(uint8_t i=0;i<N;++i){lastRangeSeen[i]=false;resetNorm(i);histCount[i]=0;histPos[i]=0;}}
    uint32_t gap=now-prev; prev=now;
    if(gap>maxGap){maxGap=gap; portENTER_CRITICAL(&dataMux); shared.maxGapUs=maxGap; portEXIT_CRITICAL(&dataMux);}
    pollIR(now); pollUltrasonic(micros()); pollIrAdc(micros());
    // Si finalizo un eco y el siguiente disparo ya esta vencido, volver sin espera.
    waitDeadline(fastTimer,fastWaitUs(micros()));
  }
}
static void colorTask(void*){
  colorTimer=createWakeTimer(xTaskGetCurrentTaskHandle(),"amr_color_wake");
  bool paused=false;
  for(;;){
    ++colorWakes;
    if(otaBusy.load()){paused=true; vTaskDelay(pdMS_TO_TICKS(20)+1); continue;}
    if(paused){lastColorSeen=false; paused=false;}
    pollColor(micros());
    waitDeadline(colorTimer,untilUs(micros(),tcsReady?nextColor:retryColor));
  }
}
static void rangeJson(char* b,size_t n,const Range& r,uint32_t now,uint8_t mode){
  const uint32_t age=now-r.ms; const bool valid=r.count && r.valid && age<=450 && !otaBusy.load();
  const char* echo=EchoState::label(EchoState::freshStatus(r.echo,r.count,age,!otaBusy.load(),450));
  if(valid){const unsigned filtered=cbfValue(r.baseMm,mode);
    snprintf(b,n,"{\"valid\":true,\"echo_state\":\"%s\",\"mm\":%u,\"raw_mm\":%u,\"normalized_mm\":%u,\"filtered_mm\":%u,\"median_mm\":%u,\"age_ms\":%lu,\"samples\":%lu,\"failures\":%lu}",echo,(unsigned)r.medianMm,(unsigned)r.rawMm,(unsigned)r.normMm,filtered,(unsigned)r.medianMm,(unsigned long)age,(unsigned long)r.count,(unsigned long)r.failures);
  }else snprintf(b,n,"{\"valid\":false,\"echo_state\":\"%s\",\"mm\":null,\"raw_mm\":null,\"normalized_mm\":null,\"filtered_mm\":null,\"median_mm\":null,\"age_ms\":%lu,\"samples\":%lu,\"failures\":%lu}",echo,(unsigned long)age,(unsigned long)r.count,(unsigned long)r.failures);
}
static int appendAci(char* b,size_t cap,int len,const Color& c,bool fresh){
  if(len<1 || (size_t)len>=cap) return -1;
  const int applied=tcsWaitApplied.load();
  const bool modeCurrent=applied==c.sampleMode && applied==(tcsWaitRequested.load()?1:0);
  const ACI::Result a=(fresh && modeCurrent)?c.aci:ACI::Result{};
  const bool candidate=a.regime && a.candidate<9;
  const bool accepted=a.status==ACI::ACCEPTED && a.color<9;
  const char* label=accepted?ACI::names[a.color]:"desconocido";
  const char* cand=candidate?ACI::names[a.candidate]:"desconocido";
  const unsigned st=a.status<=ACI::ACCEPTED?(unsigned)a.status:(unsigned)ACI::NO_DATA;
  const int n=snprintf(b+len-1,cap-(size_t)len+1,
    ",\"aci\":{\"model\":\"ACI-AR\",\"status\":\"%s\",\"regime\":%u,\"class\":\"%s\",\"candidate\":\"%s\",\"accepted\":%s,\"corrected\":[%.3f,%.3f,%.3f],\"chroma\":[%.6f,%.6f,%.6f],\"light\":%.6f,\"distance\":%.6f,\"radius\":%.6f,\"score\":%.5f,\"sample_mode\":%d,\"samples\":%lu,\"sample_ms\":%lu,\"fresh\":%s}}",
    ACI::statuses[st],(unsigned)a.regime,label,cand,accepted?"true":"false",a.corrected[0],a.corrected[1],a.corrected[2],a.chroma[0],a.chroma[1],a.chroma[2],a.light,a.distance,a.radius,a.score,fresh&&modeCurrent?(int)c.sampleMode:-1,(unsigned long)c.count,(unsigned long)c.ms,fresh&&modeCurrent?"true":"false");
  if(n<0 || (size_t)n>=cap-(size_t)len+1) return -1;
  return len-1+n;
}
static void makeJson(char* out,size_t n){
  State s=snapshot(); uint32_t now=millis(); char f[300],l[300],r[300]; const uint8_t mode=cbfMode.load();
  rangeJson(f,sizeof(f),s.range[0],now,mode); rangeJson(l,sizeof(l),s.range[1],now,mode); rangeJson(r,sizeof(r),s.range[2],now,mode);
  const bool cv=s.color.count && s.color.valid && now-s.color.ms<=180 && !otaBusy.load();
  int len=snprintf(out,n,"{\"version\":\"%s\",\"uptime_ms\":%lu,\"cpu_mhz\":%lu,\"heap\":%lu,\"clients\":%u,\"cbf_mode\":%u,\"front\":%s,\"left\":%s,\"right\":%s,\"ir\":{\"raw\":[%u,%u,%u],\"valid\":%s,\"samples\":%lu},\"color\":{\"valid\":%s,\"id\":%u,\"r\":%u,\"g\":%u,\"b\":%u,\"c\":%u,\"age_ms\":%lu,\"samples\":%lu,\"failures\":%lu},\"max_fast_gap_us\":%lu,\"motors\":false}",
    VERSION,(unsigned long)now,(unsigned long)getCpuFrequencyMhz(),(unsigned long)ESP.getFreeHeap(),(unsigned)(networkReady?WiFi.softAPgetStationNum():0),(unsigned)mode,f,l,r,
    (unsigned)(s.ir&1),(unsigned)((s.ir>>1)&1),(unsigned)((s.ir>>2)&1),(s.irCount && now-s.irMs<=50)?"true":"false",(unsigned long)s.irCount,
    cv?"true":"false",(unsigned)s.color.id,(unsigned)s.color.r,(unsigned)s.color.g,(unsigned)s.color.b,(unsigned)s.color.c,(unsigned long)(now-s.color.ms),(unsigned long)s.color.count,(unsigned long)s.color.failures,(unsigned long)s.maxGapUs);
  len=appendAci(out,n,len,s.color,cv);
  if(len<0 || (size_t)len>=n) snprintf(out,n,"{\"error\":\"telemetria\"}");
}

static void serveJson(){
  if(MotorBench::active.load()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Diagnostico suspendido durante movimiento");return;}char* buf=(*dashboardStorage); makeJson(buf,2400); (*serverStorage).sendHeader("Cache-Control","no-store"); (*serverStorage).send(200,"application/json",buf);}
static bool credentialsOk(){return strlen(AP_PASSWORD)>=8 && strlen(AP_PASSWORD)<=63 && strcmp(AP_PASSWORD,"REEMPLAZAR_WIFI") && strcmp(OTA_PASSWORD,"REEMPLAZAR_OTA");}
// Diagnostico separado: conserva el esquema JSON de /api/telemetry.
static const char* resetReasonName(esp_reset_reason_t reason){
  switch(reason){
    case ESP_RST_POWERON: return "POWERON";
    case ESP_RST_EXT: return "EXTERNAL";
    case ESP_RST_SW: return "SOFTWARE";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT: return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    default: return "OTHER";
  }
}
static void serveBoot(){
  char b[512];
  snprintf(b,sizeof(b),"{\"version\":\"%s\",\"reset_reason\":\"%s\",\"reset_code\":%d,\"settle_ms\":%lu,\"ap_attempts\":%lu,\"ap_ready_ms\":%lu,\"network_ready\":%s,\"sensors_started\":%s,\"wire_started\":%s,\"fast_task_started\":%s,\"color_task_started\":%s}",
    VERSION,resetReasonName(bootReason),(int)bootReason,(unsigned long)BOOT_SETTLE_MS,
    (unsigned long)apAttempts,(unsigned long)apReadyMs,networkReady?"true":"false",
    sensorsStarted?"true":"false",wireStarted?"true":"false",fastTaskStarted?"true":"false",colorTaskStarted?"true":"false");
  (*serverStorage).sendHeader("Cache-Control","no-store"); (*serverStorage).send(200,"application/json",b);
}

// Adaptador para el panel v1.2.0. No modifica /api/telemetry ni /api/boot.
// Prediccion de politica IR sin habilitar motores; seguridad frontal por separado.
static int linePreviewJson(char* b,size_t cap,LineFollower::Sample x){
  const uint8_t bits=x.irFresh?x.bits:255;
  const auto a=LineFollower::patternCommand(bits,25), c=LineFollower::patternCommand(bits,40), d=LineFollower::patternCommand(bits,50);
  char pattern[4]="---";
  if(x.irFresh){pattern[0]='0'+(x.bits&1);pattern[1]='0'+((x.bits>>1)&1);pattern[2]='0'+((x.bits>>2)&1);}
  return snprintf(b,cap,"{\"pattern\":\"%s\",\"action\":\"%s\",\"slow\":[%u,%u],\"normal40\":[%u,%u],\"normal50\":[%u,%u],\"safety\":\"%s\",\"sensor_stop\":%s}",pattern,LineFollower::actionLabel(bits),(unsigned)a.left,(unsigned)a.right,(unsigned)c.left,(unsigned)c.right,(unsigned)d.left,(unsigned)d.right,LineFollower::safetyLabel(x),a.decision!=LineFollower::TRACK?"true":"false");
}
static int makeDashboard(char* b,size_t capacity){
  const State s=snapshot(); const uint32_t now=millis();
  const unsigned order[3]={1,0,2}; // panel I/C/D; firmware F/I/D
  long age[3]; float cm[3], raw[3], norm[3], cbf[3]; const uint8_t mode=cbfMode.load(); unsigned long total=0;
  for(unsigned j=0;j<3;++j){
    const Range& r=s.range[order[j]];
    const uint32_t a=now-r.ms;
    age[j]=r.count ? (long)a : -1L;
    const bool ok=r.count && r.valid && a<=450 && !otaBusy.load();
    cm[j]=ok ? r.medianMm/10.0f : -1.0f;
    raw[j]=ok ? r.rawMm/10.0f : -1.0f;
    norm[j]=ok ? r.normMm/10.0f : -1.0f;
    cbf[j]=ok ? cbfValue(r.baseMm,mode)/10.0f : -1.0f;
    total+=r.count;
  }
  const bool cv=s.color.count && s.color.valid && now-s.color.ms<=180 && !otaBusy.load();
  const bool iv=s.irCount && now-s.irMs<=50;
  int len=snprintf(b,capacity,
    "{\"di\":%.1f,\"dc\":%.1f,\"dd\":%.1f,\"rawUS\":[%.1f,%.1f,%.1f],\"normUS\":[%.1f,%.1f,%.1f],\"filteredUS\":[%.1f,%.1f,%.1f],\"cbf_mode\":%u,\"cal_active\":%s,"
    "\"r\":%u,\"g\":%u,\"b\":%u,\"c\":%u,\"li\":%u,\"lc\":%u,\"ld\":%u,\"negro\":%u,"
    "\"colorOK\":%s,\"lineaOK\":%s,\"version\":\"%s\",\"numero\":%lu,\"memoria\":%lu,\"memoriaMin\":%lu,\"tiempo\":%lu,\"clientes\":%u,"
    "\"reset\":\"%s\",\"brownout\":%s,\"ota\":%s,\"actualizando\":%s,\"tareaOK\":%s,"
    "\"edadUS\":[%ld,%ld,%ld],\"edadColor\":%ld,\"edadLinea\":%ld,\"sinEco\":[%lu,%lu,%lu],\"erroresI2C\":%lu,"
    "\"cpu_mhz\":%lu,\"max_fast_gap_us\":%lu,\"ir_samples\":%lu,\"color_samples\":%lu,"
    "\"reset_code\":%d,\"settle_ms\":%lu,\"ap_attempts\":%lu,\"ap_ready_ms\":%lu,\"network_ready\":%s,\"wire_started\":%s,\"fast_task_started\":%s,\"color_task_started\":%s,"
    "\"energy_profile\":%u,\"dfs_status\":\"%s\",\"i2c_hz\":%lu,\"serial_mode\":%u,\"fast_wakes\":%lu,\"color_wakes\":%lu,\"timer_fallbacks\":%lu,\"max_ir_gap_us\":%lu,\"max_color_gap_us\":%lu,\"max_range_gap_us\":[%lu,%lu,%lu],\"preventive_restart\":%s,\"profile_token\":%lu,\"profile_switch_pending\":%d,\"tcs_wait_requested\":%s,\"tcs_wait_applied\":%d,\"http_frames\":%lu,\"ws_frames\":%lu}",
    cm[0],cm[1],cm[2],raw[0],raw[1],raw[2],norm[0],norm[1],norm[2],cbf[0],cbf[1],cbf[2],(unsigned)mode,calActive.load()?"true":"false",
    (unsigned)s.color.r,(unsigned)s.color.g,(unsigned)s.color.b,(unsigned)s.color.c,
    (unsigned)(s.ir&1),(unsigned)((s.ir>>1)&1),(unsigned)((s.ir>>2)&1),(unsigned)HIGH,
    cv?"true":"false",iv?"true":"false",VERSION,total,(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getMinFreeHeap(),(unsigned long)(now/1000),(unsigned)(networkReady?WiFi.softAPgetStationNum():0),
    resetReasonName(bootReason),bootReason==ESP_RST_BROWNOUT?"true":"false",networkReady?"true":"false",otaBusy.load()?"true":"false",fastTaskStarted&&colorTaskStarted?"true":"false",
    age[0],age[1],age[2],s.color.count?(long)(now-s.color.ms):-1L,s.irCount?(long)(now-s.irMs):-1L,
    (unsigned long)s.range[1].failures,(unsigned long)s.range[0].failures,(unsigned long)s.range[2].failures,(unsigned long)s.color.failures,
    (unsigned long)getCpuFrequencyMhz(),(unsigned long)s.maxGapUs,(unsigned long)s.irCount,(unsigned long)s.color.count,
    (int)bootReason,(unsigned long)BOOT_SETTLE_MS,(unsigned long)apAttempts,(unsigned long)apReadyMs,networkReady?"true":"false",wireStarted?"true":"false",fastTaskStarted?"true":"false",colorTaskStarted?"true":"false",
    (unsigned)ENERGY_PROFILE,dfsStatus,(unsigned long)i2cActualHz.load(),(unsigned)serialMode,
    (unsigned long)fastWakes.load(),(unsigned long)colorWakes.load(),(unsigned long)timerFallbacks.load(),
    (unsigned long)s.maxIrGapUs,(unsigned long)s.maxColorGapUs,(unsigned long)s.maxRangeGapUs[1],(unsigned long)s.maxRangeGapUs[0],(unsigned long)s.maxRangeGapUs[2],PREVENTIVE_COLD_RESTART?"true":"false",(unsigned long)profileToken,pendingProfile,
    tcsWaitRequested.load()?"true":"false",tcsWaitApplied.load(),(unsigned long)httpFrames,(unsigned long)wsFrames);
  if(len<1 || (size_t)len>=capacity) return len;
  // Reutilizar el cierre JSON, sin otra solicitud de telemetria.
  char adc[3][220];
  for(uint8_t i=0;i<3;++i){
    const IrAdc &a=s.adc[i];const bool av=irAdcOn.load() && a.count && now-a.ms<=350;
    if(av) snprintf(adc[i],sizeof(adc[i]),"{\"raw\":%u,\"mv\":%u,\"min\":%u,\"max\":%u,\"avg\":%lu,\"count\":%lu,\"stable\":%s,\"sat\":%s}",(unsigned)a.raw,(unsigned)a.mv,(unsigned)a.lo,(unsigned)a.hi,(unsigned long)(a.sum/a.count),(unsigned long)a.count,a.stable?"true":"false",a.saturated?"true":"false");
    else strcpy(adc[i],"null");
  }
  const int extra=snprintf(b+len-1,capacity-(size_t)len+1,",\"ir_diag\":{\"adc_on\":%s,\"adc\":[%s,%s,%s],\"transitions\":[%lu,%lu,%lu],\"since_ms\":[%lu,%lu,%lu],\"health\":[%u,%u,%u],\"polarity\":[%u,%u,%u],\"phase\":%u,\"running\":%s,\"applied\":%s}}",
    irAdcOn.load()?"true":"false",adc[0],adc[1],adc[2],(unsigned long)s.irTransitions[0],(unsigned long)s.irTransitions[1],(unsigned long)s.irTransitions[2],
    (unsigned long)(now-s.irChangeMs[0]),(unsigned long)(now-s.irChangeMs[1]),(unsigned long)(now-s.irChangeMs[2]),
    (unsigned)irHealth[0],(unsigned)irHealth[1],(unsigned)irHealth[2],(unsigned)irPolarity[0],(unsigned)irPolarity[1],(unsigned)irPolarity[2],(unsigned)irPhase,irGuidedRunning?"true":"false",irPolarityApplied?"true":"false");
  if(extra<0 || (size_t)extra>=capacity-(size_t)len+1) return -1;
  len=len-1+extra;
  const auto &f=s.range[0];
  LineFollower::Sample x{uint8_t(s.ir&7),s.irCount!=0&&uint32_t(now-s.irMs)<=LineFollower::IR_MAX_AGE_MS&&!otaBusy.load()&&irPolarity[0]==1&&irPolarity[1]==1&&irPolarity[2]==1,f.valid&&f.count!=0&&uint32_t(now-f.ms)<=LineFollower::FRONT_MAX_AGE_MS&&!otaBusy.load(),f.rawMm,s.irCount};
  char preview[350];const int pn=linePreviewJson(preview,sizeof(preview),x);
  if(pn<0||size_t(pn)>=sizeof(preview))return -1;
  const int pe=snprintf(b+len-1,capacity-size_t(len)+1,",\"line_preview\":%s}",preview);
  if(pe<0||size_t(pe)>=capacity-size_t(len)+1)return -1;
  len=len-1+pe;
  const int re=snprintf(b+len-1,capacity-size_t(len)+1,",\"ros_requested\":%s,\"ros_running\":%s}",rosRequested.load()?"true":"false",rosTaskRunning.load()?"true":"false");
  if(re<0||size_t(re)>=capacity-size_t(len)+1)return -1;
  return appendAci(b,capacity,len-1+re,s.color,cv);
}

static void serveDashboard(){
  if(MotorBench::active.load()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Diagnostico suspendido durante movimiento");return;}
  char (&b)[5120]=(*dashboardStorage); ++httpFrames;
  const int len=makeDashboard(b,sizeof(b));
  (*serverStorage).sendHeader("Cache-Control","no-store");
  if(len<0 || (size_t)len>=sizeof(b)) (*serverStorage).send(500,"application/json","{\"error\":\"telemetria\"}");
  else (*serverStorage).send(200,"application/json",b);
}

// Telemetria de sensores o comandos de navegacion por WS.
static uint32_t lastAuxData=0,lastAuxNav=0;
static bool observerWindow(uint32_t& last){const uint32_t now=millis();if(navGate.live(now)||otaBusy.load()||pendingProfile>=0)return false;if(!MotorBench::active.load())return true;if(!navActive()||!navLease.accepted||now-navLease.last>60||now-last<450)return false;last=now;return true;}
static void wsEvent(uint8_t client,WStype_t type,uint8_t* payload,size_t length){
  if(type!=WStype_TEXT || length!=5 || memcmp(payload,"datos",5)!=0){navEvent(client,type,payload,length);return;}
  // No serializar diagnóstico extenso mientras una misión WS está activa.
  if(!observerWindow(lastAuxData))return;
  char (&b)[5120]=(*dashboardStorage); // callback y servidor HTTP se ejecutan en loop, nunca en ISR
  ++wsFrames;
  const int n=makeDashboard(b,sizeof(b));
  if(n>0 && (size_t)n<sizeof(b)) (*wsServerStorage).sendTXT(client,(uint8_t*)b,(size_t)n);
}
static void serveTcsWait(){
  if(!requireMaintenance())return;
  if(MotorBench::active.load()){(*serverStorage).send(409,"text/plain","Ensayo de motores activo");return;}
  (*serverStorage).sendHeader("Cache-Control","no-store");
  if(otaBusy.load() || pendingProfile>=0 || calActive.load() || !colorTaskStarted){(*serverStorage).send(409,"text/plain","OTA/cambio de perfil/captura o tarea TCS no disponible");return;}
  char expected[16]; snprintf(expected,sizeof(expected),"%lu",(unsigned long)profileToken);
  if(!(*serverStorage).hasArg("token") || (*serverStorage).arg("token")!=expected){(*serverStorage).send(403,"text/plain","Token no valido; recargue el panel");return;}
  if(!(*serverStorage).hasArg("wait")){(*serverStorage).send(400,"text/plain","Falta wait");return;}
  const String v=(*serverStorage).arg("wait");
  if(v!="0" && v!="1"){(*serverStorage).send(400,"text/plain","wait debe ser 0 o 1");return;}
  tcsWaitRequested.store(v=="1");
  if(colorHandle) xTaskNotifyGive(colorHandle);
  (*serverStorage).send(202,"application/json","{\"accepted\":true}");
}
static void serveCbfChange(){
  if(!requireMaintenance())return;
  if(MotorBench::active.load()){(*serverStorage).send(409,"text/plain","Ensayo de motores activo");return;}
  (*serverStorage).sendHeader("Cache-Control","no-store");
  if(otaBusy.load() || pendingProfile>=0 || calActive.load()){(*serverStorage).send(409,"text/plain","Ocupado: OTA, captura o cambio de perfil");return;}
  char expected[16];snprintf(expected,sizeof(expected),"%lu",(unsigned long)profileToken);
  if(!(*serverStorage).hasArg("token") || (*serverStorage).arg("token")!=expected){(*serverStorage).send(403,"text/plain","Token invalido; recargue el panel");return;}
  const String v=(*serverStorage).arg("mode");
  if(v.length()!=1 || v[0]<'0'||v[0]>'2'){(*serverStorage).send(400,"text/plain","Modo CBF invalido (0-2)");return;}
  cbfMode=DEFAULT_CBF;
  char b[40];snprintf(b,sizeof(b),"{\"cbf_mode\":%u}",(unsigned)cbfMode.load());(*serverStorage).send(200,"application/json",b);
}
static void serveProfileChange(){
  if(!requireMaintenance())return;
  if(MotorBench::active.load()){(*serverStorage).send(409,"text/plain","Ensayo de motores activo");return;}
  (*serverStorage).sendHeader("Cache-Control","no-store");
  if(otaBusy.load() || pendingProfile>=0 || calActive.load()){(*serverStorage).send(409,"text/plain","Ocupado: OTA, captura o cambio pendiente");return;}
  // Solo POST con token de la sesion, sin CORS; no reutiliza la clave OTA.
  char expected[16]; snprintf(expected,sizeof(expected),"%lu",(unsigned long)profileToken);
  if(!(*serverStorage).hasArg("token") || (*serverStorage).arg("token")!=expected){(*serverStorage).send(403,"text/plain","Token no valido; recargue el panel");return;}
  if(!(*serverStorage).hasArg("profile")){(*serverStorage).send(400,"text/plain","Falta perfil");return;}
  const String p=(*serverStorage).arg("profile");
  if(p.length()!=1 || p[0]<'0' || p[0]>'3'){(*serverStorage).send(400,"text/plain","Perfil invalido (0-3)");return;}
  const uint8_t requested=(uint8_t)(p[0]-'0');
  if(requested==ENERGY_PROFILE){(*serverStorage).send(409,"text/plain","El perfil ya esta activo");return;}
  pendingProfile=requested;
  profileRestartAt=millis()+1000; // permite entregar respuesta antes de apagar AP
  (*serverStorage).send(202,"application/json","{\"accepted\":true,\"restarting\":true}");
}


static bool calTokenOK(){char expected[16];snprintf(expected,sizeof(expected),"%lu",(unsigned long)profileToken);return (*serverStorage).hasArg("token") && (*serverStorage).arg("token")==expected;}
static void serveCalStatus(){
  if(MotorBench::active.load()||navGate.live(millis())||otaBusy.load()){(*serverStorage).send(409,"text/plain","Calibracion suspendida");return;}
  uint8_t kind,result,profile;int mode;uint16_t count,target;char ref[33];
  portENTER_CRITICAL(&calMux);kind=calKind;result=calResult;profile=calProfile;mode=calTcsMode;count=calCount;target=calTarget;memcpy(ref,calRef,sizeof(ref));portEXIT_CRITICAL(&calMux);
  char b[300];snprintf(b,sizeof(b),"{\"kind\":%u,\"result\":%u,\"profile\":%u,\"tcs_mode\":%d,\"count\":%u,\"target\":%u,\"ref\":\"%s\",\"token\":%lu}",(unsigned)kind,(unsigned)result,(unsigned)profile,mode,(unsigned)count,(unsigned)target,ref,(unsigned long)profileToken);
  (*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",b);
}
static void serveCalStart(){
  if(!requireMaintenance())return;
  if(MotorBench::active.load()){(*serverStorage).send(409,"text/plain","Ensayo de motores activo");return;}
  irGuidedFinish();
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  if(otaBusy.load()||pendingProfile>=0||calActive.load()||irGuidedRunning){(*serverStorage).send(409,"text/plain","Ocupado");return;}
  const String k=(*serverStorage).arg("kind"),ref=(*serverStorage).arg("ref");
  if(k.length()!=1 || k[0]<'0'||k[0]>'4'||!ref.length()||ref.length()>32){(*serverStorage).send(400,"text/plain","Sensor o referencia invalida");return;}
  if(ref[0]=='-'){(*serverStorage).send(400,"text/plain","Referencia no puede empezar por guion");return;}
  for(unsigned i=0;i<ref.length();++i){const char c=ref[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.')){(*serverStorage).send(400,"text/plain","Referencia invalida");return;}}
  const uint8_t kind=k[0]-'0';const int mode=tcsWaitApplied.load();
  if((kind==3 && (!colorTaskStarted||mode!=(tcsWaitRequested.load()?1:0)))||(kind!=3&&!fastTaskStarted)){(*serverStorage).send(409,"text/plain","Tarea o modo no disponible");return;}
  if(!ensureCalRows()){(*serverStorage).send(503,"text/plain","RAM insuficiente para captura");return;}
  portENTER_CRITICAL(&calMux);calKind=kind;calResult=1;calCount=0;calTarget=kind<3?60:kind==3?100:200;calProfile=ENERGY_PROFILE;calTcsMode=mode;memcpy(calRef,ref.c_str(),ref.length()+1);calStartMs=millis();calStartUs=micros();calActive.store(true);portEXIT_CRITICAL(&calMux);
  (*serverStorage).send(202,"application/json","{\"accepted\":true}");
}
static void serveCalCancel(){if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}calStop(3);(*serverStorage).send(200,"application/json","{\"ok\":true}");}
static void serveCalCsv(){
  if(!requireMaintenance())return;
  if(MotorBench::active.load()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Diagnostico suspendido durante movimiento");return;}
  if(calActive.load() || !calRows || !calCount){(*serverStorage).send(409,"text/plain","Capture primero y espere a que termine");return;}
  // Capture is immutable after producer stops; only loop can start/release it.
  // Content-Length computed first; second pass writes bounded blocks. No 25 kB heap.
  const char* header="version,sensor,referencia,perfil,tcs_modo,resultado,muestra,t_us,status,pulse_us,a,b,c,d\n";
  auto formatRow=[&](size_t i,char* row,size_t cap){const CalRow& r=calRows[i];return snprintf(row,cap,"%s,%s,%s,%u,%d,%u,%u,%lu,%u,%lu,%u,%u,%u,%u\n",VERSION,calNames[calKind],calRef,(unsigned)calProfile,calTcsMode,(unsigned)calResult,unsigned(i+1),(unsigned long)r.us,(unsigned)r.status,(unsigned long)r.pulse,(unsigned)r.a,(unsigned)r.b,(unsigned)r.c,(unsigned)r.d);};
  size_t total=0;if(!CsvBlocks::length(header,calCount,formatRow,total)){(*serverStorage).send(500,"text/plain","Fila CSV demasiado larga");return;}
  char filename[100];snprintf(filename,sizeof(filename),"attachment; filename=\"SRE_%s_%s.csv\"",calNames[calKind],calRef);(*serverStorage).sendHeader("Content-Disposition",filename);(*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).setContentLength(total);(*serverStorage).send(200,"text/csv","");
  CsvBlocks::stream(header,calCount,formatRow,[](const char* data,size_t len) -> bool {if(!(*serverStorage).client().connected())return false;(*serverStorage).sendContent(data,len);return (*serverStorage).client().connected() != 0;});

}

// Evaluar fases completas, 200 muestras digitales por fase; no inferir salud
// de una lectura fija ni de la presencia de voltaje. Solo loop llama esta funcion.
static void irGuidedFinish(){
  if(!irGuidedRunning || calActive.load()) return;
  irGuidedRunning=false;
  if(calResult!=2 || calKind!=4 || calCount!=200 || irPhase>=6) return;
  irPhaseCount[irPhase]=calCount;
  for(uint8_t i=0;i<3;++i) irHigh[irPhase][i]=0;
  for(unsigned j=0;j<calCount;++j){
    const CalRow& r=calRows[j]; if(r.status!=1) {irPhaseCount[irPhase]=0;return;}
    irHigh[irPhase][0]+=(r.a==1); irHigh[irPhase][1]+=(r.b==1); irHigh[irPhase][2]+=(r.c==1);
  }
  ++irPhase;
  if(irPhase!=6)return;
  for(uint8_t i=0;i<3;++i){
    const bool blackHigh=irHigh[1][i]>=198;
    bool ok=true;
    for(uint8_t p=0;p<6;++p){
      const bool expected=(p%2)?blackHigh:!blackHigh;
      if(irPhaseCount[p]!=200 || (expected?irHigh[p][i]<198:irHigh[p][i]>2))ok=false;
    }
    irHealth[i]=ok?1:2;
  }
}
static void serveIrControl(){
  if(!requireMaintenance())return;
  if(MotorBench::active.load()){(*serverStorage).send(409,"text/plain","Ensayo de motores activo");return;}
  (*serverStorage).sendHeader("Cache-Control","no-store");
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  irGuidedFinish();
  if(otaBusy.load() || pendingProfile>=0 || calActive.load() || !fastTaskStarted){(*serverStorage).send(409,"text/plain","Ocupado o tarea IR no disponible");return;}
  const String cmd=(*serverStorage).arg("cmd");
  if(cmd=="adc_on"){irAdcOn.store(false);++irAdcEpoch;portENTER_CRITICAL(&dataMux);for(uint8_t i=0;i<3;++i)shared.adc[i]=IrAdc{};portEXIT_CRITICAL(&dataMux);irAdcDeadline=millis()+60000;irAdcOn.store(true);}
  else if(cmd=="adc_off")irAdcOn.store(false);
  else if(cmd=="reset"){
    irPhase=0;irPolarityApplied=false;memset(irHealth,0,sizeof(irHealth));memset(irHigh,0,sizeof(irHigh));memset(irPhaseCount,0,sizeof(irPhaseCount));
    for(uint8_t i=0;i<3;++i)irPolarity[i]=1;
  }else if(cmd=="apply"){
    if(irPhase!=6 || (irHealth[0]!=1 && irHealth[1]!=1 && irHealth[2]!=1)){(*serverStorage).send(409,"text/plain","Complete seis fases con al menos un canal OK");return;}
    for(uint8_t i=0;i<3;++i)if(irHealth[i]==1)irPolarity[i]=irHigh[1][i]>=198?1:0;
    irPolarityApplied=true;
  }else if(cmd=="phase"){
    if(irPhase>=6){(*serverStorage).send(409,"text/plain","Reinicie la prueba para repetirla");return;}
    // Confirmar la fase que el operador vio, no avanzar por doble clic.
    const String p=(*serverStorage).arg("phase");if(p.length()!=1 || p[0]!='0'+irPhase){(*serverStorage).send(409,"text/plain","Fase desactualizada");return;}
    if(!ensureCalRows()){(*serverStorage).send(503,"text/plain","RAM insuficiente para captura");return;}
    irAdcOn.store(false); // prueba digital sin perturbacion ADC; no cambia 100 Hz
    portENTER_CRITICAL(&calMux);
    calKind=4;calResult=1;calCount=0;calTarget=200;calProfile=ENERGY_PROFILE;calTcsMode=tcsWaitApplied.load();
    snprintf(calRef,sizeof(calRef),"IR_%s_%u",irPhase%2?"negro":"blanco",(unsigned)(irPhase/2+1));
    calStartMs=millis();calStartUs=micros();irGuidedRunning=true;calActive.store(true);
    portEXIT_CRITICAL(&calMux);
  }else{(*serverStorage).send(400,"text/plain","Comando invalido");return;}
  (*serverStorage).send(200,"application/json","{\"ok\":true}");
}
static void serveIrCsv(){
  if(!requireMaintenance())return;
  if(MotorBench::active.load()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Diagnostico suspendido durante movimiento");return;}
  irGuidedFinish();
  if(irGuidedRunning || !irPhase){(*serverStorage).send(409,"text/plain","No hay fases completas");return;}
  char b[2300];size_t used=0;int n=snprintf(b,sizeof(b),"version,ciclo,superficie,canal,gpio,muestras,high,low,estabilidad_pct,estado_final,polaridad_negro_aplicada\n");used=(size_t)n;
  for(uint8_t p=0;p<irPhase;++p)for(uint8_t i=0;i<3;++i){
    const unsigned high=irHigh[p][i],count=irPhaseCount[p],low=count-high;
    n=snprintf(b+used,sizeof(b)-used,"%s,%u,%s,%s,%u,%u,%u,%u,%.1f,%s,%u\n",VERSION,(unsigned)(p/2+1),p%2?"negro":"blanco",i==0?"I":i==1?"C":"D",(unsigned)IR[i],count,high,low,count?100.0*(high>low?high:low)/count:0.0,irHealth[i]==1?"OK":irHealth[i]==2?"ANOMALIA":"PENDIENTE",(unsigned)irPolarity[i]);
    if(n<0||(size_t)n>=sizeof(b)-used){(*serverStorage).send(500,"text/plain","CSV excede buffer");return;}used+=(size_t)n;
  }
  (*serverStorage).sendHeader("Content-Disposition","attachment; filename=IR_validacion.csv");(*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"text/csv",b);
}
static bool tryStartAP(){
  ++apAttempts;
  Serial.printf("BOOT AP intento %lu\n",(unsigned long)apAttempts);
  WiFi.mode(WIFI_OFF);
  delay(RADIO_OFF_MS);
  if(!WiFi.mode(WIFI_AP)){Serial.println("BOOT ERROR WiFi.mode"); return false;}
  if(!WiFi.softAPConfig(IP,IP,MASK)){Serial.println("BOOT ERROR softAPConfig"); WiFi.mode(WIFI_OFF); return false;}
  if(!WiFi.softAP(AP_SSID,AP_PASSWORD)){Serial.println("BOOT ERROR softAP"); WiFi.mode(WIFI_OFF); return false;}
  if(!(WiFi.softAPIP()==IP)){Serial.println("BOOT ERROR IP inesperada"); WiFi.mode(WIFI_OFF); return false;}
  return true;
}
static void configureEnergy(){
  if(!setCpuFrequencyMhz(CPU_MHZ)) Serial.println("WARN CPU: frecuencia no aplicada");
  if(ENERGY_PROFILE!=2) return;
#if defined(CONFIG_PM_ENABLE) && CONFIG_PM_ENABLE
  if(esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX,0,"amr_ota",&otaCpuLock)!=ESP_OK){dfsStatus="lock no disponible";return;}
#if ESP_IDF_VERSION_MAJOR >= 5
  esp_pm_config_t cfg{};
#else
  esp_pm_config_esp32_t cfg{};
#endif
  cfg.max_freq_mhz=240; cfg.min_freq_mhz=80; cfg.light_sleep_enable=false;
  esp_err_t result=esp_pm_configure(&cfg);
  if(result==ESP_OK){dfsActive=true;dfsStatus="activo 80-240 MHz";}
  else{esp_pm_lock_delete(otaCpuLock);otaCpuLock=nullptr;dfsStatus="no disponible; CPU fija";}
#else
  dfsStatus="SDK sin CONFIG_PM_ENABLE; CPU fija";
#endif
  Serial.printf("EOE DFS: %s\n",dfsStatus);
}
static void releaseOtaCpu(){
#if defined(CONFIG_PM_ENABLE) && CONFIG_PM_ENABLE
  if(otaCpuLocked){esp_pm_lock_release(otaCpuLock);otaCpuLocked=false;}
#endif
}


static uint32_t locStartGuard=1;
static void invalidateLocStart(){navGate.clear();if(++locStartGuard==0)locStartGuard=1;}
static bool motorBlocked(){return rosRequested.load()||rosTaskRunning.load()||otaBusy.load()||pendingProfile>=0||calActive.load()||irGuidedRunning||irAdcOn.load()||dfsActive||!fastTaskStarted||!httpHandle;}
static void serveMotorStatus(){
  const auto s=MotorBench::status();char b[560];
  snprintf(b,sizeof(b),"{\"id\":%lu,\"elapsed_ms\":%lu,\"mask\":%u,\"duty\":%u,\"ra\":%s,\"rb\":%s,\"ready\":%s,\"result\":\"%s\",\"blocked\":%s,\"token\":%lu,\"start_guard\":%lu,\"locomotion\":%s,\"target_a\":%u,\"target_b\":%u,\"applied_a\":%u,\"applied_b\":%u}",
  (unsigned long)s.id,(unsigned long)s.elapsedMs,(unsigned)s.mask,(unsigned)s.duty,s.reverseA?"true":"false",s.reverseB?"true":"false",s.ready?"true":"false",MotorBench::labels[s.result],motorBlocked()?"true":"false",(unsigned long)profileToken,(unsigned long)locStartGuard,s.locomotion?"true":"false",(unsigned)s.targetA,(unsigned)s.targetB,(unsigned)s.appliedA,(unsigned)s.appliedB);
  (*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",b);
}
static bool motorArg(const char* name,uint32_t lo,uint32_t hi,uint32_t &out){
  if(!(*serverStorage).hasArg(name))return false;const String v=(*serverStorage).arg(name);if(!v.length()||v.length()>10)return false;
  uint64_t n=0;for(unsigned i=0;i<v.length();++i){if(v[i]<'0'||v[i]>'9')return false;n=n*10+(unsigned)(v[i]-'0');if(n>hi)return false;}
  if(n<lo)return false;out=(uint32_t)n;return true;
}
static void serveMotorStart(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  irGuidedFinish();
  if(motorBlocked()||MotorBench::active.load()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Ocupado, DFS activo o ensayo en curso");return;}
  uint32_t mask,duty,ra,rb;
  if((*serverStorage).arg("arm")!="1"||!motorArg("mask",1,3,mask)||!motorArg("duty",20,100,duty)||!motorArg("ra",0,1,ra)||!motorArg("rb",0,1,rb)){(*serverStorage).send(400,"text/plain","Parametros invalidos o falta confirmacion");return;}
  uint32_t id=esp_random();if(!id)id=1;
  if(!MotorBench::start(id,(uint8_t)mask,(uint8_t)duty,ra!=0,rb!=0)){(*serverStorage).send(409,"text/plain","Motor no disponible");return;}
  navLease.release();
  char b[64];snprintf(b,sizeof(b),"{\"id\":%lu}",(unsigned long)id);(*serverStorage).send(200,"application/json",b);
}
static void serveMotorHeartbeat(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  uint32_t id;if(!motorArg("id",1,UINT32_MAX,id)){(*serverStorage).send(400,"text/plain","ID invalido");return;}
  if(navLease.client>=0&&navLease.id==id){(*serverStorage).send(409,"text/plain","Mision propiedad de WebSocket");return;}
  if(!MotorBench::heartbeat(id)){if(MotorBench::maneuverComplete(id)){(*serverStorage).send(200,"application/json","{\"ok\":true,\"complete\":true}");return;}(*serverStorage).send(409,"text/plain","Ensayo no activo");return;}
  (*serverStorage).send(200,"application/json","{\"ok\":true}");
}
static void serveMotorStop(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  uint32_t id=0,o=0,a=StopDiagnostics::UNKNOWN,p=StopDiagnostics::UNKNOWN,s=StopDiagnostics::UNKNOWN,r=StopDiagnostics::UNKNOWN;
  if((*serverStorage).hasArg("mission"))motorArg("mission",0,UINT32_MAX,id);
  motorArg("origin",0,UINT32_MAX,o);motorArg("ack_age_ms",0,UINT32_MAX,a);motorArg("pending",0,UINT32_MAX,p);motorArg("status_age_ms",0,UINT32_MAX,s);motorArg("ack_rtt_ms",0,UINT32_MAX,r);
  const auto d=StopDiagnostics::decode(o,a,p,s,r,StopDiagnostics::HTTP);
  if(MotorBench::stopFromUI(id,d))invalidateLocStart();(*serverStorage).send(200,"application/json","{\"ok\":true}");
}



static bool locArg(const char* key,float &out){
  if(!(*serverStorage).hasArg(key))return false;String s=(*serverStorage).arg(key);if(!s.length()||s.length()>24)return false;
  char* end=nullptr;out=strtof(s.c_str(),&end);return end!=s.c_str()&&*end=='\0'&&std::isfinite(out);
}
// action: 0 preview, 1 arm/start, 2 update (same active session only).
#include "GroundKinematics.h"
#include "FreeMotionProfiles.h"
static void serveLoc(uint8_t action){
  if(action==0&&(MotorBench::active.load()||navGate.live(millis()))){(*serverStorage).send(409,"text/plain","Vista previa suspendida");return;}
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  // B01: fixed forward-only test. Legacy kin/PWM/nav paths stay unchanged.
  const bool ground=(*serverStorage).arg("mode")=="kin_ground";
  bool maneuver=(*serverStorage).arg("mode")=="maneuver";
  bool comp=ground||maneuver||(*serverStorage).arg("mode")=="pwm_comp"||(*serverStorage).arg("mode")=="kin";
  bool direct=ground||maneuver||(*serverStorage).arg("mode")=="pwm"||(*serverStorage).arg("mode")=="pwm_comp";
  if(!direct&&(*serverStorage).arg("mode")!="kin"){(*serverStorage).send(400,"text/plain","Modo invalido");return;}
  Locomotion::Command c{};Locomotion::ElectricalCommand e{};
  if(ground){
    float v,w,pwm=0;
    if(action==2||!locArg("v",v)||!locArg("w",w)||w!=0.0f||!GroundKinematics::inverse(v,pwm)||(action==1&&pwm==0)){
      (*serverStorage).send(400,"text/plain","B01: v=0 solo preview; avance en rango calibrado, omega=0, sin update");return;}
    c.v=v;c.w=0;c.scale=1;c.pwmI=c.pwmD=pwm;
    c.rpmI=c.rpmD=60.0f*v/(MotorModel::PI_VALUE*MotorModel::D);
    e={MotorModel::counts(pwm),MotorModel::counts(pwm),true,false};
  }else if(direct){float i,d;if(!locArg("i",i)||!locArg("d",d)||fabsf(i)>60||fabsf(d)>60){(*serverStorage).send(400,"text/plain","PWM firmado fuera de ±60%");return;}
    c.pwmI=fabsf(i);c.pwmD=fabsf(d);c.scale=1;
    e={MotorModel::counts(c.pwmD),MotorModel::counts(c.pwmI),d>=0,i<0};
  }else{float v,w;if(!locArg("v",v)||!locArg("w",w)){(*serverStorage).send(400,"text/plain","v/omega invalidos");return;}
    auto r=Locomotion::solve(v,w,c);
    if(r!=Locomotion::OK&&r!=Locomotion::STOP){(*serverStorage).send(400,"text/plain",r==Locomotion::BELOW_MIN?"Rueda fuera del rango LUT (I:52-96, D:32-96 RPM)":"Referencia fuera de limites");return;}
    if(r==Locomotion::STOP){c=Locomotion::Command{};c.scale=1;}
    e=Locomotion::electrical(c);
  }
  if(!MotorBench::allowed(e.a,e.b,direct,comp)){(*serverStorage).send(400,"text/plain","PWM compensado: I=0 o >=25%, D=0 o >=20%; max 60%");return;}
  uint32_t duration=MotorBench::LOC_TEST_MS;
  if(ground&&action==1&&!motorArg("duration_ms",MotorBench::GROUND_MIN_MS,MotorBench::GROUND_MAX_MS,duration)){(*serverStorage).send(400,"text/plain","B01: duracion 1000-12000 ms");return;}
  if(maneuver&&(action==2||!motorArg("duration_ms",MotorBench::MANEUVER_MIN_MS,MotorBench::MANEUVER_MAX_MS,duration)||!e.a||!e.b||e.reverseA!=e.reverseB)){(*serverStorage).send(400,"text/plain","Maniobra: giro opuesto, duracion 100-3000 ms; sin actualizacion");return;}
  uint32_t id=0;
  if(action==1){uint32_t step,interval,hold=200,guard;
    if(!motorArg("start_guard",1,UINT32_MAX,guard)||guard!=locStartGuard){(*serverStorage).send(409,"text/plain","Armado caducado; confirma de nuevo");return;}
    if((*serverStorage).arg("arm")!="1"||!motorArg("step",1,10,step)||!motorArg("interval",20,100,interval)){(*serverStorage).send(400,"text/plain","Armado o rampa invalidos");return;}
    if(comp&&!motorArg("hold",100,400,hold)){(*serverStorage).send(400,"text/plain","Duracion boost invalida");return;}
    if(motorBlocked()||MotorBench::active.load()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Ocupado");return;}
    invalidateLocStart();id=esp_random();if(!id)id=1;
    if(!MotorBench::startLoc(id,e.a,e.b,e.reverseA,e.reverseB,direct,MotorModel::counts(float(step)),interval,comp,hold,duration,maneuver,nullptr,40,1,false,false,false,nullptr,0,0,nullptr,ground)){(*serverStorage).send(409,"text/plain","Locomocion no disponible");return;}
    navLease.release();
  }else if(action==2){
    if(motorBlocked()||!motorArg("id",1,UINT32_MAX,id)||!MotorBench::updateLoc(id,e.a,e.b,e.reverseA,e.reverseB,direct,comp)){(*serverStorage).send(409,"text/plain","Sesion no activa o modo incorrecto");return;}
  }
  if(ground){
    const float quantized=e.a*100.0f/1023.0f;
    const float vq=e.a?GroundKinematics::SLOPE*quantized+GroundKinematics::OFFSET:0.0f;
    char b[360];snprintf(b,sizeof(b),"{\"id\":%lu,\"mode\":\"kin_ground\",\"preview_only\":%s,\"active_supported\":true,\"v_est_m_s\":%.6f,\"pwm_common_pct\":%.6f,\"pwm_counts\":%u,\"pwm_quantized_pct\":%.6f,\"v_quantized_est_m_s\":%.6f,\"omega_ref\":0,\"duration_ms\":%lu}",(unsigned long)id,action==0?"true":"false",c.v,c.pwmI,(unsigned)e.a,quantized,vq,(unsigned long)(action==0?0:duration));
    (*serverStorage).send(200,"application/json",b);return;
  }
  char b[320];snprintf(b,sizeof(b),"{\"id\":%lu,\"rpm_i\":%.4f,\"rpm_d\":%.4f,\"pwm_i\":%.4f,\"pwm_d\":%.4f,\"scale\":%.5f,\"v\":%.5f,\"w\":%.5f}",(unsigned long)id,c.rpmI,c.rpmD,c.pwmI,c.pwmD,c.scale,c.v,c.w);
  (*serverStorage).send(200,"application/json",b);
}
static void serveLocTrace(){
  if(currentMode()==RuntimeOpt::NAVIGATION||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Traza disponible al detenerse");return;}
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  uint32_t id,after;
  if(!motorArg("trace_id",0,UINT32_MAX,id)||!motorArg("after",0,UINT32_MAX,after)){(*serverStorage).send(400,"text/plain","Cursor invalido");return;}
  // Lectura pasiva: nunca renueva el watchdog.
  const auto t=MotorBench::traceBatch(id,after);const auto s=MotorBench::status();
  // Snapshot copiado bajo mutex; ninguna operación de red bajo mutex.
  char buf[2300];size_t n=snprintf(buf,sizeof(buf),"{\"id\":%lu,\"elapsed_ms\":%lu,\"ready\":%s,\"blocked\":%s,\"result\":\"%s\",\"locomotion\":%s,\"token\":%lu,\"start_guard\":%lu,\"target_a\":%u,\"target_b\":%u,\"applied_a\":%u,\"applied_b\":%u,\"trace_id\":%lu,\"first\":%lu,\"next\":%lu,\"oldest\":%lu,\"total\":%lu,\"comp\":%s,\"hold_ms\":%u,\"ramp_step\":%u,\"ramp_ms\":%u,\"duration_ms\":%lu,\"maneuver\":%s,\"rows\":[",(unsigned long)s.id,(unsigned long)s.elapsedMs,s.ready?"true":"false",motorBlocked()?"true":"false",MotorBench::labels[s.result],s.locomotion?"true":"false",(unsigned long)profileToken,(unsigned long)locStartGuard,s.targetA,s.targetB,s.appliedA,s.appliedB,(unsigned long)t.id,(unsigned long)t.first,(unsigned long)t.next,(unsigned long)t.oldest,(unsigned long)t.total,t.compensated?"true":"false",(unsigned)t.holdMs,(unsigned)t.step,(unsigned)t.interval,(unsigned long)t.durationMs,t.maneuver?"true":"false");
  if(n>=sizeof(buf)){(*serverStorage).send(500,"text/plain","Cabecera de traza demasiado larga");return;}
  for(uint32_t j=0;j<t.next-t.first;++j){const auto &r=t.rows[j];int k=snprintf(buf+n,sizeof(buf)-n,"%s[%lu,%d,%d,%d,%d,%u,%u,%u]",j?",":"",(unsigned long)r.ms,r.ti,r.td,r.ai,r.ad,r.event,r.phaseI,r.phaseD);if(k<0||size_t(k)>=sizeof(buf)-n){(*serverStorage).send(500,"text/plain","Traza demasiado larga");return;}n+=k;}
  snprintf(buf+n,sizeof(buf)-n,"]}");(*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",buf);
}

// Lee el snapshot del mismo productor de sensores (no I/O ni red bajo mutex motor).
static LineFollower::Sample lineRead(){
  RuntimeOpt::SensorInputs s{};
  uint32_t sideMs[2],sideCount[2];uint16_t sideMm[2],lastMm[3],frontMedian,frontBase;bool sideValid[2];EchoState::Status echo[3];
  portENTER_CRITICAL(&dataMux);const auto& f=shared.range[0];
  s={shared.ir,shared.irMs,shared.irCount,f.ms,f.count,f.rawMm,f.valid};echo[0]=f.echo;lastMm[0]=f.lastValidMm;frontMedian=f.medianMm;frontBase=f.baseMm;
  for(uint8_t j=0;j<2;++j){const auto& r=shared.range[j+1];sideMs[j]=r.ms;sideCount[j]=r.count;sideMm[j]=r.rawMm;sideValid[j]=r.valid;echo[j+1]=r.echo;lastMm[j+1]=r.lastValidMm;}
  portEXIT_CRITICAL(&dataMux);
  const uint32_t now=millis();const bool available=!otaBusy.load();
  auto x=RuntimeOpt::lineSample(s,now,available,irPolarity[0]==1&&irPolarity[1]==1&&irPolarity[2]==1);
  x.leftFresh=available&&sideValid[0]&&sideCount[0]&&uint32_t(now-sideMs[0])<=LineFollower::FRONT_MAX_AGE_MS;
  x.rightFresh=available&&sideValid[1]&&sideCount[1]&&uint32_t(now-sideMs[1])<=LineFollower::FRONT_MAX_AGE_MS;
  x.leftMm=sideMm[0];x.rightMm=sideMm[1];x.irAgeMs=now-s.irMs;x.frontAgeMs=now-s.frontMs;x.leftAgeMs=now-sideMs[0];x.rightAgeMs=now-sideMs[1];
  x.frontEcho=EchoState::freshStatus(echo[0],s.frontCount,x.frontAgeMs,available);
  x.leftEcho=EchoState::freshStatus(echo[1],sideCount[0],x.leftAgeMs,available);
  x.rightEcho=EchoState::freshStatus(echo[2],sideCount[1],x.rightAgeMs,available);
  x.frontLastMm=lastMm[0];x.leftLastMm=lastMm[1];x.rightLastMm=lastMm[2];x.frontSeq=s.frontCount;x.frontMedianMm=frontMedian;x.frontCbfMm=x.frontFresh&&x.frontEcho==EchoState::VALID?cbfValue(frontBase,cbfMode.load()):0;return x;
}
static LineFollower::Sample lineReadOpen(){
  return LineFollower::openSpace(lineRead());
}
static LineFollower::Sample lineReadFuzzy(){return lineRead();}
static int makeLineStatus(char* b,size_t cap,bool compact){
  const auto x=lineRead();const auto m=MotorBench::combined();const auto& st=m.status;const auto& l=m.line;
  char preview[350];int pn;
  if(compact&&st.result==MotorBench::RUNNING&&l.mode){
    const auto cmd=l.nodes.seqSeen?l.nodes.previousCommand:NodeTracker::tracking(x.irFresh?x.bits:255,NodeTracker::effectiveBase(l.nodes,l.base));
    pn=snprintf(preview,sizeof(preview),"[%u,%u]",(unsigned)cmd.left,(unsigned)cmd.right);
  }else pn=linePreviewJson(preview,sizeof(preview),x);
  if(pn<0||size_t(pn)>=sizeof(preview))return -1;
  const int n=snprintf(b,cap,"{\"id\":%lu,\"elapsed_ms\":%lu,\"ready\":%s,\"blocked\":%s,\"token\":%lu,\"start_guard\":%lu,\"result\":\"%s\",\"pattern\":\"%u%u%u\",\"ir_fresh\":%s,\"front_fresh\":%s,\"front_mm\":%u,\"centered\":%s,\"target_i\":%.2f,\"target_d\":%.2f,\"applied_i\":%.2f,\"applied_d\":%.2f,\"samples\":%lu,\"corrections\":%lu,\"line_base\":%u,\"line_mode\":%s,\"nodes\":%u,\"node_goal\":%u,\"node_phase\":\"%s\",\"last_node_ms\":%lu,\"at_node_ready\":%s,\"preview\":%s}",
    (unsigned long)st.id,(unsigned long)st.elapsedMs,st.ready?"true":"false",motorBlocked()?"true":"false",(unsigned long)profileToken,(unsigned long)locStartGuard,MotorBench::labels[st.result],(unsigned)(x.bits&1),(unsigned)((x.bits>>1)&1),(unsigned)((x.bits>>2)&1),x.irFresh?"true":"false",x.frontFresh?"true":"false",(unsigned)x.frontMm,LineFollower::canStart(x,40)?"true":"false",st.targetB*100.0/1023,st.targetA*100.0/1023,st.appliedB*100.0/1023,st.appliedA*100.0/1023,(unsigned long)l.samples,(unsigned long)l.corrections,(unsigned)l.base,l.mode?"true":"false",(unsigned)l.nodes.count,(unsigned)l.nodes.goal,NodeTracker::label(l.nodes),(unsigned long)l.nodes.lastNodeMs,NodeTracker::canStart(x,40,true)?"true":"false",preview);
  if(n<0||size_t(n)>=cap)return -1;
  const bool own=navLease.id!=0&&navLease.id==st.id;
  const uint32_t age=own&&st.result==MotorBench::RUNNING?uint32_t(millis()-navLease.last):0;
  const int extra=snprintf(b+n-1,cap-size_t(n)+1,",\"hb_count\":%lu,\"hb_gap_max\":%lu,\"hb_age\":%lu,\"hb_rejected\":%lu,\"effective_base\":%u,\"recoveries\":%u,\"recovery_ms\":%lu,\"position_uncertain\":%s,\"had_recovery\":%s,\"side_clear\":%s,\"experimental\":%s,\"entry_candidates\":%u,\"entry_confirmed\":%u,\"entry_rejected\":%u}",(unsigned long)(own?navLease.accepted:0),(unsigned long)(own?navLease.maxGap:0),(unsigned long)age,(unsigned long)(own?navLease.rejected:0),(unsigned)NodeTracker::effectiveBase(l.nodes,l.base),(unsigned)l.nodes.recoveryCount,(unsigned long)l.nodes.recoveryMs,l.nodes.positionUncertain?"true":"false",l.nodes.hadRecovery?"true":"false",(x.leftFresh&&x.rightFresh&&x.leftMm>m.sideLimit&&x.rightMm>m.sideLimit&&x.leftAgeMs<=m.usAgeLimit&&x.rightAgeMs<=m.usAgeLimit)?"true":"false",l.nodes.experimental?"true":"false",(unsigned)l.nodes.entryCandidates,(unsigned)l.nodes.entryConfirmed,(unsigned)l.nodes.entryRejected);
  if(extra<0||size_t(extra)>=cap-size_t(n)+1)return -1;
  size_t used=n-1+extra;
  const auto open=LineFollower::openSpace(x);
  const int echoLen=snprintf(b+used-1,cap-used+1,",\"us_state\":[\"%s\",\"%s\",\"%s\"],\"open_at_node_ready\":%s,\"open_centered_ready\":%s,\"open_side_clear\":%s,\"strict_side_clear\":%s,\"route_open_space\":%s,\"route_allow_side_fault\":%s,\"route_side_fault_seen\":%u,\"route_ir_only\":%s}",EchoState::label(x.frontEcho),EchoState::label(x.leftEcho),EchoState::label(x.rightEcho),NodeTracker::canStart(open,40,true)?"true":"false",NodeTracker::canStart(open,40,false)?"true":"false",NodeTracker::sideClear(open)?"true":"false",NodeTracker::sideClear(x)?"true":"false",m.missionRoute.enabled&&m.missionRoute.plan.openSpace?"true":"false",m.missionRoute.enabled&&m.missionRoute.plan.allowSideFault?"true":"false",(unsigned)m.missionRoute.sideFaultSeen,m.missionRoute.enabled&&m.missionRoute.plan.irOnly?"true":"false");
  if(echoLen<0||size_t(echoLen)>=cap-used+1)return -1;used+=echoLen-1;
  if(l.mode){const int k=snprintf(b+used-1,cap-used+1,",\"profile_slot\":%u,\"profile_rev\":%lu,\"model_mm_s\":%lu,\"entry101_ms\":%lu,\"exit101_ms\":%lu,\"front_limit_mm\":%lu,\"side_limit_mm\":%lu,\"recovery_limit\":%lu}",(unsigned)m.profileSlot,(unsigned long)m.profileRevision,(unsigned long)m.modelSpeed,(unsigned long)m.entryLimit,(unsigned long)m.exitLimit,(unsigned long)m.frontLimit,(unsigned long)m.sideLimit,(unsigned long)m.recoveryLimit);if(k<0||size_t(k)>=cap-used+1)return -1;used+=k-1;}

  if(m.missionRoute.enabled){const auto& r=m.missionRoute;const int k=snprintf(b+used-1,cap-used+1,",\"route_phase\":\"%s\",\"route_index\":%u,\"route_goal\":%u,\"route_node\":%u,\"route_heading\":%u,\"route_turns\":%u,\"route_uncertain\":%s,\"route_events\":%u,\"route_origin_confirmed\":%s,\"route_approach_settled\":%s,\"route_approach_ready\":%s,\"route_dynamic_run\":%s,\"route_hybrid\":%s,\"route_center_moving\":%s}",MissionRoute::label(r.phase),(unsigned)r.index,(unsigned)(r.plan.size-1),(unsigned)r.plan.points[r.index],(unsigned)r.heading,(unsigned)r.turns,r.uncertain?"true":"false",(unsigned)r.events,r.originConfirmed?"true":"false",r.approachSettled?"true":"false",r.approachReady?"true":"false",r.dynamicRun?"true":"false",r.plan.hybrid?"true":"false",r.centerMoving?"true":"false");if(k<0||size_t(k)>=cap-used+1)return -1;used+=k-1;}
  if(m.missionRoute.enabled&&m.missionRoute.plan.fuzzyAlpha10){const auto& r=m.missionRoute;const auto& f=r.fuzzy;int k=snprintf(b+used-1,cap-used+1,",\"fuzzy_alpha10\":%u,\"fuzzy_stop_mm\":%u,\"fuzzy_profile\":%u,\"fuzzy_requested\":%u,\"fuzzy_centroid_cm_s\":%.5f,\"fuzzy_cbf_mm\":%u,\"min_cbf_mm\":%u,\"min_raw_mm\":%u,\"obstacle_stops\":%lu,\"obstacle_clears\":%lu,\"profile_changes\":%lu,\"eval_ms\":%lu,\"reverse_ms\":%lu,\"blocked_node\":%u,\"blocked_mask\":%u,\"checkpoint\":%s,\"route_path\":[",(unsigned)r.plan.fuzzyAlpha10,(unsigned)r.plan.fuzzyStopMm,(unsigned)f.profile,(unsigned)f.requested,(double)(isfinite(f.centroid)?f.centroid:0),(unsigned)f.filteredMm,(unsigned)f.minCbfMm,(unsigned)f.minRawMm,(unsigned long)f.stops,(unsigned long)f.clears,(unsigned long)f.changes,(unsigned long)f.evalMs,(unsigned long)f.reverseMs,(unsigned)f.blockedNode,(unsigned)r.plan.blockedMask,f.checkpoint?"true":"false");if(k<0||size_t(k)>=cap-used+1)return -1;used=used-1+k;for(uint8_t i=0;i<r.plan.size;i++){k=snprintf(b+used,cap-used,"%s%u",i?",":"",(unsigned)r.plan.points[i]);if(k<0||size_t(k)>=cap-used)return -1;used+=k;}k=snprintf(b+used,cap-used,"]}");if(k!=2||used+2>=cap)return -1;used+=2;}
  // R11: compact snapshot; order I/F/D, cm, -1 denotes unavailable, never a synthetic distance.
  {const State us=snapshot();const uint32_t now=millis();float raw[3],norm[3],cbf[3];long ages[3];const char* echo[3];const uint8_t order[3]={1,0,2};
   for(uint8_t i=0;i<3;++i){const auto& q=us.range[order[i]];ages[i]=q.count?(long)(now-q.ms):-1L;const bool valid=q.count&&q.valid&&q.echo==EchoState::VALID&&ages[i]>=0&&ages[i]<=350&&!otaBusy.load();raw[i]=valid?q.rawMm/10.0f:-1.0f;norm[i]=valid?q.normMm/10.0f:-1.0f;cbf[i]=valid?cbfValue(q.baseMm,DEFAULT_CBF)/10.0f:-1.0f;echo[i]=valid?"VALID":"SIN ECO";}
   const int k=snprintf(b+used-1,cap-used+1,",\"us_ms\":%lu,\"rawUS\":[%.1f,%.1f,%.1f],\"normUS\":[%.1f,%.1f,%.1f],\"filteredUS\":[%.1f,%.1f,%.1f],\"edadUS\":[%ld,%ld,%ld],\"ecoUS\":[\"%s\",\"%s\",\"%s\"],\"cbf_mode\":1}",(unsigned long)now,raw[0],raw[1],raw[2],norm[0],norm[1],norm[2],cbf[0],cbf[1],cbf[2],ages[0],ages[1],ages[2],echo[0],echo[1],echo[2]);if(k<0||size_t(k)>=cap-used+1)return -1;used+=k-1;}
  if(compact&&st.result==MotorBench::RUNNING&&l.mode){
    const int k=snprintf(b+used-1,cap-used+1,",\"start_hb_ms\":%lu}",(unsigned long)startDiag.startToHb);return k<0||size_t(k)>=cap-used+1?-1:int(used-1+k);
  }
  const int ages=snprintf(b+used-1,cap-used+1,",\"ir_age_ms\":%lu,\"front_age_ms\":%lu}",(unsigned long)x.irAgeMs,(unsigned long)x.frontAgeMs);
  if(ages<0||size_t(ages)>=cap-used+1)return -1;used+=ages-1;
  const int tail=snprintf(b+used-1,cap-used+1,",\"mode\":\"%s\",\"trace_retained\":%s,\"start_reason\":%u,\"start_hb_ms\":%lu,\"prepare_commit_ms\":%lu}",RuntimeOpt::label(currentMode(m)),m.traceBytes?"true":"false",(unsigned)startDiag.reason,(unsigned long)startDiag.startToHb,(unsigned long)startDiag.prepareToCommit);
  return tail<0||size_t(tail)>=cap-used+1?-1:int(used-1+tail);
}
static void serveLineStatus(){
  if(navActive()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Telemetria de mision por WS");return;}
  char (&b)[5120]=(*dashboardStorage);int n=makeLineStatus(b,sizeof(b),false);
  if(n<0){(*serverStorage).send(500,"text/plain","Estado demasiado largo");return;}
  (*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",b);
}
// Mismo camino de arranque para HTTP histórico y WebSocket; mismas barreras de seguridad.
static const char* startLineCommon(uint32_t guard,uint32_t base,uint32_t ms,uint32_t goal,bool atNode,uint32_t& id,bool experimental=false){
  if(experimental&&!NodeTracker::experimentalAllowed(base))return "Modo experimental solo 40/50";
  if(guard!=locStartGuard||!guard||base>50||!LineFollower::validBase(uint8_t(base))||goal<1||goal>NodeTracker::MAX_NODES||(ms!=0&&(ms<1000||ms>60000)))return "Armado, PWM o duracion invalidos";
  if(motorBlocked()||MotorBench::active.load()||irPolarity[0]!=1||irPolarity[1]!=1||irPolarity[2]!=1)return "Ocupado o polaridad incompatible";
  if(MotorBench::combined().traceBytes)return "Exporte y libere la traza manual en Locomocion";
  const uint8_t slot=NavProfile::slotFor(base,experimental);const auto& saved=ProfileStore::slots[slot];const auto& cfg=saved.config;
  const uint16_t a=MotorModel::counts(atNode?cfg.launchD:cfg.follow2D),b=MotorModel::counts(atNode?cfg.launchI:cfg.follow2I);
  invalidateLocStart();id=esp_random();if(!id)id=1;
  if(!MotorBench::startLoc(id,a,b,true,false,true,MotorModel::counts(5),20,true,200,ms,false,lineRead,base,goal,atNode,detailedNextNav,experimental,&cfg,slot,saved.revision))return "Requiere 010 centrado o 111 si salida de nodo, frontal valido >200 mm";
  detailedNextNav=false;return nullptr;
}

static bool profileIdle(){return !motorBlocked()&&!MotorBench::active.load()&&!navGate.live(millis());}
static bool profileSlotArg(uint32_t& i){return motorArg("slot",0,NavProfile::COUNT-1,i);}
static int profileJson(char* b,size_t cap,const NavProfile::Config& cfg){
 size_t used=0;for(const auto& f:NavProfile::fields){int n=snprintf(b+used,cap-used,"%s\"%s\":%lu",used?",":"{",f.key,(unsigned long)(cfg.*f.member));if(n<0||size_t(n)>=cap-used)return -1;used+=n;}
 if(cap-used<2)return -1;b[used++]='}';b[used]=0;return int(used);
}
static void serveNavProfile(){
 uint32_t i;if(!profileIdle()){(*serverStorage).send(409,"text/plain","Detenga la mision y mantenimiento");return;}if(!profileSlotArg(i)){(*serverStorage).send(400,"text/plain","slot invalido");return;}
 if((*serverStorage).method()==HTTP_POST){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  uint32_t rev,checksum;if(!motorArg("revision",1,UINT32_MAX,rev)||rev!=ProfileStore::slots[i].revision||!motorArg("checksum",0,UINT32_MAX,checksum)||checksum!=ProfileStore::slots[i].checksum){(*serverStorage).send(409,"text/plain","Revision desactualizada; recargar perfil");return;}
  const String op=(*serverStorage).arg("op");const char* err=nullptr;
  if(op=="reload")err=ProfileStore::reload(i);
  else if(op=="apply"||op=="save"||op=="factory"){
   NavProfile::Config c=NavProfile::factory(i);
   if(op!="factory")for(const auto& f:NavProfile::fields){uint32_t v;if(!motorArg(f.key,f.lo,f.hi,v)){(*serverStorage).send(400,"text/plain",f.key);return;}c.*f.member=v;}
   err=ProfileStore::apply(i,c,op=="save"||op=="factory");
  }else{(*serverStorage).send(400,"text/plain","Operacion invalida");return;}
  if(err){(*serverStorage).send(400,"text/plain",err);return;}invalidateLocStart();
 }
 const auto& s=ProfileStore::slots[i];char* b=(*dashboardStorage);
 int n=snprintf(b,5120,"{\"schema\":%lu,\"slot\":%lu,\"revision\":%lu,\"checksum\":%lu,\"temporary\":%s,\"nvs\":%s,\"token\":%lu,\"config\":",(unsigned long)NavProfile::SCHEMA,(unsigned long)i,(unsigned long)s.revision,(unsigned long)s.checksum,ProfileStore::temporary[i]?"true":"false",ProfileStore::storageOK?"true":"false",(unsigned long)profileToken);
 int k=profileJson(b+n,5120-n-2,s.config);if(k<0){(*serverStorage).send(500,"text/plain","JSON");return;}b[n+k]='}';b[n+k+1]=0;(*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",b);
}
static void serveCalibrationLog(){
 if(!profileIdle()){(*serverStorage).send(409,"text/plain","Detenga la mision");return;}
 // Read bounded ring after stop; no writes are possible from guard while idle.
 uint32_t offset=0;if((*serverStorage).hasArg("offset")&&!motorArg("offset",0,MotorBench::CAL_LOG_CAP-1,offset)){(*serverStorage).send(400,"text/plain","offset");return;}
 MotorBench::Calibration r;if(!MotorBench::calibrationGet(offset,r)){(*serverStorage).send(200,"application/json","null");return;}char* b=(*dashboardStorage);
 int n=snprintf(b,5120,"{\"id\":%lu,\"slot\":%u,\"revision\":%lu,\"elapsed_ms\":%lu,\"goal\":%u,\"count\":%u,\"result\":\"%s\",\"corrections\":%lu,\"candidates\":%u,\"confirmed\":%u,\"rejected\":%u,\"max_entry101_ms\":%lu,\"max_exit101_ms\":%lu,\"max_departure_ms\":%lu,\"recoveries\":%u,\"config\":",(unsigned long)r.id,(unsigned)r.slot,(unsigned long)r.revision,(unsigned long)r.elapsed,(unsigned)r.goal,(unsigned)r.count,MotorBench::labels[r.result],(unsigned long)r.corrections,(unsigned)r.candidates,(unsigned)r.confirmed,(unsigned)r.rejected,(unsigned long)r.maxEntry,(unsigned long)r.maxExit,(unsigned long)r.maxDeparture,(unsigned)r.recoveries);
 int k=profileJson(b+n,5120-n-2,r.config);if(k<0){(*serverStorage).send(500,"text/plain","JSON");return;}b[n+k]='}';b[n+k+1]=0;(*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",b);
}

// Stage only while stopped. The WebSocket prepare/commit gate owns the actual start.
static void serveRouteStage(){
 if(!profileIdle()){(*serverStorage).send(409,"text/plain","Robot ocupado");return;}
 if(!calTokenOK()||(*serverStorage).arg("arm")!="1"){(*serverStorage).send(403,"text/plain","Token/armado");return;}
 uint32_t slot,guard,checksum,heading,centerOnly,left180;
 if(!motorArg("slot",0,NavProfile::COUNT-1,slot)||!motorArg("guard",1,UINT32_MAX,guard)||guard!=locStartGuard||!motorArg("checksum",0,UINT32_MAX,checksum)||checksum!=ProfileStore::slots[slot].checksum||!motorArg("heading",0,3,heading)||!motorArg("centerOnly",0,1,centerOnly)||!motorArg("left180",0,1,left180)){(*serverStorage).send(400,"text/plain","Perfil, guardia u orientacion");return;}
 MissionRoute::Plan p;p.heading=heading;p.centerOnly=centerOnly;p.left180=left180;
 for(auto flag:{"exterior","dynamic","turnTest","hybrid","pivot"})if((*serverStorage).hasArg(flag)){uint32_t v;if(!motorArg(flag,0,1,v)){(*serverStorage).send(400,"text/plain",flag);return;}if(!strcmp(flag,"exterior"))p.exterior=v;else if(!strcmp(flag,"dynamic"))p.dynamic=v;else if(!strcmp(flag,"hybrid"))p.hybrid=v;else if(!strcmp(flag,"pivot"))p.pivot=v;else p.turnTest=v;}
 if(!MotorBench::routeProfileAllowed(p,slot,ProfileStore::slots[slot].config)){(*serverStorage).send(400,"text/plain","Hibrido requiere LOW/MEDIUM/HIGH nominal; otros modos exteriores LOW");return;}
 p.openSpace=false;p.allowSideFault=false;p.irOnly=true; // unified IR policy
 const String path=(*serverStorage).arg("path");
 if(!MissionRoute::decode(p,path.c_str(),path.length())){(*serverStorage).send(400,"text/plain","Ruta invalida");return;}
 for(auto& f:MissionRoute::fields){uint32_t v;if(!(*serverStorage).hasArg(f.key)&&(!strcmp(f.key,"adtMode")||!strcmp(f.key,"adtExteriorCenter")||!strcmp(f.key,"adtStartPattern")))continue;if(!p.pivot&&!(*serverStorage).hasArg(f.key)&&(!strcmp(f.key,"pivotCoarsePWM")||!strcmp(f.key,"pivotFinePWM")||!strcmp(f.key,"pivotMax")||!strcmp(f.key,"pivotMax180")))continue;if(!motorArg(f.key,f.lo,f.hi,v)){(*serverStorage).send(400,"text/plain",f.key);return;}p.settings.*f.member=v;}
 if((*serverStorage).hasArg("fuzzyAlpha10")){uint32_t a,z,rv,bm;if(!motorArg("fuzzyAlpha10",8,12,a)||(a!=8&&a!=10&&a!=12)||!motorArg("fuzzyStopMm",120,200,z)||(z!=120&&z!=130&&z!=150&&z!=200)||!motorArg("reverseAllowed",0,1,rv)||!motorArg("blockedMask",0,65535,bm)||!p.irOnly||p.openSpace||p.allowSideFault||p.centerOnly||(p.turnTest&&(slot!=2||rv||z!=200||p.exterior||p.size<3))||p.settings.adtMode!=1||(rv&&(*serverStorage).arg("reverseAck")!="1")){(*serverStorage).send(400,"text/plain","Configuracion fuzzy invalida");return;}p.fuzzyAlpha10=a;p.fuzzyStopMm=z;p.reverseAllowed=rv;p.blockedMask=bm;
  // RC5 requires explicit calibration duration for any authorized reverse.
  uint32_t rc5Center=0;
  if(rv&&(!motorArg("recoveryCenterMs",200,800,rc5Center)||z!=120)){(*serverStorage).send(400,"text/plain","Retorno RC5 requiere recoveryCenterMs 200..800 y CBF 120");return;}
  p.recoveryCenterMs=uint16_t(rc5Center);for(uint8_t j=0;j<p.size;j++)if(bm&(1u<<p.points[j])){(*serverStorage).send(400,"text/plain","Ruta contiene nodo bloqueado");return;}}
 if((*serverStorage).hasArg("testCenterStop")){
  uint32_t ct=0;
  if(!p.fuzzyAlpha10||!motorArg("testCenterStop",0,1,ct)){(*serverStorage).send(400,"text/plain","Ensayo incompatible");return;}
  p.testCenterStop=ct!=0;
 }
 if((*serverStorage).hasArg("smoothFollow")){
  uint32_t sm=0;
  if(!p.fuzzyAlpha10||!motorArg("smoothFollow",0,1,sm)){(*serverStorage).send(400,"text/plain","Seguimiento incompatible");return;}
  p.smoothFollow=sm!=0;
 }
 if((*serverStorage).hasArg("resumeCheckpoint")){uint32_t prev;if(!motorArg("resumeCheckpoint",1,UINT32_MAX,prev)){(*serverStorage).send(400,"text/plain","Checkpoint invalido");return;}p.resumeCheckpoint=prev;}
 if(AMRUnified::activeModel()==AMRUnified::FactorialModel&&!MissionRoute::factorialAllowed(p,slot)){(*serverStorage).send(400,"text/plain","Modo factorial: ADT, LOW/MEDIUM/HIGH, alfa 0.8/1.0/1.2, CBF 120, retorno 500");return;}
 if(!MissionRoute::valid(p)){(*serverStorage).send(400,"text/plain","Ruta no adyacente, centrado sin calibrar o tiempos invalidos");return;}
 invalidateLocStart();uint32_t id=esp_random();if(!id)id=1;MissionRoute::staged={p,id,locStartGuard,checksum,uint8_t(slot)};
 char b[256];
 snprintf(b,sizeof(b),R"JSON({"plan_id":%lu,"guard":%lu,"turn_test":%s,"center_test":%s,"smooth":%s,"turn_i_ms":%lu,"turn_d_ms":%lu,"center_ms":%lu})JSON",
  (unsigned long)id,(unsigned long)locStartGuard,p.turnTest?"true":"false",p.testCenterStop?"true":"false",
  p.smoothFollow?"true":"false",(unsigned long)p.settings.turn90L,(unsigned long)p.settings.turn90R,(unsigned long)p.settings.hybridStopCenter);
 (*serverStorage).send(200,"application/json",b);
}
static int failureJson(char* b,size_t cap,const MissionRoute::Failure& f){
 if(!f.captured)return snprintf(b,cap,"null");
 const auto& x=f.sample;
 return snprintf(b,cap,R"JSON({"result":"%s","ms":%lu,"phase":"%s","node":%u,"heading":%u,"sample_source":"%s","cause_mask":%u,"stale_primary":"%s","lease_age_ms":%lu,"stop_origin":"%s","stop_transport":"%s","ui_ack_age_ms":%lu,"ui_hb_pending":%lu,"ui_status_age_ms":%lu,"ui_ack_rtt_ms":%lu,"ir_limit_ms":%lu,"us_limit_ms":%lu,"ir":{"pattern_bits":%u,"seq":%lu,"fresh":%s,"age_ms":%lu},"front":{"echo":"%s","fresh":%s,"age_ms":%lu,"control_mm":%u,"last_valid_mm":%u},"left":{"echo":"%s","fresh":%s,"age_ms":%lu,"control_mm":%u,"last_valid_mm":%u},"right":{"echo":"%s","fresh":%s,"age_ms":%lu,"control_mm":%u,"last_valid_mm":%u}})JSON",
 MotorBench::labels[f.result],(unsigned long)f.ms,MissionRoute::label(f.phase),(unsigned)f.node,(unsigned)f.heading,f.evaluated?"evaluated":"at_stop",(unsigned)f.causes,MissionRoute::sensorPrimary(f.causes),(unsigned long)f.leaseAgeMs,StopDiagnostics::originLabel(f.stop.origin),StopDiagnostics::transportLabel(f.stop.transport),(unsigned long)f.stop.ackAge,(unsigned long)f.stop.pending,(unsigned long)f.stop.statusAge,(unsigned long)f.stop.rtt,(unsigned long)f.irLimitMs,(unsigned long)f.usLimitMs,(unsigned)x.bits,(unsigned long)x.irSeq,x.irFresh?"true":"false",(unsigned long)x.irAgeMs,
 EchoState::label(x.frontEcho),x.frontFresh?"true":"false",(unsigned long)x.frontAgeMs,(unsigned)x.frontMm,(unsigned)x.frontLastMm,
 EchoState::label(x.leftEcho),x.leftFresh?"true":"false",(unsigned long)x.leftAgeMs,(unsigned)x.leftMm,(unsigned)x.leftLastMm,
 EchoState::label(x.rightEcho),x.rightFresh?"true":"false",(unsigned long)x.rightAgeMs,(unsigned)x.rightMm,(unsigned)x.rightLastMm);
}
static void serveRouteLog(){
 if(!profileIdle()){(*serverStorage).send(409,"text/plain","Detenga el robot");return;}
 auto m=MotorBench::combined();const auto& r=m.missionRoute;uint32_t id,offset=0;
 if(!r.enabled||!motorArg("id",1,UINT32_MAX,id)||id!=m.status.id||!motorArg("offset",0,MissionRoute::EVENT_CAP,offset)){(*serverStorage).send(400,"text/plain","Registro no disponible");return;}
 char* b=(*dashboardStorage);int n=snprintf(b,5120,"{\"id\":%lu,\"total\":%u,\"offset\":%lu,\"result\":\"%s\",\"profile_slot\":%u,\"profile_rev\":%lu,\"heading_initial\":%u,\"left180\":%s,\"center_only\":%s,\"open_space\":%s,\"settings\":{",(unsigned long)id,(unsigned)r.events,(unsigned long)offset,MotorBench::labels[m.status.result],(unsigned)m.profileSlot,(unsigned long)m.profileRevision,(unsigned)r.plan.heading,r.plan.left180?"true":"false",r.plan.centerOnly?"true":"false",r.plan.openSpace?"true":"false");
 for(auto& f:MissionRoute::fields){n+=snprintf(b+n,5120-n,"%s\"%s\":%lu",f.member==&MissionRoute::Settings::centerMs?"":",",f.key,(unsigned long)(r.plan.settings.*f.member));}
 n+=snprintf(b+n,5120-n,"},\"pivot\":%s,\"exterior\":%s,\"dynamic\":%s,\"hybrid\":%s,\"turn_test\":%s,\"origin_confirmed\":%s,\"approach_settled_pwm\":%s,\"approach_dynamic_ready\":%s,\"ir_only\":%s,\"allow_side_fault\":%s,\"side_fault_seen_mask\":%u,\"event_columns\":[\"ms\",\"code\",\"node\",\"heading\",\"pattern\",\"applied_i_counts\",\"applied_d_counts\",\"phase_i\",\"phase_d\"],\"events_truncated\":%s,\"path\":[",r.plan.pivot?"true":"false",r.plan.exterior?"true":"false",r.plan.dynamic?"true":"false",r.plan.hybrid?"true":"false",r.plan.turnTest?"true":"false",r.originConfirmed?"true":"false",r.approachSettled?"true":"false",r.approachReady?"true":"false",r.plan.irOnly?"true":"false",r.plan.allowSideFault?"true":"false",(unsigned)r.sideFaultSeen,r.eventsTruncated?"true":"false");for(uint8_t i=0;i<r.plan.size;i++)n+=snprintf(b+n,5120-n,"%s%u",i?",":"",(unsigned)r.plan.points[i]);
 const auto& u=r.steering;
 if(n<0||n>=5120){(*serverStorage).send(500,"text/plain","Registro demasiado largo");return;}
 int tail=snprintf(b+n,5120-n,R"JSON(],"center_test":%s,"steering":{"smooth":%s,"samples":%lu,"centered":%lu,"edge":%lu,"reversals":%lu,"variation_raw":%lu,"variation_out":%lu},"failure":)JSON",
   r.plan.testCenterStop?"true":"false",r.plan.smoothFollow?"true":"false",(unsigned long)u.samples,(unsigned long)u.centered,
   (unsigned long)u.edge,(unsigned long)u.reversals,(unsigned long)u.variationRaw,(unsigned long)u.variationOut);
 if(tail<0||tail>=5120-n){(*serverStorage).send(500,"text/plain","Registro demasiado largo");return;}
 n+=tail;
 if(n<0||n>=5120){(*serverStorage).send(500,"text/plain","Cabecera demasiado larga");return;}
 int fk=failureJson(b+n,5120-n,r.failure);if(fk<0||fk>=5120-n){(*serverStorage).send(500,"text/plain","Diagnostico demasiado largo");return;}n+=fk;
 n+=snprintf(b+n,5120-n,",\"events\":[");uint32_t end=offset+24;if(end>r.events)end=r.events;for(uint32_t i=offset;i<end;i++){MissionRoute::Event e;if(!MotorBench::routeEventGet(id,i,e)){(*serverStorage).send(409,"text/plain","Registro cambio");return;}int k=snprintf(b+n,5120-n,"%s[%lu,%u,%u,%u,%u,%d,%d,%u,%u]",i==offset?"":",",(unsigned long)e.ms,(unsigned)e.code,(unsigned)e.node,(unsigned)e.heading,(unsigned)e.pattern,(int)e.appliedI,(int)e.appliedD,(unsigned)e.phaseI,(unsigned)e.phaseD);if(k<0||k>=5120-n-2){(*serverStorage).send(500,"text/plain","Registro demasiado largo");return;}n+=k;}
 snprintf(b+n,5120-n,"]}");(*serverStorage).send(200,"application/json",b);
}
static void serveLineStart(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  uint32_t guard,base,ms,goal=1;
  const bool atNode=(*serverStorage).arg("at_node")=="1";
  const bool experimental=(*serverStorage).arg("experimental")=="1";
  if((*serverStorage).hasArg("experimental")&&(*serverStorage).arg("experimental")!="0"&&!experimental){(*serverStorage).send(400,"text/plain","Modo invalido");return;}
  if(((*serverStorage).hasArg("at_node")&&(*serverStorage).arg("at_node")!="0"&&!atNode)||((*serverStorage).hasArg("nodes")&&!motorArg("nodes",1,NodeTracker::MAX_NODES,goal))){(*serverStorage).send(400,"text/plain","Objetivo o salida invalidos");return;}
  if((*serverStorage).arg("arm")!="1"||!motorArg("start_guard",1,UINT32_MAX,guard)||guard!=locStartGuard||!motorArg("base",25,50,base)||!LineFollower::validBase(base)||!motorArg("duration_ms",0,60000,ms)||(ms&&ms<1000)){(*serverStorage).send(400,"text/plain","Armado, PWM o duracion invalidos");return;}
  if(navGate.live(millis())){(*serverStorage).send(409,"text/plain","Preparacion WS activa");return;}
  uint32_t id=0;const char* err=startLineCommon(guard,base,ms,goal,atNode,id,experimental);
  if(err){(*serverStorage).send(409,"text/plain",err);return;}
  navLease.release(); // arranque HTTP histórico, sin propietario WS
  char b[64];snprintf(b,sizeof(b),"{\"id\":%lu}",(unsigned long)id);(*serverStorage).send(200,"application/json",b);
}
// WS exclusivo de navegación. Las peticiones de estado no renuevan la concesión.
static void navStatus(uint8_t client){
  char (&b)[5120]=(*dashboardStorage);const uint32_t t=micros();const int n=makeLineStatus(b,sizeof(b),true);
  navEncodeTiming.observe(uint32_t(micros()-t));
  if(n>0){navBytes=n;if(navBytes>navMaxBytes)navMaxBytes=navBytes;
    const bool tracked=navActive()&&navLease.client==client;const uint32_t t0=micros();
    const bool ok=(*wsServerStorage).sendTXT(client,(uint8_t*)b,(size_t)n);
    if(tracked){navLease.net.observe(NavWire::STATUS_SEND,uint32_t(micros()-t0),uint32_t(millis()-navLease.began));if(!ok)++startDiag.sendFailed;}
  }
}
static bool navReply(uint8_t c,const char* kind,uint32_t id,uint32_t seq,int reason=-1){
  char b[128];int n=snprintf(b,sizeof(b),"{\"type\":\"%s\",\"id\":%lu,\"seq\":%lu,\"reason\":%u}",kind,(unsigned long)id,(unsigned long)seq,(unsigned)(reason<0?startDiag.reason:reason));
  if(n<=0||size_t(n)>=sizeof(b))return false;
  const bool tracked=navActive()&&navLease.matches(c,id)&&strcmp(kind,"ack")==0;const uint32_t t=micros();
  const bool ok=(*wsServerStorage).sendTXT(c,(uint8_t*)b,(size_t)n);
  if(tracked)navLease.net.observe(NavWire::ACK_SEND,uint32_t(micros()-t),uint32_t(millis()-navLease.began));return ok;
}
static void navEvent(uint8_t client,WStype_t type,uint8_t* payload,size_t length){
  if(type==WStype_DISCONNECTED){
    if(navGate.client==client){++startDiag.disconnected;startDiag.reason=12;navGate.clear();}
    if(navLease.client==client){const auto st=MotorBench::status();if(st.result==MotorBench::RUNNING&&st.id==navLease.id){++startDiag.disconnected;startDiag.reason=12;MotorBench::stop(MotorBench::LEASE_LOST);}navLease.release();}
    return;
  }
  if(type!=WStype_TEXT||otaBusy.load()||pendingProfile>=0)return;
  if(length==3&&memcmp(payload,"nav",3)==0){
    // Evitar snapshots duplicados durante una misión, incluso desde otra pestaña.
    if(observerWindow(lastAuxNav))navStatus(client);return;
  }
  uint32_t a[9]={};
  if(NavWire::args(payload,length,"hb",a,3)){
    const uint32_t rxAt=millis()-navLease.began;
    const bool diagOwner=navLease.id!=0&&(navLease.matches(client,a[1])||navLease.client==client);
    if(a[0]!=profileToken||!navLease.eligible(client,a[1],a[2])){if(diagOwner)navLease.diag.rx(rxAt,a[2],a[0]!=profileToken?NavWire::HeartbeatDiag::BAD_TOKEN:NavWire::HeartbeatDiag::BAD_OWNER_OR_SEQ);if(navLease.matches(client,a[1]))++navLease.rejected;navReply(client,"reject",a[1],a[2]);return;}
    // heartbeat() comprueba el plazo local ANTES de renovar: un paquete tardío no resucita una misión.
    if(!MotorBench::heartbeat(a[1])){navLease.diag.rx(rxAt,a[2],NavWire::HeartbeatDiag::MOTOR_REJECT);++navLease.rejected;if(!navLease.accepted)startDiag.reason=13;navReply(client,"ended",a[1],a[2]);navStatus(client);return;}
    const uint32_t now=millis();if(!navLease.accepted){++startDiag.firstHb;startDiag.startToHb=now-startDiag.startedAt;}navLease.accept(a[2],now);navLease.diag.rx(rxAt,a[2],NavWire::HeartbeatDiag::ACCEPTED);
    const bool ackOK=navReply(client,"ack",a[1],a[2]);navLease.diag.ack(millis()-navLease.began,a[2],ackOK);
    if(!ackOK){++startDiag.sendFailed;if(navLease.accepted==1)startDiag.reason=15;return;}
    if(navLease.accepted==1||uint32_t(now-navLastStatus)>=(navLease.routeMode?NavWire::Lease::ROUTE_STATUS_MS:200)){navLastStatus=now;if(navLease.routeMode)navLease.requestStatus();else navStatus(client);}return;
  }
  if(length>=2&&memcmp(payload,"hb",2)==0&&navLease.client==client&&navLease.id)navLease.diag.rx(millis()-navLease.began,0,NavWire::HeartbeatDiag::MALFORMED);
  if(NavWire::args(payload,length,"prepare",a,2)){
    const uint32_t now=millis();
    ++startDiag.prepares;
    if(navActive()){++startDiag.rejected;navReply(client,"start_rejected",0,1,3);return;}
    startDiag.reason=0;
    if(a[0]!=profileToken)startDiag.reason=1;
    else if(!a[1]||a[1]!=locStartGuard)startDiag.reason=2;
    else if(motorBlocked()||MotorBench::active.load())startDiag.reason=3;
    else if(navGate.live(now))startDiag.reason=4;
    else if(MotorBench::combined().traceBytes)startDiag.reason=14;
    if(startDiag.reason){++startDiag.rejected;navReply(client,"start_rejected",0,1);return;}
    uint32_t nonce=esp_random();if(!nonce)nonce=1;
    navGate.arm(client,a[1],nonce,now);startDiag.preparedAt=now;++startDiag.prepared;
    if(!navReply(client,"prepared",0,nonce)){++startDiag.sendFailed;startDiag.reason=10;navGate.clear();}return;
  }
  if(NavWire::args(payload,length,"route",a,4)){
    ++startDiag.commits;startDiag.reason=0;const uint32_t now=millis();const auto& p=MissionRoute::staged;uint32_t id=0;
    if(a[0]!=profileToken)startDiag.reason=1;
    else if(!p.id||a[3]!=p.id||a[1]!=p.guard||a[1]!=locStartGuard||p.slot>=NavProfile::COUNT||p.checksum!=ProfileStore::slots[p.slot].checksum)startDiag.reason=5;
    else if(!navGate.live(now))startDiag.reason=6;
    else if(!navGate.consume(client,a[1],a[2],now))startDiag.reason=7;
    else if(motorBlocked()||MotorBench::active.load()||irPolarity[0]!=1||irPolarity[1]!=1||irPolarity[2]!=1)startDiag.reason=3;
    else if(MotorBench::combined().traceBytes)startDiag.reason=14;
    else {const auto& saved=ProfileStore::slots[p.slot];const auto& cfg=saved.config;id=esp_random();if(!id)id=1;invalidateLocStart();
      if(!MotorBench::startLoc(id,MotorModel::counts(cfg.launchD),MotorModel::counts(cfg.launchI),true,false,true,MotorModel::counts(5),20,true,200,cfg.duration,false,p.plan.fuzzyAlpha10?lineReadFuzzy:p.plan.openSpace?lineReadOpen:lineRead,25,p.plan.centerOnly?1:p.plan.size-1,!p.plan.exterior,detailedNextNav,false,&cfg,p.slot,saved.revision,&p.plan,false,&ProfileStore::slots[1].config,&ProfileStore::slots[2].config,&ProfileStore::slots[3].config))startDiag.reason=9;
      else detailedNextNav=false;MissionRoute::staged.id=0;}
    if(startDiag.reason){++startDiag.rejected;navReply(client,"start_rejected",0,2);return;}
    startDiag.prepareToCommit=now-startDiag.preparedAt;startDiag.startedAt=millis();startDiag.startToHb=0;++startDiag.started;navLease.begin(client,id,millis(),true);navLastStatus=millis();
    if(!navReply(client,"started",id,a[2])){++startDiag.sendFailed;startDiag.reason=11;MotorBench::stop(MotorBench::LEASE_LOST);navLease.release();}return;
  }
  const bool profileCommit=NavWire::args(payload,length,"start",a,9);
  if(profileCommit||NavWire::args(payload,length,"start",a,8)|| (NavWire::args(payload,length,"start",a,7)&&(a[7]=0,true))){
    ++startDiag.commits;if(navActive()){++startDiag.rejected;navReply(client,"start_rejected",0,2,3);return;}uint32_t id=0;startDiag.reason=0;
    const uint32_t now=millis();
    if(a[0]!=profileToken)startDiag.reason=1;
    else if(a[7]>1||(a[7]&&!NodeTracker::experimentalAllowed(a[2]))||a[5]>1||a[2]>50||!LineFollower::validBase(a[2])||a[4]<1||a[4]>NodeTracker::MAX_NODES||(a[3]&&(a[3]<1000||a[3]>60000)))startDiag.reason=5;
    else if(profileCommit&&a[8]!=ProfileStore::slots[NavProfile::slotFor(a[2],a[7]!=0)].checksum)startDiag.reason=5;
    else if(!navGate.live(now))startDiag.reason=6;
    else if(!navGate.consume(client,a[1],a[6],now))startDiag.reason=7;
    else if(motorBlocked()||MotorBench::active.load())startDiag.reason=3;
    else if(MotorBench::combined().traceBytes)startDiag.reason=14;
    else if(!NodeTracker::canStart(lineRead(),a[2],a[5]!=0))startDiag.reason=8;
    else if(startLineCommon(a[1],a[2],a[3],a[4],a[5]!=0,id,a[7]!=0))startDiag.reason=9;
    if(startDiag.reason){++startDiag.rejected;navReply(client,"start_rejected",0,2);return;}
    startDiag.prepareToCommit=now-startDiag.preparedAt;startDiag.startedAt=millis();startDiag.startToHb=0;++startDiag.started;
    navLease.begin(client,id,millis());navLastStatus=millis();
    if(!navReply(client,"started",id,a[6])){++startDiag.sendFailed;startDiag.reason=11;MotorBench::stop(MotorBench::LEASE_LOST);navLease.release();}return;
  }
  if(NavWire::args(payload,length,"stop",a,7)&&a[0]==profileToken){
    const auto d=StopDiagnostics::decode(a[2],a[3],a[4],a[5],a[6],StopDiagnostics::WS);
    if(MotorBench::stopFromUI(a[1],d)){invalidateLocStart();navReply(client,"stopped",navLease.id,0);navStatus(client);}return;
  }
  if(NavWire::args(payload,length,"stop",a,1)&&a[0]==profileToken){
    if(MotorBench::stopFromUI(0,StopDiagnostics::decode(0,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,StopDiagnostics::WS)))invalidateLocStart();navReply(client,"stopped",navLease.id,0);navStatus(client);return;
  }
}
static void serveTraceConfig(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  if(!requireMaintenance())return;
  const String enabled=(*serverStorage).arg("enabled");if(enabled!="0"&&enabled!="1"){(*serverStorage).send(400,"text/plain","enabled invalido");return;}
  detailedNextNav=enabled=="1";invalidateLocStart();(*serverStorage).send(200,"application/json","{\"ok\":true}");
}
static void serveTraceRelease(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  if(!requireMaintenance())return;
  if(!MotorBench::releaseTrace()){(*serverStorage).send(409,"text/plain","Motores activos");return;}
  invalidateLocStart();(*serverStorage).send(200,"application/json","{\"ok\":true}");
}
// Caller owns appMutex. Capture the motor's terminal time, not the later observation time.
static void finishCommsDiag(){
 if(!navLease.diag.tracking||MotorBench::active.load())return;
 const auto m=MotorBench::combined();
 if(m.status.id!=navLease.id||m.status.result==MotorBench::RUNNING)return;
 const auto& f=m.missionRoute.failure;
 navLease.diag.finish(m.status.elapsedMs,f.captured?f.leaseAgeMs:0,millis()-navLease.began);
}
static void serveCommsLog(){
 if(MotorBench::active.load()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Detenga el robot");return;}
 uint32_t id;if(!motorArg("id",1,UINT32_MAX,id)||id!=navLease.id){(*serverStorage).send(404,"text/plain","Sesion no disponible");return;}
 finishCommsDiag();const auto& d=navLease.diag;char* b=(*dashboardStorage);
 int n=snprintf(b,5120,R"JSON({"id":%lu,"received":%lu,"denied":%lu,"malformed":%lu,"ack_sent":%lu,"ack_failed":%lu,"last_rx_ms":%lu,"last_accepted_seq":%lu,"accepted":%lu,"last_accepted_ms":%lu,"poll_gap_max_us":%lu,"poll_gap_max_at_ms":%lu,"mutex_wait_max_us":%lu,"mutex_wait_max_at_ms":%lu,"poll_count":%lu,"finished":%s,"terminal_ms":%lu,"terminal_lease_age_ms":%lu,"observed_stop_ms":%lu,"total_records":%lu,"retained_records":%lu,"columns":["ms","seq","outcome"],"outcomes":["accepted","bad_token","bad_owner_or_seq","motor_reject","malformed","ack_failed"],"records":[)JSON",
 (unsigned long)id,(unsigned long)d.received,(unsigned long)d.denied,(unsigned long)d.malformed,(unsigned long)d.ackSent,(unsigned long)d.ackFailed,(unsigned long)d.lastRxMs,(unsigned long)navLease.seq,(unsigned long)navLease.accepted,(unsigned long)(navLease.last-navLease.began),(unsigned long)d.pollGapMax,(unsigned long)d.pollGapAt,(unsigned long)d.mutexMax,(unsigned long)d.mutexAt,(unsigned long)d.polls,d.finished?"true":"false",(unsigned long)d.terminalMs,(unsigned long)d.terminalLeaseAge,(unsigned long)d.observedStopMs,(unsigned long)d.total,(unsigned long)d.count());
 if(n<0||n>=5120){(*serverStorage).send(500,"text/plain","Diagnostico demasiado largo");return;}
 for(uint32_t i=0;i<d.count();++i){const auto& e=d.at(i);int k=snprintf(b+n,5120-n,"%s[%lu,%lu,%u]",i?",":"",(unsigned long)e.ms,(unsigned long)e.seq,(unsigned)e.outcome);if(k<0||k>=5120-n-2){(*serverStorage).send(500,"text/plain","Diagnostico demasiado largo");return;}n+=k;}
 snprintf(b+n,5120-n,"]}");(*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",b);
}
static void serveRuntime(){
  if(navActive()||navGate.live(millis())||MotorBench::active.load()||otaBusy.load()){(*serverStorage).send(409,"text/plain","Monitor disponible al detenerse");return;}
  finishCommsDiag();const auto m=MotorBench::combined();const auto s=snapshot();char (&b)[5120]=(*dashboardStorage);
  int n=snprintf(b,sizeof(b),"{\"mode\":\"%s\",\"heap\":%lu,\"min_heap\":%lu,\"largest\":%lu,\"mhz\":%lu,\"trace_bytes\":%lu,\"detailed_next\":%s,\"cal_bytes\":%lu,\"nav_trace_bytes\":%lu,\"control_us_max\":%lu,\"control_gap_us\":%lu,\"control_count\":%lu,\"line_gap_us\":%lu,\"ir_gap_us\":%lu,\"json_us_max\":%lu,\"json_bytes\":%lu,\"json_bytes_max\":%lu,\"loop_us_max\":%lu,\"prepares\":%lu,\"prepared\":%lu,\"commits\":%lu,\"started\":%lu,\"first_hb\":%lu,\"rejected\":%lu,\"send_failed\":%lu,\"disconnected\":%lu,\"expired\":%lu,\"reason\":%u,\"prepare_commit_ms\":%lu,\"start_hb_ms\":%lu}",
  RuntimeOpt::label(currentMode(m)),(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getMinFreeHeap(),(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),(unsigned long)getCpuFrequencyMhz(),(unsigned long)m.traceBytes,detailedNextNav?"true":"false",(unsigned long)(calRows?sizeof(CalRow)*CAL_CAP:0),(unsigned long)sizeof(MotorBench::navTrace),(unsigned long)m.controlMaxUs,(unsigned long)m.controlGapUs,(unsigned long)m.controlCount,(unsigned long)m.lineGapUs,(unsigned long)s.maxIrGapUs,(unsigned long)navEncodeTiming.maxUs,(unsigned long)navBytes,(unsigned long)navMaxBytes,(unsigned long)loopTiming.maxUs,(unsigned long)startDiag.prepares,(unsigned long)startDiag.prepared,(unsigned long)startDiag.commits,(unsigned long)startDiag.started,(unsigned long)startDiag.firstHb,(unsigned long)startDiag.rejected,(unsigned long)startDiag.sendFailed,(unsigned long)startDiag.disconnected,(unsigned long)startDiag.expired,(unsigned)startDiag.reason,(unsigned long)startDiag.prepareToCommit,(unsigned long)startDiag.startToHb);
  if(n<0||size_t(n)>=sizeof(b)){(*serverStorage).send(500,"text/plain","Monitor demasiado largo");return;}
  const auto& net=navLease.net;
  const int k=snprintf(b+n-1,sizeof(b)-size_t(n)+1,R"JSON(,"ws_us_max":%lu,"http_us_max":%lu,"ota_us_max":%lu,"route_status_us_max":%lu,"hb_count":%lu,"hb_gap_max":%lu,"http_worker":%s,"http_busy_rejects":%lu,"session_id":%lu,"session_http_deferred":%lu,"session_ws_us_max":%lu,"session_ws_max_at_ms":%lu,"session_ack_us_max":%lu,"session_ack_max_at_ms":%lu,"session_status_us_max":%lu,"session_status_max_at_ms":%lu,"session_slow_count":%lu,"session_last_slow_op":%u,"session_last_slow_us":%lu,"session_last_slow_at_ms":%lu})JSON",
    (unsigned long)wsLoopTiming.maxUs,(unsigned long)httpLoopTiming.maxUs.load(),(unsigned long)otaLoopTiming.maxUs,(unsigned long)routeStatusTiming.maxUs,(unsigned long)navLease.accepted,(unsigned long)navLease.maxGap,httpHandle?"true":"false",(unsigned long)httpBusyRejects.load(),(unsigned long)navLease.id,(unsigned long)navLease.httpDeferred,(unsigned long)net.maxUs[0],(unsigned long)net.maxAtMs[0],(unsigned long)net.maxUs[1],(unsigned long)net.maxAtMs[1],(unsigned long)net.maxUs[2],(unsigned long)net.maxAtMs[2],(unsigned long)net.slowCount,(unsigned)net.lastSlowOp,(unsigned long)net.lastSlowUs,(unsigned long)net.lastSlowAtMs);
  if(k<0||size_t(k)>=sizeof(b)-size_t(n)+1){(*serverStorage).send(500,"text/plain","Monitor demasiado largo");return;}
  n=n-1+k;const auto& d=navLease.diag;
  const int j=snprintf(b+n-1,sizeof(b)-size_t(n)+1,R"JSON(,"session_poll_gap_us_max":%lu,"session_poll_gap_at_ms":%lu,"session_mutex_wait_us_max":%lu,"session_mutex_wait_at_ms":%lu,"session_hb_received":%lu,"session_hb_denied":%lu,"session_ack_sent":%lu,"session_ack_failed":%lu,"session_last_hb_seq":%lu,"session_terminal_ms":%lu,"session_terminal_lease_age_ms":%lu,"session_stop_observed_ms":%lu,"route_event_cap":%u})JSON",
  (unsigned long)d.pollGapMax,(unsigned long)d.pollGapAt,(unsigned long)d.mutexMax,(unsigned long)d.mutexAt,(unsigned long)d.received,(unsigned long)d.denied,(unsigned long)d.ackSent,(unsigned long)d.ackFailed,(unsigned long)navLease.seq,(unsigned long)d.terminalMs,(unsigned long)d.terminalLeaseAge,(unsigned long)d.observedStopMs,(unsigned)MissionRoute::EVENT_CAP);
  if(j<0||size_t(j)>=sizeof(b)-size_t(n)+1){(*serverStorage).send(500,"text/plain","Monitor demasiado largo");return;}(*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",b);
}
static void serveRosMode(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  if(MotorBench::active.load()||navGate.live(millis())||otaBusy.load()){(*serverStorage).send(409,"text/plain","Detenga la actividad actual");return;}
  const String enabled=(*serverStorage).arg("enabled");
  if(enabled!="0"&&enabled!="1"){(*serverStorage).send(400,"text/plain","enabled debe ser 0 o 1");return;}
  if(enabled=="1"&&(MotorBench::active.load()||navGate.live(millis())||otaBusy.load()||pendingProfile>=0||calActive.load()||irGuidedRunning||irAdcOn.load()||!fastTaskStarted)){(*serverStorage).send(409,"text/plain","Detenga la mision y calibracion");return;}
  rosRequested.store(enabled=="1");invalidateLocStart();
  (*serverStorage).send(200,"application/json","{\"ok\":true}");
}
static void serveAsset(const uint8_t* data,size_t len,const char* mime){
  if(MotorBench::active.load()||navGate.live(millis())){(*serverStorage).send(409,"text/plain","Mision activa o preparando; conserve la pestana");return;}
  // Solo recursos precomprimidos; el navegador descomprime. Nunca tratar como cadena C.
  if((*serverStorage).hasHeader("Accept-Encoding")){
    String enc=(*serverStorage).header("Accept-Encoding");enc.toLowerCase();
    bool gzipSeen=false,gzipOK=false,wildOK=false;
    for(int from=0;from<int(enc.length());){
      int end=enc.indexOf(',',from);if(end<0)end=enc.length();
      String item=enc.substring(from,end);item.trim();from=end+1;
      int sem=item.indexOf(';');String coding=sem<0?item:item.substring(0,sem);coding.trim();
      bool allowed=true;if(sem>=0){String param=item.substring(sem+1);param.trim();int eq=param.indexOf('=');if(eq>=0){String key=param.substring(0,eq);key.trim();if(key=="q")allowed=param.substring(eq+1).toFloat()>0;}}
      if(coding=="gzip"){gzipSeen=true;gzipOK=allowed;}else if(coding=="*")wildOK=allowed;
    }
    if(!(gzipSeen?gzipOK:wildOK)){(*serverStorage).send(406,"text/plain","Se requiere navegador compatible con gzip");return;}
  }
  (*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).sendHeader("Vary","Accept-Encoding");(*serverStorage).sendHeader("Content-Encoding","gzip");
  (*serverStorage).send_P(200,mime,reinterpret_cast<const char*>(data),len);
}
// Only HTTP worker calls WebServer after initialization. Parsing and receiving
// the request occurs outside appMutex. Normal handlers never hold it during a
// WS motion/prepare. STOP remains on port 80 and is serialized with start.
static void serveHttpDiag(){
 if(MotorBench::active.load()||navGate.live(millis())||otaBusy.load()){(*serverStorage).send(409,"text/plain","Diagnostico solo en reposo");return;}
 uint32_t cursor;if(!motorArg("after",0,UINT32_MAX,cursor)){(*serverStorage).send(400,"text/plain","Cursor invalido");return;}
 const uint32_t oldest=httpDiagStorage->oldest(),end=httpDiagStorage->next;
 if(cursor<oldest)cursor=oldest;if(cursor>end)cursor=end;
 char (&b)[5120]=(*dashboardStorage);int n=snprintf(b,sizeof(b),"{\"oldest\":%lu,\"total\":%lu,\"first\":%lu,\"http_loop_max_us\":%lu,\"app_loop_hold_max_us\":%lu,\"ws_max_us\":%lu,\"ota_max_us\":%lu,\"busy_rejects\":%lu,\"rows\":[",(unsigned long)oldest,(unsigned long)end,(unsigned long)cursor,(unsigned long)httpLoopTiming.maxUs.load(),(unsigned long)appLoopHoldTiming.maxUs.load(),(unsigned long)wsLoopTiming.maxUs,(unsigned long)otaLoopTiming.maxUs,(unsigned long)httpBusyRejects.load());
 if(n<0||n>=int(sizeof(b))){(*serverStorage).send(500,"text/plain","Diagnostico largo");return;}
 uint32_t i=cursor;for(;i<end&&i-cursor<24;++i){const auto& r=httpDiagStorage->at(i);int k=snprintf(b+n,sizeof(b)-n,"%s[%lu,%lu,%lu,%lu,%lu,%lu,%u,%u]",i==cursor?"":",",(unsigned long)r.serial,(unsigned long)r.tag,(unsigned long)r.atUs,(unsigned long)r.waitUs,(unsigned long)r.handlerUs,(unsigned long)r.totalUs,(unsigned)r.kind,(unsigned)r.outcome);if(k<0||k>=int(sizeof(b)-n-40)){(*serverStorage).send(500,"text/plain","Diagnostico largo");return;}n+=k;}
 snprintf(b+n,sizeof(b)-n,"],\"next\":%lu}",(unsigned long)i);(*serverStorage).sendHeader("Cache-Control","no-store");(*serverStorage).send(200,"application/json",b);
}
static void guardedHttp(const char* uri,HTTPMethod method,void (*handler)(),bool stop=false){
 const bool log=strcmp(uri,"/api/http/diag")!=0;
 const uint8_t kind=!strcmp(uri,"/api/motor/status")?HttpTimingDiag::STATUS:!strcmp(uri,"/api/motor/heartbeat")?HttpTimingDiag::HEARTBEAT:!strcmp(uri,"/api/loc/preview")?HttpTimingDiag::PREVIEW:!strcmp(uri,"/api/loc/trace")?HttpTimingDiag::TRACE:stop?HttpTimingDiag::STOP:!strcmp(uri,"/api/runtime")?HttpTimingDiag::RUNTIME:HttpTimingDiag::OTHER;
 (*serverStorage).on(uri,method,[handler,stop,log,kind](){
  const uint32_t begin=micros();uint32_t tag=0;if(log)motorArg("diag_seq",0,UINT32_MAX,tag);
  const uint32_t lockAt=micros();
  if(!appMutex||xSemaphoreTake(appMutex,stop?portMAX_DELAY:pdMS_TO_TICKS(150)+1)!=pdTRUE){const uint32_t got=micros();++httpBusyRejects;(*serverStorage).send(503,"text/plain","Comunicacion ocupada; reintente al detenerse");if(log)httpDiagStorage->push(tag,begin,got-lockAt,micros()-got,kind,1);return;}
  const uint32_t got=micros();
  if(!stop&&(navActive()||navGate.live(millis())||otaBusy.load())){
   if(navActive())++navLease.httpDeferred;
   xSemaphoreGive(appMutex);++httpBusyRejects;(*serverStorage).send(409,"text/plain","Mision WS activa; HTTP auxiliar suspendido");if(log)httpDiagStorage->push(tag,begin,got-lockAt,micros()-got,kind,2);return;
  }
  handler();const uint32_t done=micros();xSemaphoreGive(appMutex);if(log)httpDiagStorage->push(tag,begin,got-lockAt,done-got,kind,0);
 });
}
static void httpWorker(void*){
 for(;;){const uint32_t t=micros(),before=httpDiagStorage->next;(*serverStorage).handleClient();const uint32_t elapsed=micros()-t;httpDiagStorage->finish(before,elapsed);httpLoopTiming.observe(elapsed);vTaskDelay(pdMS_TO_TICKS(1)+1);}
}
static void startHttpWorker(){
 if(!networkReady||httpWorkerAttempted||!appMutex)return;
 httpWorkerAttempted=true;
 if(xTaskCreatePinnedToCore(httpWorker,"amr_http",8192,nullptr,1,&httpHandle,0)!=pdPASS){httpHandle=nullptr;Serial.println("ERROR HTTP worker; movimiento bloqueado");}
}

// Selector R10: solo en reposo, bajo el mutex original de aplicaciones.
static void serveUnifiedModel(){
  if(!calTokenOK()){(*serverStorage).send(403,"text/plain","Token invalido");return;}
  uint32_t target=0;
  if(!motorArg("model",0,AMRUnified::ModelCount-1,target)){(*serverStorage).send(400,"text/plain","Modelo invalido");return;}
  if(MotorBench::active.load()||navGate.live(millis())||motorBlocked()){
    (*serverStorage).send(409,"text/plain","Detenga toda actividad antes de cambiar modelo");return;
  }
  if(!requireMaintenance())return;
  if(target==AMRUnified::activeModel()){(*serverStorage).send(200,"application/json","{\"ok\":true,\"restart\":false}");return;}
  // No se inicia una mision como efecto del cambio. Estado de motor inactivo.
  MotorBench::earlySafe();
  invalidateLocStart();
  if(!AMRUnified::persistModel(static_cast<uint8_t>(target))){(*serverStorage).send(500,"text/plain","No se pudo guardar modelo");return;}
  (*serverStorage).send(200,"application/json","{\"ok\":true,\"restart\":true}");
  delay(180); // deja salir la respuesta HTTP; appMutex sigue adquirido
  ESP.restart();
}
static void serveUnifiedInfo(){
  char b[150];snprintf(b,sizeof(b),"{\"unified\":true,\"revision\":14,\"model\":%u,\"version\":\"%s\",\"switch\":\"restart\"}",(unsigned)AMRUnified::activeModel(),VERSION);
  (*serverStorage).send(200,"application/json",b);
}

static void startNetworkServices(){
  if(networkReady) return;
  profileToken=esp_random(); // con RF activa; token anti solicitudes cruzadas
  ArduinoOTA.setHostname(HOST); ArduinoOTA.setPort(3232); if(strlen(OTA_PASSWORD)) ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([](){
    MotorBench::stop(MotorBench::OTA_STOP);
    otaBusy.store(true); rosRequested.store(false); navGate.clear(); irAdcOn.store(false); calStop(3); pendingProfile=-1; rtcProfileRequest=0; wakeSensors();
#if defined(CONFIG_PM_ENABLE) && CONFIG_PM_ENABLE
    if(dfsActive && otaCpuLock && !otaCpuLocked) otaCpuLocked=esp_pm_lock_acquire(otaCpuLock)==ESP_OK;
#endif
  });
  ArduinoOTA.onEnd([](){releaseOtaCpu(); Serial.println("OTA OK; reinicio");});
  ArduinoOTA.onError([](ota_error_t e){ Serial.printf("OTA error %u; reiniciar si no se recupera\n",(unsigned)e); releaseOtaCpu(); otaBusy.store(false); wakeSensors(); });
  ArduinoOTA.begin();
  guardedHttp("/ui.css",HTTP_GET,[](){serveAsset(UI_STYLE_GZ,sizeof(UI_STYLE_GZ),"text/css; charset=utf-8");});
  guardedHttp("/",HTTP_GET,[](){serveAsset(AMRWeb::INDEX,sizeof(AMRWeb::INDEX),"text/html; charset=utf-8");});
  guardedHttp("/mision",HTTP_GET,[](){serveAsset(AMRWeb::INDEX,sizeof(AMRWeb::INDEX),"text/html; charset=utf-8");});
  guardedHttp("/navegacion",HTTP_GET,[](){serveAsset(AMRWeb::INDEX,sizeof(AMRWeb::INDEX),"text/html; charset=utf-8");});
  guardedHttp("/planner.js",HTTP_GET,[](){serveAsset(AMRWeb::PLANNER,sizeof(AMRWeb::PLANNER),"application/javascript; charset=utf-8");});
  guardedHttp("/data.js",HTTP_GET,[](){serveAsset(AMRWeb::DATA,sizeof(AMRWeb::DATA),"application/javascript; charset=utf-8");});
  guardedHttp("/dashboard.js",HTTP_GET,[](){serveAsset(AMRWeb::DASHBOARD,sizeof(AMRWeb::DASHBOARD),"application/javascript; charset=utf-8");});
  guardedHttp("/native.js",HTTP_GET,[](){serveAsset(AMRWeb::NATIVE,sizeof(AMRWeb::NATIVE),"application/javascript; charset=utf-8");});
  guardedHttp("/live.js",HTTP_GET,[](){serveAsset(AMRWeb::LIVE,sizeof(AMRWeb::LIVE),"application/javascript; charset=utf-8");});
  guardedHttp("/datos",HTTP_GET,serveDashboard);
  guardedHttp("/motores",HTTP_GET,[](){serveAsset(MOTOR_PAGE_GZ,sizeof(MOTOR_PAGE_GZ),"text/html; charset=utf-8");});
  guardedHttp("/locomocion",HTTP_GET,[](){serveAsset(LOC_PAGE_GZ,sizeof(LOC_PAGE_GZ),"text/html; charset=utf-8");});
  guardedHttp("/linea",HTTP_GET,[](){serveAsset(LINE_PAGE_GZ,sizeof(LINE_PAGE_GZ),"text/html; charset=utf-8");});
  guardedHttp("/api/line/status",HTTP_GET,serveLineStatus);
  guardedHttp("/api/nav/profile",HTTP_GET,serveNavProfile);guardedHttp("/api/nav/profile",HTTP_POST,serveNavProfile);
  guardedHttp("/api/nav/log",HTTP_GET,serveCalibrationLog);
  guardedHttp("/api/route/stage",HTTP_POST,serveRouteStage);
  guardedHttp("/api/route/log",HTTP_GET,serveRouteLog);
  guardedHttp("/api/line/start",HTTP_POST,serveLineStart);
  guardedHttp("/api/loc/preview",HTTP_POST,[](){serveLoc(0);});
  guardedHttp("/api/loc/start",HTTP_POST,[](){serveLoc(1);});
  guardedHttp("/api/loc/update",HTTP_POST,[](){serveLoc(2);});
  guardedHttp("/api/loc/trace",HTTP_POST,serveLocTrace);
  guardedHttp("/api/motor/status",HTTP_GET,serveMotorStatus);
  guardedHttp("/api/motor/start",HTTP_POST,serveMotorStart);
  guardedHttp("/api/motor/heartbeat",HTTP_POST,serveMotorHeartbeat);
  guardedHttp("/api/motor/stop",HTTP_POST,serveMotorStop,true);
  guardedHttp("/calibracion",HTTP_GET,[](){serveAsset(CAL_PAGE_GZ,sizeof(CAL_PAGE_GZ),"text/html; charset=utf-8");});
  guardedHttp("/api/ir/control",HTTP_POST,serveIrControl);
  guardedHttp("/api/ir/csv",HTTP_GET,serveIrCsv);
  guardedHttp("/api/cal/status",HTTP_GET,serveCalStatus);
  guardedHttp("/api/cal/start",HTTP_POST,serveCalStart);
  guardedHttp("/api/cal/cancel",HTTP_POST,serveCalCancel);
  guardedHttp("/api/cal/release",HTTP_POST,serveCalRelease);
  guardedHttp("/api/loc/release",HTTP_POST,serveTraceRelease);
  guardedHttp("/api/loc/trace_config",HTTP_POST,serveTraceConfig);
  guardedHttp("/api/runtime",HTTP_GET,serveRuntime);
  guardedHttp("/api/http/diag",HTTP_GET,serveHttpDiag);
  guardedHttp("/api/comms/log",HTTP_GET,serveCommsLog);
  guardedHttp("/api/cal/csv",HTTP_GET,serveCalCsv);
  guardedHttp("/api/energy/profile",HTTP_POST,serveProfileChange);
  guardedHttp("/api/filter/cbf",HTTP_POST,serveCbfChange);
  guardedHttp("/api/energy/tcs",HTTP_POST,serveTcsWait);
  guardedHttp("/api/telemetry",HTTP_GET,serveJson); guardedHttp("/telemetry",HTTP_GET,serveJson); guardedHttp("/status",HTTP_GET,serveJson); guardedHttp("/api",HTTP_GET,serveJson);
  // MLP: diagnostico cromatico bajo demanda, sin modificar ACI ni la navegacion.
  guardedHttp("/api/mlp",HTTP_GET,[](){
    if(MotorBench::active.load()||navGate.live(millis())||otaBusy.load()||pendingProfile>=0||calActive.load()||irGuidedRunning||irAdcOn.load()||rosRequested.load()||rosTaskRunning.load()){
      (*serverStorage).send(409,"application/json","{\"error\":\"MLP disponible solo en reposo, sin calibracion ni micro-ROS activo\"}");return;
    }
    const Color c=snapshot().color;
    const MLPObserver::Sample sample{c.r,c.g,c.b,c.c,c.count,uint32_t(millis()-c.ms),c.valid,c.sampleMode,tcsWaitApplied.load(),tcsWaitRequested.load()};
    const unsigned long heapBefore=ESP.getFreeHeap();
    const int64_t t=esp_timer_get_time();
    const auto observation=MLPObserver::evaluate(sample);
    const unsigned long elapsed=static_cast<unsigned long>(esp_timer_get_time()-t);
    const unsigned long heapAfter=ESP.getFreeHeap();
    char out[768];
    const int n=MLPObserver::format(out,sizeof(out),sample,observation,MODEL_INDEX,elapsed,heapBefore,heapAfter,ESP.getMinFreeHeap(),ESP.getSketchSize());
    if(n<0||size_t(n)>=sizeof(out)){(*serverStorage).send(500,"application/json","{\"error\":\"MLP serialization\"}");return;}
    (*serverStorage).sendHeader("Cache-Control","no-store");
    (*serverStorage).send(200,"application/json",out);
  });
  // Banco eFLL independiente: solo GET, entradas sinteticas, ninguna actuacion.
  guardedHttp("/api/fuzzy/observe",HTTP_GET,[](){
    if(MotorBench::active.load()||navGate.live(millis())||otaBusy.load()||pendingProfile>=0||calActive.load()||irGuidedRunning||irAdcOn.load()||rosRequested.load()||rosTaskRunning.load()){
      (*serverStorage).send(409,"application/json","{\"error\":\"Banco difuso disponible solo en reposo\"}");return;
    }
    uint32_t mm,a;
    if(!motorArg("mm",0,4000,mm)||!motorArg("alpha10",8,12,a)||!FuzzyObserver::valid(mm,a)){
      (*serverStorage).send(400,"application/json","{\"error\":\"Entrada invalida\"}");return;
    }
    if(!FuzzyObserver::begin()){
      (*serverStorage).send(503,"application/json","{\"error\":\"No se pudo inicializar banco eFLL; reinicie en reposo\"}");return;
    }
    const int64_t t=esp_timer_get_time();
    const float y=FuzzyObserver::evaluate(mm,(uint8_t)a);
    const unsigned long elapsed=static_cast<unsigned long>(esp_timer_get_time()-t);
    if(!isfinite(y)||y<8.055624f||y>20.320124f){(*serverStorage).send(500,"application/json","{\"error\":\"Inferencia difusa invalida\"}");return;}
    char out[384];
    const int n=FuzzyObserver::format(out,sizeof(out),mm,(uint8_t)a,MODEL_INDEX,y,elapsed);
    if(n<0||size_t(n)>=sizeof(out)){(*serverStorage).send(500,"application/json","{\"error\":\"Serializacion difusa\"}");return;}
    (*serverStorage).sendHeader("Cache-Control","no-store");
    (*serverStorage).send(200,"application/json",out);
  });
  guardedHttp("/api/boot",HTTP_GET,serveBoot);
  guardedHttp("/api/unified",HTTP_GET,serveUnifiedInfo);
  guardedHttp("/api/unified/model",HTTP_POST,serveUnifiedModel);
  guardedHttp("/api/ros",HTTP_POST,serveRosMode);
  static const char* headers[]={"Accept-Encoding"};(*serverStorage).collectHeaders(headers,1);
  (*serverStorage).begin();
  (*wsServerStorage).begin(); (*wsServerStorage).onEvent(wsEvent);
  // Application HB/ACK and the independent 500 ms motor watchdog are authoritative.
  // Remove duplicate periodic protocol pings from the critical path.
  (*wsServerStorage).disableHeartbeat();
  networkReady=true; apReadyMs=millis();
  Serial.printf("AMR %s AP=%s IP=%s CPU=%lu MHz\n",VERSION,AP_SSID,WiFi.softAPIP().toString().c_str(),(unsigned long)getCpuFrequencyMhz());
}
static void startSensors(){
  if(sensorsStarted) return;
  // Los TRIG ya estan bajos desde el inicio de setup; no se alteran los pines.
  for(uint8_t i=0;i<N;++i){pinMode(ECHO[i],INPUT); pinMode(IR[i],INPUT); attachInterruptArg(ECHO[i],onEcho,(void*)(uintptr_t)i,CHANGE);}
  wireStarted=Wire.begin(SDA_PIN,SCL_PIN,I2C_HZ); Wire.setTimeOut(25);
  if(!wireStarted) Serial.println("ERROR inicio I2C");
  retryColor=micros(); nextIr=nextUs=micros();
  fastTaskStarted=xTaskCreatePinnedToCore(fastTask,"amr_fast",4096,nullptr,3,&fastHandle,1)==pdPASS;
  if(!fastTaskStarted) Serial.println("ERROR tarea sensores rapidos");
  // Si el bus no se pudo iniciar, no acceder a un controlador I2C sin inicializar.
  if(wireStarted) colorTaskStarted=xTaskCreatePinnedToCore(colorTask,"amr_color",4096,nullptr,2,&colorHandle,1)==pdPASS;
  if(!colorTaskStarted) Serial.println("ERROR tarea color");
  sensorsStarted=true;
  Serial.printf("BOOT sensores: fast=%u color=%u i2c=%u\n",(unsigned)fastTaskStarted,(unsigned)colorTaskStarted,(unsigned)wireStarted);
}
#include "MicroROS_AP.h"

// R12: allocate only for the selected controller, before starting tasks or network.
static bool reserveRuntimeMemory(){
  if(dashboardStorage && httpDiagStorage && serverStorage && wsServerStorage)return true;
  struct DashboardMemory { char bytes[5120]; };
  // A pointer to an array retains sizeof() and existing serialization bounds.
  auto* d=new(std::nothrow) DashboardMemory{};
  auto* h=new(std::nothrow) HttpTimingDiag::Ring{};
  auto* s=new(std::nothrow) WebServer(80);
  auto* w=new(std::nothrow) AmrWebSocketServer(81);
  if(!d||!h||!s||!w||!MotorBench::reserveBuffers()){
    delete d;delete h;delete s;delete w;return false;
  }
  dashboardStorage=&d->bytes;httpDiagStorage=h;serverStorage=s;wsServerStorage=w;
  return true;
}
void setup(){
  MotorBench::earlySafe(); // STBY bajo antes de configurar la red
  Serial.setTxBufferSize(2048); Serial.begin(115200);
  bootReason=esp_reset_reason();
  Serial.printf("BOOT AMR %s reset=%s (%d)\n",VERSION,resetReasonName(bootReason),(int)bootReason);
  // Mantener los disparos inactivos antes de esperar, sin iniciar adquisicion.
  for(uint8_t i=0;i<N;++i){pinMode(TRIG[i],OUTPUT); digitalWrite(TRIG[i],LOW);}
  loadEnergyProfile(); // consumir solicitud antes de cualquier reinicio preventivo
  delay(BOOT_SETTLE_MS); // pausa cooperativa; no espera activa
  // Ultima prueba software de Cold Boot: solo al encendido POWERON, no tras OTA/SW.
  if(PREVENTIVE_COLD_RESTART && bootReason==ESP_RST_POWERON){
    Serial.println("BOOT EOE: reinicio preventivo POWERON"); Serial.flush(); ESP.restart();
  }
  if(!reserveRuntimeMemory()){
    MotorBench::earlySafe();
    Serial.println("ERROR R12: RAM insuficiente; STBY bajo; sin iniciar tareas ni red");
    return;
  }
  Serial.printf("R12 RAM libre tras reservas: %lu; bloque interno mayor: %lu\n",(unsigned long)ESP.getFreeHeap(),(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  configureEnergy();
  ProfileStore::load();
  appMutex=xSemaphoreCreateMutex();if(!appMutex)Serial.println("ERROR mutex comunicaciones; movimiento bloqueado");
  if(!MotorBench::init()) Serial.println("ERROR banco de motores; STBY deshabilitado");
  apCredentialsValid=credentialsOk();
  if(apCredentialsValid){
    WiFi.persistent(false);
    for(uint8_t i=0;i<AP_INITIAL_ATTEMPTS;++i){
      if(tryStartAP()){startNetworkServices(); break;}
      if(i+1<AP_INITIAL_ATTEMPTS) delay(AP_RETRY_MS);
    }
    if(!networkReady){
      // Solo en un arranque fisico. Un reinicio por software no vuelve a
      // entrar en esta rama: evita un bucle de ESP.restart() por fallo del AP.
      if(bootReason==ESP_RST_POWERON || bootReason==ESP_RST_EXT){
        Serial.println("BOOT cinco fallos AP: un reinicio de recuperacion");
        delay(100); ESP.restart();
      }
      Serial.println("BOOT AP no disponible; reintentos espaciados en loop");
      nextApRetry=millis()+AP_BACKOFF_MS;
    }else delay(SENSOR_SETTLE_MS);
  }else Serial.println("ERROR: credenciales WiFi/OTA invalidas; red deshabilitada.");
  // Incluso sin red, iniciar percepcion tras agotar los intentos iniciales.
  startSensors();
  startHttpWorker();
}
void loop(){
  if(!appMutex){delay(20);return;}
  const uint32_t mutexStart=micros();
  if(xSemaphoreTake(appMutex,portMAX_DELAY)!=pdTRUE){delay(1);return;}
  const uint32_t appHoldStart=micros();
  navLease.diag.mutex(appHoldStart-mutexStart,millis()-navLease.began);
  if(calActive.load() && (uint32_t)(millis()-calStartMs)>=30000) calStop(4);
  irGuidedFinish();
  if(irAdcOn.load() && due(millis(),irAdcDeadline))irAdcOn.store(false);
  static uint32_t nextSerial=0;
  // Recuperacion de inicializacion sin reinicios repetidos ni tocar las tareas.
  if(!networkReady && apCredentialsValid && due(millis(),nextApRetry)){
    if(tryStartAP()) startNetworkServices();
    else nextApRetry=millis()+AP_BACKOFF_MS;
  }
  if(networkReady && fastTaskStarted && !otaBusy.load() && rosRequested.load() && !MotorBench::active.load()) MicroROS_AP::start();
  if(navGate.client>=0&&!navGate.live(millis())){++startDiag.expired;startDiag.reason=6;navGate.clear();}
  if(navLease.client>=0&&!navLease.accepted&&startDiag.reason==0){const auto m=MotorBench::status();if(m.id==navLease.id&&m.result==MotorBench::LEASE_LOST)startDiag.reason=13;}
  startHttpWorker();
  if(networkReady){const uint32_t t=micros();uint32_t a=micros();
    // OTA maintenance must wait until navigation/prepare has stopped.
    if(!MotorBench::active.load()&&!navGate.live(millis())){ArduinoOTA.handle();otaLoopTiming.observe(uint32_t(micros()-a));}
    if(!otaBusy.load()){
      auto pollWS=[](){const bool was=navActive();const uint32_t id=navLease.id,t0=micros();
        navLease.diag.poll(t0,millis()-navLease.began);
        // Existing clients only while a lease is active: do not parse a new
        // upgrade handshake in the critical window. Existing WS STOP works.
        if(MotorBench::active.load()||navGate.live(millis()))(*wsServerStorage).WebSocketsServerCore::loop();else (*wsServerStorage).loop();
        const uint32_t us=uint32_t(micros()-t0);wsLoopTiming.observe(us);
        if(navLease.id&&(navActive()||(was&&id==navLease.id)||id!=navLease.id))navLease.net.observe(NavWire::WS_POLL,us,uint32_t(millis()-navLease.began));
      };
      pollWS();
      // Send auxiliary status only just after a valid heartbeat (or at stop).
      uint8_t c;if((!navActive()||uint32_t(millis()-navLease.last)<=60)&&navLease.takeStatus(c)){a=micros();navStatus(c);routeStatusTiming.observe(uint32_t(micros()-a));}
      pollWS();
    }loopTiming.observe(uint32_t(micros()-t));}
  finishCommsDiag();
  uint32_t now=millis();
  if(pendingProfile>=0 && !otaBusy.load() && due(now,profileRestartAt)){
    rtcProfileRequest=PROFILE_MAGIC | (uint32_t)pendingProfile;
    Serial.printf("EOE: reinicio para perfil %d\n",pendingProfile);
    MotorBench::stop(MotorBench::OTA_STOP); ESP.restart();
  }
  // Comandos de un caracter; no requieren objetos String ni escrituras flash.
  if(!otaBusy.load()){
    for(uint8_t i=0;i<8 && Serial.available();++i){
      int cmd=Serial.read();
      if(cmd=='1'){serialMode=1;nextSerial=now;Serial.println("EOE: diagnostico serial ON");}
      else if(cmd=='0'){serialMode=0;Serial.println("EOE: solo eventos");}
      else if(cmd=='?'){Serial.printf("EOE perfil=%u serial=%u DFS=%s I2C=%lu Hz\n",(unsigned)ENERGY_PROFILE,(unsigned)serialMode,dfsStatus,(unsigned long)i2cActualHz.load());}
    }
  }
  if(serialMode && !otaBusy.load() && !MotorBench::active.load() && !navGate.live(now) && due(now,nextSerial)){
    nextSerial=now+500; char* b=(*dashboardStorage); makeJson(b,2400); size_t len=strlen(b);
    if(Serial.availableForWrite()>=(int)(len+1)){ Serial.write((const uint8_t*)b,len); Serial.write('\n'); }
  }
  appLoopHoldTiming.observe(uint32_t(micros()-appHoldStart));
  xSemaphoreGive(appMutex);
  delay(1); // entrega CPU a FreeRTOS, no espera activa
}

} // namespace Engine_astra
