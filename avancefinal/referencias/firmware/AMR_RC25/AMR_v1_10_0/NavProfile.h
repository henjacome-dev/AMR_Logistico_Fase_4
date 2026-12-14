#pragma once
#include <stdint.h>
#include <stddef.h>
#include <initializer_list>
#include <string.h>
#include "LineFollower.h"
namespace NavProfile {
constexpr uint32_t SCHEMA=17901;
constexpr uint8_t COUNT=5;
struct Config {
  uint32_t duration=15000;
  uint32_t segmentMax=15000;
  uint32_t segment=5000;
  uint32_t speedMmS=90;
  uint32_t period=10;
  uint32_t crossPeriod=10,crossRampStep=102,crossRampMs=10,exitMemory=1500;
  uint32_t rampStep=102;
  uint32_t rampMs=10;
  uint32_t confirmSamples=2;
  uint32_t confirmMs=0;
  uint32_t rearmSamples=3;
  uint32_t rearmMs=150;
  uint32_t minExit=150;
  uint32_t maxExit=1500;
  uint32_t entry101=120;
  uint32_t exit101=120;
  uint32_t gateMin=55;
  uint32_t gateMax=180;
  uint32_t trackAge=100;
  uint32_t badSamples=2;
  uint32_t lossSamples=2;
  uint32_t pauseMs=100;
  uint32_t searchMs=350;
  uint32_t recoveryMs=700;
  uint32_t maxRecoveries=2;
  uint32_t recentMs=400;
  uint32_t alignMs=100;
  uint32_t alignSamples=3;
  uint32_t recoveryPeriod=10;
  uint32_t recoveryStep=102;
  uint32_t recoveryRamp=10;
  uint32_t searchLI=0;
  uint32_t searchLD=40;
  uint32_t searchRI=35;
  uint32_t searchRD=0;
  uint32_t boostI=55;
  uint32_t boostD=35;
  uint32_t boostBothI=55;
  uint32_t boostBothD=55;
  uint32_t boostHold=200;
  uint32_t launchMs=400;
  uint32_t boostStep=102;
  uint32_t boostPeriod=20;
  uint32_t minI=25;
  uint32_t minD=20;
  uint32_t frontMm=200;
  uint32_t sideMm=200;
  uint32_t irAge=100;
  uint32_t usAge=350;
  uint32_t follow1I=25;
  uint32_t follow1D=20;
  uint32_t follow2I=25;
  uint32_t follow2D=20;
  uint32_t follow3I=25;
  uint32_t follow3D=20;
  uint32_t follow4I=25;
  uint32_t follow4D=20;
  uint32_t follow6I=25;
  uint32_t follow6D=20;
  uint32_t cross1I=25;
  uint32_t cross1D=20;
  uint32_t cross2I=25;
  uint32_t cross2D=20;
  uint32_t cross3I=25;
  uint32_t cross3D=20;
  uint32_t cross4I=25;
  uint32_t cross4D=20;
  uint32_t cross6I=25;
  uint32_t cross6D=20;
  uint32_t recover1I=25;
  uint32_t recover1D=20;
  uint32_t recover2I=25;
  uint32_t recover2D=20;
  uint32_t recover3I=25;
  uint32_t recover3D=20;
  uint32_t recover4I=25;
  uint32_t recover4D=20;
  uint32_t recover6I=25;
  uint32_t recover6D=20;
  uint32_t nodeI=25;
  uint32_t nodeD=25;
  uint32_t entryI=25;
  uint32_t entryD=25;
  uint32_t exitI=25;
  uint32_t exitD=25;
  uint32_t launchI=25;
  uint32_t launchD=25;
 };
struct Field {const char* key; uint32_t Config::*member; uint32_t lo,hi; const char* group; const char* label;};
static constexpr Field fields[]={
  {"duration",&Config::duration,0,60000,"Misión","Duración global ms (0 = sin límite)"},
  {"segmentMax",&Config::segmentMax,1000,60000,"Misión","Timeout por segmento ms"},
  {"segment",&Config::segment,500,15000,"Misión","Tiempo nominal 45 cm ms"},
  {"speedMmS",&Config::speedMmS,20,400,"Misión","Velocidad de referencia mm/s"},
  {"crossPeriod",&Config::crossPeriod,10,50,"Actuación","Control cruce ms"},
  {"crossRampStep",&Config::crossRampStep,10,102,"Actuación","Rampa cruce cuentas LEDC"},
  {"crossRampMs",&Config::crossRampMs,10,100,"Actuación","Intervalo rampa cruce ms"},
  {"exitMemory",&Config::exitMemory,50,3000,"Recuperación","Memoria de desviación en salida ms"},
  {"period",&Config::period,10,50,"Actuación","Intervalo control ms"},
  {"rampStep",&Config::rampStep,10,102,"Actuación","Paso rampa LEDC (1023=100%)"},
  {"rampMs",&Config::rampMs,10,100,"Actuación","Intervalo rampa ms"},
  {"confirmSamples",&Config::confirmSamples,2,20,"Nodo","Muestras 111"},
  {"confirmMs",&Config::confirmMs,0,500,"Nodo","Confirmación mínima ms"},
  {"rearmSamples",&Config::rearmSamples,3,30,"Nodo","Muestras rearme"},
  {"rearmMs",&Config::rearmMs,100,1000,"Nodo","Línea válida continua ms"},
  {"minExit",&Config::minExit,100,1000,"Nodo","Mínimo desde nodo ms"},
  {"maxExit",&Config::maxExit,500,3000,"Nodo","Timeout salida ms"},
  {"entry101",&Config::entry101,0,300,"101","Presupuesto entrada ms"},
  {"exit101",&Config::exit101,0,300,"101","Presupuesto salida ms"},
  {"gateMin",&Config::gateMin,20,100,"101","Inicio ventana %"},
  {"gateMax",&Config::gateMax,100,250,"101","Fin ventana %"},
  {"trackAge",&Config::trackAge,10,100,"101","Historial válido ms"},
  {"badSamples",&Config::badSamples,2,5,"101","Muestras fallo ambiguo"},
  {"lossSamples",&Config::lossSamples,2,5,"Recuperación","Muestras pérdida"},
  {"pauseMs",&Config::pauseMs,50,300,"Recuperación","Pausa ms"},
  {"searchMs",&Config::searchMs,100,500,"Recuperación","Arco máximo ms"},
  {"recoveryMs",&Config::recoveryMs,200,1200,"Recuperación","Episodio máximo ms"},
  {"maxRecoveries",&Config::maxRecoveries,0,3,"Recuperación","Búsquedas máximas"},
  {"recentMs",&Config::recentMs,50,600,"Recuperación","Memoria desviación ms"},
  {"alignMs",&Config::alignMs,50,500,"Recuperación","Alineación ms"},
  {"alignSamples",&Config::alignSamples,3,30,"Recuperación","Muestras centradas"},
  {"recoveryPeriod",&Config::recoveryPeriod,10,50,"Recuperación","Control recuperación ms"},
  {"recoveryStep",&Config::recoveryStep,10,102,"Recuperación","Paso rampa recuperación LEDC"},
  {"recoveryRamp",&Config::recoveryRamp,10,100,"Recuperación","Intervalo rampa recuperación ms"},
  {"searchLI",&Config::searchLI,0,60,"Recuperación","Arco izq I %"},
  {"searchLD",&Config::searchLD,0,60,"Recuperación","Arco izq D %"},
  {"searchRI",&Config::searchRI,0,60,"Recuperación","Arco der I %"},
  {"searchRD",&Config::searchRD,0,60,"Recuperación","Arco der D %"},
  {"boostI",&Config::boostI,25,60,"Arranque","Impulso I %"},
  {"boostD",&Config::boostD,20,60,"Arranque","Impulso D %"},
  {"boostBothI",&Config::boostBothI,25,60,"Arranque","Impulso simultáneo I %"},
  {"boostBothD",&Config::boostBothD,20,60,"Arranque","Impulso simultáneo D %"},
  {"boostHold",&Config::boostHold,100,400,"Arranque","Mantenimiento impulso ms"},
  {"launchMs",&Config::launchMs,100,500,"Arranque","Límite lanzamiento ms"},
  {"boostStep",&Config::boostStep,10,102,"Arranque","Paso impulso LEDC"},
  {"boostPeriod",&Config::boostPeriod,10,50,"Arranque","Intervalo impulso ms"},
  {"minI",&Config::minI,25,40,"Arranque","Mínimo I %"},
  {"minD",&Config::minD,20,40,"Arranque","Mínimo D %"},
  {"frontMm",&Config::frontMm,200,1000,"Seguridad","Distancia frontal mm"},
  {"sideMm",&Config::sideMm,200,1000,"Seguridad","Distancia lateral mm"},
  {"irAge",&Config::irAge,20,100,"Seguridad","Antigüedad IR ms"},
  {"usAge",&Config::usAge,200,350,"Seguridad","Antigüedad ultrasónica ms"},
  {"follow1I",&Config::follow1I,25,60,"follow","100 I %"},
  {"follow1D",&Config::follow1D,20,60,"follow","100 D %"},
  {"follow2I",&Config::follow2I,25,60,"follow","010 I %"},
  {"follow2D",&Config::follow2D,20,60,"follow","010 D %"},
  {"follow3I",&Config::follow3I,25,60,"follow","110 I %"},
  {"follow3D",&Config::follow3D,20,60,"follow","110 D %"},
  {"follow4I",&Config::follow4I,25,60,"follow","001 I %"},
  {"follow4D",&Config::follow4D,20,60,"follow","001 D %"},
  {"follow6I",&Config::follow6I,25,60,"follow","011 I %"},
  {"follow6D",&Config::follow6D,20,60,"follow","011 D %"},
  {"cross1I",&Config::cross1I,25,60,"cross","100 I %"},
  {"cross1D",&Config::cross1D,20,60,"cross","100 D %"},
  {"cross2I",&Config::cross2I,25,60,"cross","010 I %"},
  {"cross2D",&Config::cross2D,20,60,"cross","010 D %"},
  {"cross3I",&Config::cross3I,25,60,"cross","110 I %"},
  {"cross3D",&Config::cross3D,20,60,"cross","110 D %"},
  {"cross4I",&Config::cross4I,25,60,"cross","001 I %"},
  {"cross4D",&Config::cross4D,20,60,"cross","001 D %"},
  {"cross6I",&Config::cross6I,25,60,"cross","011 I %"},
  {"cross6D",&Config::cross6D,20,60,"cross","011 D %"},
  {"recover1I",&Config::recover1I,25,60,"recover","100 I %"},
  {"recover1D",&Config::recover1D,20,60,"recover","100 D %"},
  {"recover2I",&Config::recover2I,25,60,"recover","010 I %"},
  {"recover2D",&Config::recover2D,20,60,"recover","010 D %"},
  {"recover3I",&Config::recover3I,25,60,"recover","110 I %"},
  {"recover3D",&Config::recover3D,20,60,"recover","110 D %"},
  {"recover4I",&Config::recover4I,25,60,"recover","001 I %"},
  {"recover4D",&Config::recover4D,20,60,"recover","001 D %"},
  {"recover6I",&Config::recover6I,25,60,"recover","011 I %"},
  {"recover6D",&Config::recover6D,20,60,"recover","011 D %"},
  {"nodeI",&Config::nodeI,25,60,"Cruce","node I %"},
  {"nodeD",&Config::nodeD,20,60,"Cruce","node D %"},
  {"entryI",&Config::entryI,25,60,"Cruce","entry I %"},
  {"entryD",&Config::entryD,20,60,"Cruce","entry D %"},
  {"exitI",&Config::exitI,25,60,"Cruce","exit I %"},
  {"exitD",&Config::exitD,20,60,"Cruce","exit D %"},
  {"launchI",&Config::launchI,25,60,"Cruce","launch I %"},
  {"launchD",&Config::launchD,20,60,"Cruce","launch D %"},
};
inline uint8_t base(uint8_t slot){return slot==0?25:slot<=2?50:40;}
inline bool experimental(uint8_t slot){return slot==2||slot==4;}
inline uint8_t slotFor(uint8_t b,bool e){return b==25?0:b==50?(e?2:1):(e?4:3);}
inline Config legacyFactory(uint8_t slot){Config c; const auto b=base(slot); const bool e=experimental(slot);const uint8_t cross=e?(b==50?40:35):b;
 c.period=b==25?10:20;c.rampStep=b==25?102:51;c.rampMs=c.period;c.crossPeriod=c.period;c.crossRampStep=c.rampStep;c.crossRampMs=c.rampMs;c.segment=b==25?5000:b==50?1966:2613;c.speedMmS=b==25?90:b==50?229:172;c.confirmSamples=e?4:2;c.confirmMs=e?60:0;c.rearmMs=e?200:150;
 c.nodeI=c.nodeD=c.entryI=c.entryD=c.exitI=c.exitD=c.launchI=c.launchD=cross;
 auto a1=LineFollower::patternCommand(1,b), r1=LineFollower::patternCommand(1,25), x1=LineFollower::patternCommand(1,cross==35?40:cross);
 c.follow1I=a1.left;c.follow1D=a1.right;c.recover1I=r1.left;c.recover1D=r1.right;c.cross1I=x1.left-(cross==35?5:0);c.cross1D=x1.right-(cross==35?5:0);
 auto a2=LineFollower::patternCommand(2,b), r2=LineFollower::patternCommand(2,25), x2=LineFollower::patternCommand(2,cross==35?40:cross);
 c.follow2I=a2.left;c.follow2D=a2.right;c.recover2I=r2.left;c.recover2D=r2.right;c.cross2I=x2.left-(cross==35?5:0);c.cross2D=x2.right-(cross==35?5:0);
 auto a3=LineFollower::patternCommand(3,b), r3=LineFollower::patternCommand(3,25), x3=LineFollower::patternCommand(3,cross==35?40:cross);
 c.follow3I=a3.left;c.follow3D=a3.right;c.recover3I=r3.left;c.recover3D=r3.right;c.cross3I=x3.left-(cross==35?5:0);c.cross3D=x3.right-(cross==35?5:0);
 auto a4=LineFollower::patternCommand(4,b), r4=LineFollower::patternCommand(4,25), x4=LineFollower::patternCommand(4,cross==35?40:cross);
 c.follow4I=a4.left;c.follow4D=a4.right;c.recover4I=r4.left;c.recover4D=r4.right;c.cross4I=x4.left-(cross==35?5:0);c.cross4D=x4.right-(cross==35?5:0);
 auto a6=LineFollower::patternCommand(6,b), r6=LineFollower::patternCommand(6,25), x6=LineFollower::patternCommand(6,cross==35?40:cross);
 c.follow6I=a6.left;c.follow6D=a6.right;c.recover6I=r6.left;c.recover6D=r6.right;c.cross6I=x6.left-(cross==35?5:0);c.cross6D=x6.right-(cross==35?5:0);
 return c;}
inline Config factory(uint8_t slot){
 if(slot>=4){auto c=legacyFactory(4);return c;}
 Config c;
 switch(slot){
 case 0:
 c.duration=0;
 c.segmentMax=15000;
 c.segment=5000;
 c.speedMmS=90;
 c.crossPeriod=10;
 c.crossRampStep=102;
 c.crossRampMs=10;
 c.exitMemory=1500;
 c.period=10;
 c.rampStep=102;
 c.rampMs=10;
 c.confirmSamples=2;
 c.confirmMs=0;
 c.rearmSamples=3;
 c.rearmMs=150;
 c.minExit=150;
 c.maxExit=1500;
 c.entry101=120;
 c.exit101=120;
 c.gateMin=55;
 c.gateMax=180;
 c.trackAge=100;
 c.badSamples=2;
 c.lossSamples=2;
 c.pauseMs=100;
 c.searchMs=350;
 c.recoveryMs=700;
 c.maxRecoveries=2;
 c.recentMs=400;
 c.alignMs=100;
 c.alignSamples=3;
 c.recoveryPeriod=10;
 c.recoveryStep=102;
 c.recoveryRamp=10;
 c.searchLI=0;
 c.searchLD=40;
 c.searchRI=35;
 c.searchRD=0;
 c.boostI=55;
 c.boostD=35;
 c.boostBothI=55;
 c.boostBothD=55;
 c.boostHold=200;
 c.launchMs=400;
 c.boostStep=102;
 c.boostPeriod=20;
 c.minI=25;
 c.minD=20;
 c.frontMm=200;
 c.sideMm=200;
 c.irAge=100;
 c.usAge=350;
 c.follow1I=25;
 c.follow1D=40;
 c.follow2I=25;
 c.follow2D=25;
 c.follow3I=25;
 c.follow3D=35;
 c.follow4I=35;
 c.follow4D=20;
 c.follow6I=30;
 c.follow6D=20;
 c.cross1I=25;
 c.cross1D=40;
 c.cross2I=25;
 c.cross2D=25;
 c.cross3I=25;
 c.cross3D=35;
 c.cross4I=35;
 c.cross4D=20;
 c.cross6I=30;
 c.cross6D=20;
 c.recover1I=25;
 c.recover1D=40;
 c.recover2I=25;
 c.recover2D=25;
 c.recover3I=25;
 c.recover3D=35;
 c.recover4I=35;
 c.recover4D=20;
 c.recover6I=30;
 c.recover6D=20;
 c.nodeI=25;
 c.nodeD=25;
 c.entryI=25;
 c.entryD=25;
 c.exitI=25;
 c.exitD=25;
 c.launchI=25;
 c.launchD=25;
 break;
 case 1:
 c.duration=0;
 c.segmentMax=15000;
 c.segment=3667;
 c.speedMmS=123;
 c.crossPeriod=10;
 c.crossRampStep=102;
 c.crossRampMs=10;
 c.exitMemory=1500;
 c.period=10;
 c.rampStep=102;
 c.rampMs=10;
 c.confirmSamples=2;
 c.confirmMs=0;
 c.rearmSamples=3;
 c.rearmMs=150;
 c.minExit=150;
 c.maxExit=1500;
 c.entry101=120;
 c.exit101=120;
 c.gateMin=55;
 c.gateMax=180;
 c.trackAge=100;
 c.badSamples=2;
 c.lossSamples=2;
 c.pauseMs=100;
 c.searchMs=350;
 c.recoveryMs=700;
 c.maxRecoveries=2;
 c.recentMs=400;
 c.alignMs=100;
 c.alignSamples=3;
 c.recoveryPeriod=10;
 c.recoveryStep=102;
 c.recoveryRamp=10;
 c.searchLI=0;
 c.searchLD=40;
 c.searchRI=35;
 c.searchRD=0;
 c.boostI=55;
 c.boostD=35;
 c.boostBothI=55;
 c.boostBothD=55;
 c.boostHold=200;
 c.launchMs=400;
 c.boostStep=102;
 c.boostPeriod=20;
 c.minI=25;
 c.minD=20;
 c.frontMm=200;
 c.sideMm=200;
 c.irAge=100;
 c.usAge=350;
 c.follow1I=30;
 c.follow1D=45;
 c.follow2I=30;
 c.follow2D=30;
 c.follow3I=30;
 c.follow3D=40;
 c.follow4I=40;
 c.follow4D=25;
 c.follow6I=35;
 c.follow6D=25;
 c.cross1I=30;
 c.cross1D=45;
 c.cross2I=30;
 c.cross2D=30;
 c.cross3I=30;
 c.cross3D=40;
 c.cross4I=40;
 c.cross4D=25;
 c.cross6I=35;
 c.cross6D=25;
 c.recover1I=25;
 c.recover1D=40;
 c.recover2I=25;
 c.recover2D=25;
 c.recover3I=25;
 c.recover3D=35;
 c.recover4I=35;
 c.recover4D=20;
 c.recover6I=30;
 c.recover6D=20;
 c.nodeI=30;
 c.nodeD=30;
 c.entryI=30;
 c.entryD=30;
 c.exitI=30;
 c.exitD=30;
 c.launchI=30;
 c.launchD=30;
 break;
 case 2:
 c.duration=0;
 c.segmentMax=15000;
 c.segment=3000;
 c.speedMmS=150;
 c.crossPeriod=10;
 c.crossRampStep=102;
 c.crossRampMs=10;
 c.exitMemory=1500;
 c.period=10;
 c.rampStep=102;
 c.rampMs=10;
 c.confirmSamples=2;
 c.confirmMs=0;
 c.rearmSamples=3;
 c.rearmMs=150;
 c.minExit=150;
 c.maxExit=1500;
 c.entry101=120;
 c.exit101=120;
 c.gateMin=55;
 c.gateMax=180;
 c.trackAge=100;
 c.badSamples=2;
 c.lossSamples=2;
 c.pauseMs=100;
 c.searchMs=350;
 c.recoveryMs=700;
 c.maxRecoveries=2;
 c.recentMs=400;
 c.alignMs=100;
 c.alignSamples=3;
 c.recoveryPeriod=10;
 c.recoveryStep=102;
 c.recoveryRamp=10;
 c.searchLI=0;
 c.searchLD=40;
 c.searchRI=35;
 c.searchRD=0;
 c.boostI=55;
 c.boostD=35;
 c.boostBothI=55;
 c.boostBothD=55;
 c.boostHold=200;
 c.launchMs=400;
 c.boostStep=102;
 c.boostPeriod=20;
 c.minI=25;
 c.minD=20;
 c.frontMm=200;
 c.sideMm=200;
 c.irAge=100;
 c.usAge=350;
 c.follow1I=35;
 c.follow1D=50;
 c.follow2I=35;
 c.follow2D=35;
 c.follow3I=35;
 c.follow3D=45;
 c.follow4I=45;
 c.follow4D=30;
 c.follow6I=40;
 c.follow6D=30;
 c.cross1I=35;
 c.cross1D=50;
 c.cross2I=35;
 c.cross2D=35;
 c.cross3I=35;
 c.cross3D=48;
 c.cross4I=42;
 c.cross4D=30;
 c.cross6I=42;
 c.cross6D=30;
 c.recover1I=25;
 c.recover1D=40;
 c.recover2I=25;
 c.recover2D=25;
 c.recover3I=25;
 c.recover3D=35;
 c.recover4I=35;
 c.recover4D=20;
 c.recover6I=30;
 c.recover6D=20;
 c.nodeI=35;
 c.nodeD=35;
 c.entryI=35;
 c.entryD=35;
 c.exitI=35;
 c.exitD=35;
 c.launchI=35;
 c.launchD=35;
 break;
 case 3:
 c.duration=0;
 c.segmentMax=15000;
 c.segment=2333;
 c.speedMmS=193;
 c.crossPeriod=10;
 c.crossRampStep=102;
 c.crossRampMs=10;
 c.exitMemory=1500;
 c.period=10;
 c.rampStep=102;
 c.rampMs=10;
 c.confirmSamples=2;
 c.confirmMs=0;
 c.rearmSamples=3;
 c.rearmMs=150;
 c.minExit=150;
 c.maxExit=1500;
 c.entry101=120;
 c.exit101=120;
 c.gateMin=55;
 c.gateMax=180;
 c.trackAge=100;
 c.badSamples=2;
 c.lossSamples=2;
 c.pauseMs=100;
 c.searchMs=350;
 c.recoveryMs=700;
 c.maxRecoveries=2;
 c.recentMs=400;
 c.alignMs=100;
 c.alignSamples=3;
 c.recoveryPeriod=10;
 c.recoveryStep=102;
 c.recoveryRamp=10;
 c.searchLI=0;
 c.searchLD=40;
 c.searchRI=35;
 c.searchRD=0;
 c.boostI=55;
 c.boostD=35;
 c.boostBothI=55;
 c.boostBothD=55;
 c.boostHold=200;
 c.launchMs=400;
 c.boostStep=102;
 c.boostPeriod=20;
 c.minI=25;
 c.minD=20;
 c.frontMm=200;
 c.sideMm=200;
 c.irAge=100;
 c.usAge=350;
 c.follow1I=40;
 c.follow1D=55;
 c.follow2I=40;
 c.follow2D=40;
 c.follow3I=40;
 c.follow3D=50;
 c.follow4I=50;
 c.follow4D=35;
 c.follow6I=45;
 c.follow6D=35;
 c.cross1I=40;
 c.cross1D=55;
 c.cross2I=40;
 c.cross2D=40;
 c.cross3I=40;
 c.cross3D=50;
 c.cross4I=50;
 c.cross4D=35;
 c.cross6I=45;
 c.cross6D=35;
 c.recover1I=25;
 c.recover1D=40;
 c.recover2I=25;
 c.recover2D=25;
 c.recover3I=25;
 c.recover3D=35;
 c.recover4I=35;
 c.recover4D=20;
 c.recover6I=30;
 c.recover6D=20;
 c.nodeI=40;
 c.nodeD=40;
 c.entryI=40;
 c.entryD=40;
 c.exitI=40;
 c.exitD=40;
 c.launchI=40;
 c.launchD=40;
 break;
 }return c;}
inline LineFollower::Command command(const Config& c,uint8_t bits,uint8_t phase){auto a=LineFollower::patternCommand(bits,25);if(a.decision!=LineFollower::TRACK)return a;
 switch(bits){
 case 1:return {LineFollower::TRACK,uint8_t(phase==2?c.recover1I:phase==1?c.cross1I:c.follow1I),uint8_t(phase==2?c.recover1D:phase==1?c.cross1D:c.follow1D)};
 case 2:return {LineFollower::TRACK,uint8_t(phase==2?c.recover2I:phase==1?c.cross2I:c.follow2I),uint8_t(phase==2?c.recover2D:phase==1?c.cross2D:c.follow2D)};
 case 3:return {LineFollower::TRACK,uint8_t(phase==2?c.recover3I:phase==1?c.cross3I:c.follow3I),uint8_t(phase==2?c.recover3D:phase==1?c.cross3D:c.follow3D)};
 case 4:return {LineFollower::TRACK,uint8_t(phase==2?c.recover4I:phase==1?c.cross4I:c.follow4I),uint8_t(phase==2?c.recover4D:phase==1?c.cross4D:c.follow4D)};
 case 6:return {LineFollower::TRACK,uint8_t(phase==2?c.recover6I:phase==1?c.cross6I:c.follow6I),uint8_t(phase==2?c.recover6D:phase==1?c.cross6D:c.follow6D)};
 }return a;}
inline const char* validate(const Config& c){
 for(const auto& f:fields)if(c.*f.member<f.lo||c.*f.member>f.hi)return f.key;
 if(c.duration&&c.duration<1000)return "duration";
 if(c.maxExit<=c.minExit||c.maxExit<=c.rearmMs||c.maxExit<=c.rearmSamples*c.crossPeriod||c.maxExit<=c.rearmMs+c.crossPeriod)return "maxExit";
 if(c.segmentMax<=c.maxExit||c.segmentMax<=c.segment*c.gateMax/100)return "segmentMax";
 if(c.gateMin>=c.gateMax||c.recoveryMs<c.pauseMs+c.searchMs+c.alignMs||c.alignSamples*c.recoveryPeriod>=c.recoveryMs)return "recovery/ventana";
 if(c.confirmSamples*c.crossPeriod+c.confirmMs>=c.segmentMax)return "confirm";
 for(uint8_t phase=0;phase<3;++phase)for(uint8_t bits:{1,2,3,4,6}){auto a=command(c,bits,phase);if(a.left<c.minI||a.right<c.minD)return "PWM minimo matriz";}
 if(c.nodeI<c.minI||c.nodeD<c.minD||c.entryI<c.minI||c.entryD<c.minD||c.exitI<c.minI||c.exitD<c.minD||c.launchI<c.minI||c.launchD<c.minD||c.boostI<c.minI||c.boostD<c.minD||c.boostBothI<c.minI||c.boostBothD<c.minD)return "PWM minimo fase";
 if(c.searchLI>=c.searchLD||c.searchRI<=c.searchRD||(c.searchLI&&c.searchLI<c.minI)||(c.searchLD&&c.searchLD<c.minD)||(c.searchRI&&c.searchRI<c.minI)||(c.searchRD&&c.searchRD<c.minD))return "arcos";
 return nullptr;
}
struct Stored {uint32_t schema=SCHEMA,revision=1;Config config;uint32_t checksum=0;};
inline uint32_t hash(const Stored& s){uint32_t h=2166136261u;auto mix=[&](uint32_t v){for(int i=0;i<4;++i){h^=uint8_t(v>>(8*i));h*=16777619u;}};mix(s.schema);mix(s.revision);for(const auto& f:fields)mix(s.config.*f.member);return h;}
inline bool validStored(const Stored& s){return s.schema==SCHEMA&&s.revision&&s.checksum==hash(s)&&!validate(s.config);}
inline Stored fresh(uint8_t slot){Stored s;s.config=factory(slot);s.checksum=hash(s);return s;}
}
