from pathlib import Path
import argparse

ANCHOR = '   const uint8_t b=lastLine.bits;\n   if(!adtTrack(b)){'
INSERT = '''   const uint8_t b=lastLine.bits;
   // Contextual departure: 111 at a known junction is not a second node.
   // Normal ADT missions only. Keep the actual 010 acquisition requirement.
   if(b==7&&q.adtMode==1&&fuzzyMode()&&route.plan.hybrid&&
      !route.plan.turnTest&&!route.plan.centerOnly&&!route.plan.testCenterStop&&
      route.originConfirmed&&!route.uncertain&&!nodes.positionUncertain&&route.turnDeparted&&
      (route.index>0||route.plan.resumeCheckpoint)&&route.index+1<route.plan.size&&
      (route.turnDelta==1||route.turnDelta==3)){
    constexpr uint32_t junctionExitMaxMs=300;
    if(route.acquireDriving){
     if(!route.acquireMoved||route.pivotState.stablePattern!=7||
        ms-route.acquireDriveAt>=junctionExitMaxMs){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
     routeDynamicWheel(now);return;
    }
    if(route.acquireMoved){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
    if(route.seqSeen&&route.lastSeq==lastLine.irSeq)return;
    route.seqSeen=true;route.lastSeq=lastLine.irSeq;
    if(route.pivotState.stablePattern!=7){route.pivotState.stablePattern=7;route.centerRun=0;}
    if(!route.centerRun)route.centerAt=ms;if(route.centerRun<255)++route.centerRun;
    if(route.centerRun<q.alignSamples||ms-route.centerAt<q.alignMs)return;
    if(st.appliedA||st.appliedB||!routePauseReady(now,elapsed,0)){stopLocked(ROUTE_ACQUIRE_FAIL);return;}
    routeEvent(ms,90);
    const auto c=NavProfile::command(departureConfig,2,1);
    if(!routeDrive(now,routeCounts(c.right),routeCounts(c.left),true,false))return;
    route.acquireMoved=route.acquireDriving=true;route.acquireDriveAt=ms;route.centerRun=0;
    routeEvent(ms,91);return;
   }
   if(!adtTrack(b)){'''

def patch(s):
    if INSERT in s: return s
    if s.count(ANCHOR)!=1 or 'route.heading=route.targetHeading;++route.turns;routeResume(now,ms,true);return;' not in s:
        raise ValueError('MotorBench.h no coincide con Astra RC25; no se modifico.')
    return s.replace(ANCHOR,INSERT,1)

def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path.home()/'Downloads'/'AMR_RC25');p.add_argument('--check',action='store_true');a=p.parse_args()
    f=a.root/'AMR_v1_10_0'/'MotorBench.h';s=f.read_text(encoding='utf-8');t=patch(s)
    if s==t: print('Ya aplicado.');return
    if a.check: print('Compatible. No se modifico el firmware.');return
    backup=f.with_name(f.name+'.bak_contextual111')
    if backup.exists(): raise SystemExit('Ya existe respaldo; no se sobrescribira.')
    backup.write_bytes(f.read_bytes());f.write_text(t,encoding='utf-8')
    print('CORREGIDO. Compilar y cargar OTA. Respaldo:',backup)
if __name__=='__main__':main()
