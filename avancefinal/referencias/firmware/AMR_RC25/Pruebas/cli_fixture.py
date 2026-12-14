"""Ejecuta en host los handlers de stage y log del .ino con entradas del supervisor real."""
from pathlib import Path
import sys,subprocess,json
from types import SimpleNamespace
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'Windows'))
import AS07_stage as base
import mission_v110_rc25 as cli
def fixture(folder):
    src=(here.parent/'AMR_v1_10_0/AMR_v1_10_0.ino').read_text(encoding='utf-8')
    args=src[src.index('static bool motorArg('):src.index('static void serveMotorStart(')]
    handlers=src[src.index('static void serveRouteStage('):src.index('static void serveLineStart(')]
    output=folder/'http.cpp'
    output.write_text(r'''
#include "ProfileStore.h"
#include "MotorBench.h"
#include <iostream>
#include <cassert>
#include <map>
#include <string>
int pins[64];uint32_t duty[8];bool fail=false;int64_t clockUs=0;
using String=std::string;
struct Mock{
 std::map<String,String> values;
 bool hasArg(const char* key){return values.count(key);}
 String arg(const char* key){return values[key];}
 int status=0;
 void send(int code,const char*,const char* body){
   status=code;
   if(code==200)std::cout<<body<<"\n";
   else std::cout<<"{\"status\":"<<code<<"}\n";
 }
}server;
bool profileIdle(){return true;}
bool calTokenOK(){return server.arg("token")=="12";}
uint32_t locStartGuard=9;
void invalidateLocStart(){++locStartGuard;}
uint32_t esp_random(){return 101;}
char dashboardBuffer[5120];
'''+args+handlers+r'''
int main(){
 assert(MotorBench::init());ProfileStore::load();
 std::string key,value;
 while(std::cin>>key>>value)server.values[key]=value;
 for(int k=0;k<5;++k)ProfileStore::slots[k].checksum=3;
 serveRouteStage();if(server.status!=200)return 0;
 using namespace MotorBench;
 route.enabled=true;route.plan=MissionRoute::staged.plan;routeId=st.id=99;
 missionSlot=MissionRoute::staged.slot;missionRevision=1;
 route.steering.samples=750;route.steering.centered=320;
 route.failure.captured=true;route.failure.result=ROUTE_ACQUIRE_FAIL;route.failure.phase=MissionRoute::ACQUIRE;
 st.result=ROUTE_ACQUIRE_FAIL;
 for(int i=0;i<24;i++)routeEvent(999999,70);
 server.values["id"]="99";server.values["offset"]="0";serveRouteLog();
}
''',encoding='utf-8')
    return output

def check(exe):
    def send(d):
        data=''.join(f'{k} {v}\n' for k,v in d.items())
        proc=subprocess.run([str(exe)],input=data,text=True,capture_output=True,check=True)
        return [json.loads(x) for x in proc.stdout.splitlines()]
    class Base:
        SETTINGS=base.SETTINGS
        def __init__(self):self.guard=9
        def request(self,url,fields=None):
            if 'profile?' in url:return dict(schema=17901,slot=2,token=12,checksum=3,config=dict(follow2I=35,follow2D=35))
            if url=='/api/line/status':
                return dict(ready=True,blocked=False,token=12,trace_retained=False,result='idle',applied_i=0,applied_d=0,
                            ir_fresh=True,pattern='111',start_guard=self.guard,id=0)
            assert url=='/api/route/stage'
            self.fields=fields
            r,self.log=send(fields)
            self.guard=r['guard']
            return r
    for mode in ('centro','giro','ruta'):
        for line in ('suave','original'):
            a=SimpleNamespace(vmax='MEDIUM',resume_checkpoint=0,center_ms=0,centro_paso_ms=752,giro_i_ms=610,giro_d_ms=600,
                medir_giro=mode=='giro',medir_centro=mode=='centro',linea=line,alpha=1.2,stop_mm=200,validated_stop=False,
                reverse_tested=False,reverse_test=False,auto_replan=False,return_only=False)
            bed=Base()
            route=[3,2,1,5]
            assert cli.stage(bed,route,3,set(),a,False)[0]==101
            r=bed.log
            assert r['settings']['turn90L']==610 and r['settings']['turn90R']==600 and r['settings']['hybridStopCenter']==752
            assert r['settings']['acquireMax']==(2000 if mode=='ruta' else 1500)
            if mode=='ruta':
                a.centro_paso_ms=550;a.giro_i_ms=600;a.stop_mm=120;a.validated_stop=True;a.auto_replan=True;a.reverse_tested=True;a.recovery_center_ms=500
                actual=Base();assert cli.stage(actual,route,3,set(),a,False)[0]==101
                assert actual.log['settings']['acquireMax']==2000 and actual.log['settings']['hybridStopCenter']==550
                assert actual.fields['fuzzyStopMm']==120 and actual.fields['recoveryCenterMs']==500
            assert r['steering']['samples']==750 and r['steering']['smooth']==(line=='suave') and r['path']==route
            assert r['turn_test']==(mode!='ruta') and r['center_test']==a.medir_centro
            assert r['total']==len(r['events'])==24 and r['failure']['phase']=='acquire'
            for change in (dict(smoothFollow=2),dict(guard=8),dict(testCenterStop=1,turnTest=0),dict(turnTest=1,slot=3),
                           dict(turnTest=1,reverseAllowed=1,reverseAck=1,fuzzyStopMm=120,stopAck=1,recoveryCenterMs=500)):
                assert send(dict(bed.fields,**change))[0]['status'] in (400,409)
            if mode=='ruta':continue
            spin=mode=='giro'
            result='route_turn_test_done' if spin else 'route_center_done'
            s=dict(result=result,route_phase='finished',route_node=1,route_index=2,route_heading=2 if spin else 3,route_turns=int(spin),
                   ir_fresh=True,pattern='100',applied_i=0,applied_d=0)
            r.update(result=result,events=[[0,i] for i in ([3,5,6,90,123] if spin else [3,121])])
            check=cli.measurement_done if spin else cli.center_done
            assert check(s,r,route,3)
            assert not check(dict(s,applied_i=1),r,route,3)
            r['events'].append([0,91]);assert not check(s,r,route,3)
    print('PASS RC25: supervisor -> stage C++ -> JSON log, 6 variantes, rechazo de parametros y parada de ensayo')
