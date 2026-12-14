"""AS.07: A* and route staging only. Never sends prepare/route or motor commands."""
import argparse
import heapq
import json
import urllib.parse
import urllib.request
import urllib.error

HOST = "http://192.168.4.1"
SETTINGS = {'centerMs': 0, 'centerI': 25, 'centerD': 25, 'turn90L': 600, 'turn90R': 610, 'turn180L': 1080, 'turn180R': 1030, 'turnI': 50, 'turnD': 50, 'pauseMs': 500, 'acquireMax': 1500, 'alignMs': 100, 'alignSamples': 3, 'acquireMoveMs': 0, 'centerBoostI': 55, 'centerBoostD': 55, 'centerBoostHold': 100, 'approachMax': 2000, 'dynamicCenterMs': 0, 'dynamic90L': 0, 'dynamic90R': 0, 'dynamic180L': 0, 'dynamic180R': 0, 'hybridExitCenter': 445, 'hybridStopCenter': 742, 'hybrid90L': 600, 'hybrid90R': 610, 'hybridCorrection': 0, 'hybridCorrectionPWM': 40, 'hybridCorrectionBoost': 40, 'hybridCorrectionHold': 100, 'hybridCorrectionFinePWM': 30, 'adtMode': 1, 'adtExteriorCenter': 525, 'adtStartPattern': 2, 'pivotCoarsePWM': 40, 'pivotFinePWM': 35, 'pivotMax': 1500, 'pivotMax180': 2800}

def node(text):
    text = text.upper()
    if len(text) != 2 or text[0] not in "ABCD" or text[1] not in "1234":
        raise ValueError("Nodo invalido: " + text)
    return (ord(text[0])-65)*4+int(text[1])-1

def label(n):
    return chr(65+n//4)+str(n%4+1)

def neighbors(n):
    for d, v in enumerate((n-4,n+1,n+4,n-1)):
        if 0 <= v < 16 and (d in (0,2) or n//4 == v//4):
            yield d,v

def astar(a,b,heading=0,blocked=(), *, exterior=True):
    blocked = {frozenset(edge) for edge in blocked}
    # States include heading: ADT v1.9.6 does not support 180-degree turns.
    # For exterior start, heading must point into grid.
    inward = (a//4==3,a%4==0,a//4==0,a%4==3)
    if a == b or (exterior and not inward[heading]):
        raise ValueError("Origen/destino iguales o inicio exterior incompatible")
    h=lambda n:abs(n//4-b//4)+abs(n%4-b%4)
    q=[(h(a),0,a,heading,(a,))]; best={(a,heading):0}
    while q:
        _,g,n,hd,path=heapq.heappop(q)
        if g!=best[(n,hd)]: continue
        if n==b: return list(path)
        for d,v in neighbors(n):
            if (d-hd)%4==2 or frozenset((n,v)) in blocked: continue
            if g+1<best.get((v,d),999):
                best[(v,d)]=g+1
                heapq.heappush(q,(g+1+h(v),g+1,v,d,path+(v,)))
    raise ValueError("No hay ruta compatible con ADT")

def request(path, fields=None):
    # Disable system proxies; direct local robot connection only.
    data=None if fields is None else urllib.parse.urlencode(fields).encode()
    req=urllib.request.Request(HOST+path,data=data,headers={"Cache-Control":"no-store"})
    opener=urllib.request.build_opener(urllib.request.ProxyHandler({}))
    with opener.open(req,timeout=3) as resp:
        return json.load(resp)

def stage(path,heading=0, *, ir_confirmed=False, exterior=True):
    if ir_confirmed is not True:
        raise RuntimeError("SOLO IR requiere confirmacion explicita de pista cerrada y supervision")
    profile=request("/api/nav/profile?slot=2")
    status=request("/api/line/status")
    if profile.get("schema")!=17901 or profile.get("slot")!=2:
        raise RuntimeError("Perfil incompatible")
    if not status.get("ready") or status.get("blocked") or status.get("trace_retained") or status.get("result")=="running":
        raise RuntimeError("Robot no disponible; no se envia ruta")
    if profile.get("token")!=status.get("token"):
        raise RuntimeError("Token cambio; no se envia ruta")
    fields=dict(SETTINGS,slot=2,checksum=profile["checksum"],token=status["token"],guard=status["start_guard"],arm=1,heading=heading,path=path,centerOnly=0,left180=0,exterior=int(exterior),dynamic=0,hybrid=1,pivot=0,turnTest=0,openSpace=0,irOnly=1,irOnlyAck=1,allowSideFault=0,echoAck=1)
    result=request("/api/route/stage",fields)
    if not isinstance(result.get("plan_id"),int) or result["plan_id"]<=0 or not isinstance(result.get("guard"),int) or result["guard"]<=0:
        raise RuntimeError("Respuesta stage inesperada")
    after=request("/api/line/status")
    return {"plan_id":result["plan_id"],"guard_changed":result["guard"]!=status["start_guard"],"guard_confirmed":result["guard"]==after.get("start_guard"),"profile_revision":profile["revision"],"profile_pwm":[profile["config"]["follow2I"],profile["config"]["follow2D"]],"status_before":status["result"],"status_after":after["result"],"mission_id_unchanged":after["id"]==status["id"],"applied_i":after["applied_i"],"applied_d":after["applied_d"],"motion_command_sent":False}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("origin",nargs="?",default="D2")
    parser.add_argument("destination",nargs="?",default="A2")
    parser.add_argument("--heading",choices="NESW",default="N")
    parser.add_argument("--stage",action="store_true",help="Send route only; never start motors")
    args=parser.parse_args()
    try:
        hd="NESW".index(args.heading)
        path=astar(node(args.origin),node(args.destination),hd)
        wire="".join(format(n,"x") for n in path)
        output={"route":[label(n) for n in path],"hex":wire,"segments":len(path)-1,"distance_cm":45*(len(path)-1),"heading":args.heading,"profile":"MEDIUM","mode":"ADT / SOLO IR","stage_requested":args.stage}
        if args.stage:
            print("SOLO IR: pista cerrada, despejada, sin personas ni animales; supervision y corte fisico accesible.")
            if input("Escribe CONFIRMO para transmitir la ruta sin movimiento: ").strip() != "CONFIRMO":
                return 0
            output["stage"]=stage(wire,hd,ir_confirmed=True)
        print(json.dumps(output,indent=2))
    except urllib.error.HTTPError as e:
        print("HTTP",e.code,e.read().decode(errors="replace"));return 1
    except (ValueError,KeyError,RuntimeError,OSError) as e:
        print("ERROR:",e);return 1
    return 0

if __name__=="__main__":
    raise SystemExit(main())
