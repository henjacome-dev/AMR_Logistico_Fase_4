#!/usr/bin/env python3
"""Windows native: supervised initial authorization, automatic A* restart on confirmed checkpoint."""
import argparse,csv,json,time,uuid,sys
from pathlib import Path
from datetime import datetime, timezone
import planner_v110 as graph

HB=.095; ACK_LIMIT=.35; STATUS_LIMIT=1.5; LEG_MAX=90; ORDER_MAX=240
PROFILES={'LOW':1,'MEDIUM':2,'HIGH':3}; SPEED={1:.11121749,2:.14187874,3:.17253999}

def save_json(p,obj):
    p.write_text(json.dumps(obj,indent=2,ensure_ascii=False,allow_nan=False),encoding='utf-8')

def stage(base,path,heading,blocked,args,exterior):
    slot=PROFILES[args.vmax]; p=base.request(f'/api/nav/profile?slot={slot}'); s=base.request('/api/line/status')
    if p.get('schema')!=17901 or p.get('slot')!=slot or p.get('token')!=s.get('token'):raise RuntimeError('Perfil/token incompatible')
    if [p['config']['follow2I'],p['config']['follow2D']]!=[25+5*slot]*2:raise RuntimeError('Perfil nominal incompatible')
    if not(s.get('ready') is True and s.get('blocked') is False and s.get('trace_retained') is False and s.get('result')!='running' and s.get('applied_i')==s.get('applied_d')==0 and s.get('ir_fresh') is True and s.get('pattern')==('010' if exterior else '111')):raise RuntimeError('Estado inicial no seguro')
    settings=dict(base.SETTINGS);settings['centerMs']=args.center_ms
    if not exterior and graph.direction(path[0],path[1])!=heading and not args.center_ms:raise RuntimeError('Giro desde nodo detenido requiere center-ms calibrado')
    fields=dict(settings,slot=slot,checksum=p['checksum'],token=s['token'],guard=s['start_guard'],arm=1,heading=heading,path=''.join(format(x,'x') for x in path),centerOnly=0,left180=0,exterior=int(exterior),dynamic=0,hybrid=1,pivot=0,turnTest=0,openSpace=0,irOnly=1,irOnlyAck=0,allowSideFault=0,echoAck=1,fuzzyAlpha10=round(args.alpha*10),fuzzyStopMm=args.stop_mm,stopAck=int(args.validated_stop),reverseAllowed=int(args.reverse_tested or args.reverse_test),reverseAck=int(args.reverse_tested or args.reverse_test),blockedMask=sum(1<<n for n in blocked))
    r=base.request('/api/route/stage',fields); after=base.request('/api/line/status')
    if not isinstance(r.get('plan_id'),int) or r['plan_id']<=0 or r.get('guard')==s.get('start_guard') or after.get('start_guard')!=r.get('guard') or after.get('id')!=s.get('id') or after.get('token')!=s.get('token') or after.get('applied_i')!=0 or after.get('applied_d')!=0:raise RuntimeError('Stage no conforme')
    return r['plan_id'],after

def run_leg(base,wire,websocket,path,heading,blocked,args,exterior,order_deadline,record):
    ws=None;id=0;commit=False;ended=False;token=None
    record.update(path=path,heading=heading,blocked=sorted(blocked),statuses=[],acks=0,sent=0,rtt_max_ms=0,send_gap_max_ms=0,error=None)
    try:
        if time.monotonic()>=order_deadline:raise RuntimeError('Limite total de orden')
        plan_id,s=stage(base,path,heading,blocked,args,exterior);token=s['token'];guard=s['start_guard']
        ws=websocket.create_connection('ws://192.168.4.1:81/',timeout=.8,http_proxy_host=None,suppress_origin=True)
        ws.send('nav');d=wire.read_message(ws,websocket,time.monotonic()+.8)
        if not d or d.get('id')!=s['id'] or d.get('token')!=token or d.get('start_guard')!=guard or not wire.idle(d) or d.get('pattern')!=('010' if exterior else '111'):raise RuntimeError('Estado WS previo incompatible')
        ws.settimeout(.1);ws.send(f'prepare {token} {guard}');p=wire.expect(ws,websocket,'prepared',.8);nonce=p['seq']
        if p.get('id')!=0 or not isinstance(nonce,int) or nonce<=0:raise RuntimeError('Nonce invalido')
        commit=True;ws.settimeout(.1);ws.send(f'route {token} {guard} {nonce} {plan_id}');d=wire.expect(ws,websocket,'started',.35);id=d['id']
        if not isinstance(id,int) or id<=0 or d['seq']!=nonce:raise RuntimeError('Inicio no confirmado')
        record['mission_id']=id;t0=time.monotonic();last_ack=last_status=t0;last_send=None;pending={};seq=acked=0;last_key=None
        while True:
            now=time.monotonic()
            if now>=order_deadline or now-t0>LEG_MAX:raise RuntimeError('Limite de duracion PC')
            if now-last_ack>ACK_LIMIT or (pending and now-min(pending.values())>ACK_LIMIT):raise RuntimeError('ACK timeout')
            if now-last_status>STATUS_LIMIT:raise RuntimeError('Status timeout')
            if last_send is None or now-last_send>=HB:
                seq+=1;ws.settimeout(.05);ws.send(f'hb {token} {id} {seq}');sent=time.monotonic();pending[seq]=sent;record['sent']=seq
                if last_send is not None:record['send_gap_max_ms']=max(record['send_gap_max_ms'],round((sent-last_send)*1000))
                last_send=sent
            msg=wire.read_message(ws,websocket,min(last_send+HB,time.monotonic()+.025))
            if msg is None:continue
            typ=msg.get('type');now=time.monotonic()
            if typ=='ack':
                n=msg.get('seq')
                if msg.get('id')!=id or not isinstance(n,int) or n not in pending or n<=acked:raise RuntimeError('ACK invalido')
                acked=n;last_ack=now;record['acks']+=1;record['rtt_max_ms']=max(record['rtt_max_ms'],round((now-pending[n])*1000));pending={k:v for k,v in pending.items() if k>n}
            elif typ in ('ended','stopped'):
                if msg.get('id')!=id:raise RuntimeError('Fin de otra mision')
                ended=True;record['end_type']=typ;break
            elif typ in ('reject','start_rejected'):raise RuntimeError(str(msg))
            elif 'result' in msg:
                if msg.get('id')!=id:raise RuntimeError('Estado de otra mision')
                if msg['result']=='running' and (msg.get('route_ir_only') is not True or msg.get('fuzzy_alpha10')!=round(args.alpha*10) or msg.get('fuzzy_stop_mm')!=args.stop_mm):raise RuntimeError('Politica o version inesperada')
                last_status=now;record['statuses'].append(msg)
                key=(msg.get('route_node'),msg.get('route_phase'),msg['result'],msg.get('fuzzy_profile'))
                if key!=last_key:
                    print(f'{now-t0:.2f}s',graph.label(key[0]) if isinstance(key[0],int) and 0<=key[0]<16 else '?',key[1:],flush=True);last_key=key
                if msg['result']!='running':ended=True;record['end_type']=msg['result'];break
    except KeyboardInterrupt:record['error']='Interrumpida por operador'
    except Exception as e:record['error']=str(e)
    finally:
        if ws is not None:
            if commit and not ended and id and token is not None:
                try:ws.settimeout(.05);ws.send(f'stop {token} {id} 8 4294967295 4294967295 4294967295 4294967295')
                except Exception:pass
            try:ws.close(timeout=.1)
            except Exception:pass
    if not id:raise RuntimeError(record['error'] or 'Inicio incierto; comprobar robot, no reintentar')
    # No new route until stopped, exact physical-leg ID, and durable log are confirmed.
    end=time.monotonic()+5;s=None
    while time.monotonic()<end:
        try:
            x=base.request('/api/line/status')
            if x.get('id')==id and wire.idle(x):s=x;break
        except (OSError,ValueError):pass
        time.sleep(.1)
    if s is None:raise RuntimeError('Parada no confirmada; corte fisico si necesario')
    record['final_status']=s;record['finished_pc']=time.monotonic();r=base.request(f'/api/route/log?id={id}&offset=0')
    if r.get('id')!=id or r.get('path')!=path or r.get('ir_only') is not True:raise RuntimeError('Registro no corresponde a la orden')
    for offset in range(24,r['total'],24):
        part=base.request(f'/api/route/log?id={id}&offset={offset}')
        if part.get('id')!=id or part.get('total')!=r['total']:raise RuntimeError('Registro cambio')
        r['events'].extend(part['events'])
    if len(r['events'])!=r['total'] or r.get('events_truncated') is not False:raise RuntimeError('Eventos incompletos')
    record['route_log']=r
    if record['error'] or not ended:raise RuntimeError(record['error'] or 'Fin no confirmado')
    return s

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('origin');p.add_argument('destination');p.add_argument('--heading',choices='NESW',required=True);p.add_argument('--interior',action='store_true');p.add_argument('--vmax',choices=PROFILES,default='LOW');p.add_argument('--alpha',type=float,choices=[.8,1,1.2],default=1.2);p.add_argument('--stop-mm',type=int,choices=[130,150,200],default=200);p.add_argument('--validated-stop',action='store_true');p.add_argument('--reverse-tested',action='store_true');p.add_argument('--reverse-test',action='store_true',help='Retorno experimental sin replanificacion ni reinicio');p.add_argument('--center-ms',type=int,default=0);p.add_argument('--block',nargs='*',default=[]);p.add_argument('--preview',action='store_true');p.add_argument('--out',type=Path,default=Path('evidencias_110'));a=p.parse_args()
    if not 0<=a.center_ms<=2000:p.error('center-ms fuera de 0..2000')
    if a.stop_mm<200 and not a.validated_stop and not a.preview:p.error('Validar frenado antes de habilitar umbral reducido')
    if a.reverse_test and (a.reverse_tested or a.vmax!='LOW' or a.stop_mm!=200):p.error('Prueba de retorno: solo LOW, 200 mm, sin reverse-tested')
    if a.reverse_tested and not a.center_ms and not a.preview:p.error('Se exige center-ms medido desde la pose recuperada antes de replanificar con giro')
    origin,dest=graph.node(a.origin),graph.node(a.destination);current=origin;heading='NESW'.index(a.heading);blocked={graph.node(n) for n in a.block};exterior=not a.interior
    route=graph.astar(current,dest,heading,blocked,exterior=exterior)
    print('Ruta inicial:', ' -> '.join(map(graph.label,route)), '|', a.vmax, '| alpha',a.alpha,'| stop',a.stop_mm,'mm | evaluacion 5000 ms')
    if a.preview:return 0
    import AS07_stage as base
    import B08_run as wire
    import websocket
    boot=base.request('/api/boot')
    if boot.get('version')!='1.10.0-rc1':raise RuntimeError('Version incompatible; no se inicia movimiento')
    print('Pista cerrada y supervisada, trayecto posterior despejado, pose comprobada, corte fisico accesible. No bloquear conexiones del destino. Abrir dashboard antes de iniciar. Reversa experimental:',a.reverse_tested or a.reverse_test)
    if input('Escribe ARRANCAR para autorizar la orden completa: ').strip()!='ARRANCAR':return 0
    a.out.mkdir(parents=True,exist_ok=True);order_id=uuid.uuid4().hex;started=time.monotonic();deadline=started+ORDER_MAX;legs=[];replans=0;success=False;reason='unknown';finished=started
    try:
        for _ in range(16):
            rec={};legs.append(rec);route=graph.astar(current,dest,heading,blocked,exterior=exterior)
            print('Ruta:', ' -> '.join(map(graph.label,route)),flush=True)
            s=run_leg(base,wire,websocket,route,heading,blocked,a,exterior,deadline,rec);finished=rec['finished_pc']
            if s.get('result')=='line_junction' and s.get('route_node')==dest and s.get('route_index')==len(route)-1 and s.get('route_uncertain') is False and s.get('position_uncertain') is False:
                success=True;reason='completed';break
            if a.reverse_test:
                graph.checkpoint(s,route,heading,rec['mission_id'],dest)
                reason='reverse_test_checkpoint_no_restart';break
            if not a.reverse_tested:raise RuntimeError('Retorno no autorizado; '+str(s.get('result')))
            current,heading,n=graph.checkpoint(s,route,heading,rec['mission_id'],dest)
            if n in blocked:raise RuntimeError('Bloqueo duplicado')
            blocked.add(n);exterior=False
            print('CHECKPOINT',graph.label(current),'BLOCK',graph.label(n),'A* automatico',flush=True)
            graph.astar(current,dest,heading,blocked,exterior=False);replans+=1
            # Persist each leg before authorizing the next; no manual input or new operator command.
            save_json(a.out/f'{order_id}_parcial.json',{'order_id':order_id,'legs':legs,'blocked':sorted(blocked),'replans':replans})
        else:reason='replan_limit'
    except (Exception,KeyboardInterrupt) as e:reason=str(e) or 'interrupted';finished=time.monotonic();print('STOP:',reason,'; verificar robot fisicamente')
    statuses=[x for l in legs for x in l.get('statuses',[])+([l['final_status']] if 'final_status' in l else [])]
    vals=[x['min_raw_mm'] for x in statuses if isinstance(x.get('min_raw_mm'),int) and x['min_raw_mm']>0]
    fs=[l['final_status'] for l in legs if 'final_status' in l]
    row={'order_id':order_id,'utc':datetime.now(timezone.utc).isoformat(),'origin':a.origin.upper(),'destination':a.destination.upper(),'vmax':a.vmax,'vmax_m_s':SPEED[PROFILES[a.vmax]],'alpha':a.alpha,'stop_mm':a.stop_mm,'time_s':round(max(0,finished-started),3),'min_front_m':min(vals)/1000 if vals else '', 'collision':'UNVERIFIED','replans':replans,'obstacle_stops':sum(x.get('obstacle_stops',0) for x in fs),'obstacle_clears':sum(x.get('obstacle_clears',0) for x in fs),'profile_changes':sum(x.get('profile_changes',0) for x in fs),'eval_s':sum(x.get('eval_ms',0) for x in fs)/1000,'reverse_s':sum(x.get('reverse_ms',0) for x in fs)/1000,'blocked_nodes':';'.join(graph.label(n) for n in sorted(blocked)),'success':int(success),'reason':reason,'firmware':'1.10.0-rc1','metrics_complete':int(len(fs)==len(legs) and all('route_log' in l for l in legs))}
    save_json(a.out/f'{order_id}.json',{'summary':row,'legs':legs,'collision_note':'No inferir ausencia de colision; confirmar por observacion fisica.'})
    cp=a.out/'orders.csv';new=not cp.exists()
    with cp.open('a',newline='',encoding='utf-8') as f:
        w=csv.DictWriter(f,fieldnames=list(row));
        if new:w.writeheader()
        w.writerow(row)
    print('RESULTADO',row,flush=True);return 0 if success else 1

if __name__=='__main__':
    try:sys.exit(main())
    except (OSError,ValueError,RuntimeError,ImportError) as e:sys.exit('ERROR: '+str(e))
