#!/usr/bin/env python3
"""One explicitly armed B01 run. Python 3 stdlib; no ROS, sensors or ML."""
import argparse, json, math, re, sys, time
from datetime import datetime, timezone
from pathlib import Path
from urllib.request import build_opener, ProxyHandler, Request
from urllib.parse import urlencode
BASE='http://192.168.4.1'
opener=build_opener(ProxyHandler({}))
SLOPE=.006132249963; OFFSET=-.072750013287

def request(path, data=None, timeout=.35):
    r=Request(BASE+path,data=None if data is None else urlencode(data).encode(),headers={'Cache-Control':'no-cache','Connection':'close'})
    with opener.open(r,timeout=timeout) as f:
        return json.load(f)

def zero(s):
    return s.get('result')!='running' and all(s.get(k)==0 for k in ('target_a','target_b','applied_a','applied_b'))

def idle():
    s=request('/api/motor/status',timeout=1)
    if not (zero(s) and s.get('ready') is True and s.get('blocked') is False):
        raise RuntimeError('Robot no listo/inmóvil; no se arma.')
    return s

def strip_token(s):
    return {k:v for k,v in s.items() if k!='token'}

def trace(token,mid):
    rows=[]; after=0; last=None
    for _ in range(50):
        t=request('/api/loc/trace',{'token':token,'trace_id':mid,'after':after},1)
        if t['trace_id']!=mid or t['first']!=after or t['next']!=after+len(t['rows']):
            raise RuntimeError('Traza incorrecta o incompleta')
        rows.extend(t['rows']); after=t['next']; last=t
        if after==t['total']:
            return {'metadata':{k:v for k,v in strip_token(last).items() if k!='rows'},'rows':rows,'columns':['ms','target_i','target_d','applied_i','applied_d','event','phase_i','phase_d']}
        if not t['rows']: raise RuntimeError('Cursor sin progreso')
    raise RuntimeError('Traza excede limite')

def main():
    p=argparse.ArgumentParser(); p.add_argument('--v',type=float,required=True); p.add_argument('--duration-ms',type=int,required=True);p.add_argument('--label',required=True);p.add_argument('--setup',choices=['banco','suelo'],required=True);p.add_argument('--out',type=Path,default=Path('evidencias_B01'));a=p.parse_args()
    if not math.isfinite(a.v) or not SLOPE*30+OFFSET-1e-6<=a.v<=SLOPE*40+OFFSET+1e-6: p.error('v fuera del rango calibrado')
    if not 1000<=a.duration_ms<=12000 or (a.setup=='banco' and a.duration_ms!=1000): p.error('banco: 1000 ms; suelo: 1000–12000 ms')
    if not re.fullmatch(r'[A-Za-z0-9_-]{1,40}',a.label): p.error('etiqueta invalida')
    a.out.mkdir(parents=True,exist_ok=True); path=a.out/(a.label+'_'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S_%fZ')+'.json')
    s=idle(); base={'mode':'kin_ground','v':format(a.v,'.9f'),'w':'0'}
    plan=request('/api/loc/preview',dict(base,token=s['token']),1)
    expected=math.floor((max(30,min(40,(a.v-OFFSET)/SLOPE)))*1023/100+.5)
    if plan.get('active_supported') is not True or plan.get('preview_only') is not True or plan.get('pwm_counts')!=expected: raise RuntimeError('Firmware activo B01 no detectado o PWM inesperado')
    print(json.dumps(plan,indent=2)); print('ADVERTENCIA: modo manual SIN evitacion automatica, sin seguimiento de linea. Corte fisico VM accesible. Ctrl+C intenta STOP; watchdog 500 ms, parada por rueda libre.')
    print('Banco: ambas ruedas elevadas y robot estable. Suelo: corredor libre de al menos 3 m, sin personas, animales ni obstaculos. Operador junto al corte VM; no use otros controles.')
    if input('Escriba ARMAR para iniciar UN ensayo: ').strip()!='ARMAR': print('Cancelado sin movimiento'); return 1
    s=idle(); token=s['token']; mid=None; attempted=False; complete=False; err=None; hb=[]
    evidence={'label':a.label,'setup':a.setup,'created_utc':datetime.now(timezone.utc).isoformat(),'requested_v_m_s':a.v,'duration_ms':a.duration_ms,'before':strip_token(s),'preview':plan,'heartbeat':hb}
    try:
        attempted=True; t0=time.monotonic()
        reply=request('/api/loc/start',dict(base,token=token,arm=1,start_guard=s['start_guard'],step=5,interval=20,hold=200,duration_ms=a.duration_ms))
        mid=int(reply['id']); evidence['start']=reply
        if not mid or reply.get('preview_only') is not False or reply.get('pwm_counts')!=expected or reply.get('duration_ms')!=a.duration_ms: raise RuntimeError('Inicio no coincide con plan')
        print('Sesion',mid,'activa. Ctrl+C / corte VM si hay desviacion.')
        deadline=t0+a.duration_ms/1000+2
        while time.monotonic()<deadline:
            sent=time.monotonic(); ack=request('/api/motor/heartbeat',{'token':token,'id':mid},.25)
            hb.append({'sent_ms':round((sent-t0)*1000,3),'rtt_ms':round((time.monotonic()-sent)*1000,3),'complete':ack.get('complete') is True})
            if ack.get('ok') is not True: raise RuntimeError('Heartbeat no confirmado')
            if ack.get('complete') is True: complete=True; break
            time.sleep(max(0,.10-(time.monotonic()-sent)))
        if not complete: raise RuntimeError('No se confirmo fin local')
    except (Exception,KeyboardInterrupt) as e:
        err=type(e).__name__+': '+str(e); print('ABORTADO:',err,file=sys.stderr)
    finally:
        if attempted and not complete:
            try: evidence['stop']=request('/api/motor/stop',{'token':token,'mission':mid or 0},.7)
            except (Exception,KeyboardInterrupt) as e: evidence['stop_error']=str(e);print('STOP no confirmado: corte VM inmediatamente.',file=sys.stderr)
        try:
            end=request('/api/motor/status',timeout=1);evidence['after']=strip_token(end)
            evidence['stop_verified']=zero(end)
            if not zero(end): print('PARADA NO VERIFICADA: corte VM.',file=sys.stderr)
            if mid and zero(end) and end['id']==mid:
                evidence['trace']=trace(token,mid)
                evidence['regime_verified']=any(row[3]==row[4]==expected and row[6]==row[7]==3 for row in evidence['trace']['rows'])
        except (Exception,KeyboardInterrupt) as e: evidence['read_error']=str(e)
        evidence['error']=err
        evidence['electrical_pass']=bool(complete and evidence.get('stop_verified') and evidence.get('after',{}).get('id')==mid and evidence.get('after',{}).get('result')=='complete' and evidence.get('regime_verified') and not err)
        path.write_text(json.dumps(evidence,indent=2)+'\n');print('Evidencia:',path);print('Prueba electrica:', 'PASS' if evidence['electrical_pass'] else 'NO ACREDITADA');print('La velocidad fisica requiere medicion externa.')
    return 0 if evidence['electrical_pass'] else 1
if __name__=='__main__':
    try: sys.exit(main())
    except (Exception,KeyboardInterrupt) as e: print('No se inicio el ensayo:',type(e).__name__,str(e),file=sys.stderr);sys.exit(1)
