#!/usr/bin/env python3
"""RC25. Giro ADT, medicion de un giro y seguimiento de linea configurable."""
import argparse,csv,json,time,uuid,sys
from pathlib import Path
from datetime import datetime, timezone
import planner_v110 as graph

HB=.095; ACK_HISTORY=128; STATUS_LIMIT=1.5; LEG_MAX=90; ORDER_MAX=240
PROFILES={'LOW':1,'MEDIUM':2,'HIGH':3}; SPEED={1:.11121749,2:.14187874,3:.17253999}

def save_json(p,obj):
    p.write_text(json.dumps(obj,indent=2,ensure_ascii=False,allow_nan=False),encoding='utf-8')

CHECKPOINT_PATTERNS=('100','110','010','011','001')
CHECKPOINT_BITS=(1,3,2,6,4)
def start_pattern_ok(s,exterior,resume):
    if resume:
        return (s.get('id')==resume and s.get('result')=='obstacle_checkpoint' and s.get('route_phase')=='finished' and s.get('checkpoint') is True and s.get('ir_fresh') is True and s.get('pattern') in CHECKPOINT_PATTERNS)
    return s.get('pattern')==('010' if exterior else '111')

def stage(base,path,heading,blocked,args,exterior):
    slot=PROFILES[args.vmax]; p=base.request(f'/api/nav/profile?slot={slot}'); s=base.request('/api/line/status')
    if p.get('schema')!=17901 or p.get('slot')!=slot or p.get('token')!=s.get('token'):raise RuntimeError('Perfil/token incompatible')
    if [p['config']['follow2I'],p['config']['follow2D']]!=[25+5*slot]*2:raise RuntimeError('Perfil nominal incompatible')
    if args.resume_checkpoint and s.get('id')!=args.resume_checkpoint:raise RuntimeError('Checkpoint previo cambio')
    if not(s.get('ready') is True and s.get('blocked') is False and s.get('trace_retained') is False and s.get('result')!='running' and s.get('applied_i')==s.get('applied_d')==0 and s.get('ir_fresh') is True and start_pattern_ok(s,exterior,args.resume_checkpoint)):raise RuntimeError('Estado inicial no seguro')
    settings=dict(base.SETTINGS,centerMs=args.center_ms,turn90L=args.giro_i_ms,turn90R=args.giro_d_ms,hybridStopCenter=args.centro_paso_ms,acquireMax=base.SETTINGS["acquireMax"] if (args.medir_giro or args.medir_centro) else 2000)
    if not exterior and not args.resume_checkpoint and graph.direction(path[0],path[1])!=heading and not args.center_ms:raise RuntimeError('Giro desde nodo detenido requiere center-ms calibrado')
    fields=dict(settings,slot=slot,checksum=p['checksum'],token=s['token'],guard=s['start_guard'],arm=1,heading=heading,path=''.join(format(x,'x') for x in path),centerOnly=0,left180=0,exterior=int(exterior),dynamic=0,hybrid=1,pivot=0,turnTest=int(args.medir_giro or args.medir_centro),testCenterStop=int(args.medir_centro),smoothFollow=int(args.linea=="suave"),openSpace=1,irOnly=0,irOnlyAck=0,allowSideFault=0,echoAck=1,fuzzyAlpha10=round(args.alpha*10),fuzzyStopMm=args.stop_mm,stopAck=int(args.validated_stop),reverseAllowed=int(args.reverse_tested or args.reverse_test),reverseAck=int(args.reverse_tested or args.reverse_test),blockedMask=sum(1<<n for n in blocked))
    fields['recoveryCenterMs']=args.recovery_center_ms if args.return_only or args.auto_replan else 0
    if args.resume_checkpoint:fields['resumeCheckpoint']=args.resume_checkpoint
    r=base.request('/api/route/stage',fields); after=base.request('/api/line/status')
    if not isinstance(r.get('plan_id'),int) or r['plan_id']<=0 or r.get('guard')==s.get('start_guard') or after.get('start_guard')!=r.get('guard') or after.get('id')!=s.get('id') or after.get('token')!=s.get('token') or after.get('applied_i')!=0 or after.get('applied_d')!=0:raise RuntimeError('Stage no conforme')
    if (r.get('turn_test') is not (args.medir_giro or args.medir_centro)
        or r.get('center_test') is not args.medir_centro or r.get('smooth') is not (args.linea=='suave')
        or r.get('turn_i_ms')!=args.giro_i_ms or r.get('turn_d_ms')!=args.giro_d_ms
        or r.get('center_ms')!=args.centro_paso_ms):
        raise RuntimeError('Configuracion no confirmada antes de arrancar')
    return r['plan_id'],after

def run_leg(base,wire,websocket,path,heading,blocked,args,exterior,order_deadline,record):
    ws=None;id=0;commit=False;ended=False;token=None
    record.update(path=path,heading=heading,blocked=sorted(blocked),statuses=[],acks=0,sent=0,rtt_max_ms=0,send_gap_max_ms=0,error=None)
    try:
        if time.monotonic()>=order_deadline:raise RuntimeError('Limite total de orden')
        plan_id,s=stage(base,path,heading,blocked,args,exterior);token=s['token'];guard=s['start_guard']
        ws=websocket.create_connection('ws://192.168.4.1:81/',timeout=.8,http_proxy_host=None,suppress_origin=True)
        ws.send('nav');d=wire.read_message(ws,websocket,time.monotonic()+.8)
        if not d or d.get('id')!=s['id'] or d.get('token')!=token or d.get('start_guard')!=guard or not wire.idle(d) or not start_pattern_ok(d,exterior,args.resume_checkpoint):raise RuntimeError('Estado WS previo incompatible')
        ws.settimeout(.1);ws.send(f'prepare {token} {guard}');p=wire.expect(ws,websocket,'prepared',.8);nonce=p['seq']
        if p.get('id')!=0 or not isinstance(nonce,int) or nonce<=0:raise RuntimeError('Nonce invalido')
        commit=True;ws.settimeout(.1);ws.send(f'route {token} {guard} {nonce} {plan_id}');d=wire.expect(ws,websocket,'started',.35);id=d['id']
        if not isinstance(id,int) or id<=0 or d['seq']!=nonce:raise RuntimeError('Inicio no confirmado')
        record['mission_id']=id;t0=time.monotonic();last_status=t0;last_send=None;pending={};seq=acked=0;last_key=None
        while True:
            now=time.monotonic()
            if now>=order_deadline or now-t0>LEG_MAX:raise RuntimeError('Limite de duracion PC')
            if now-last_status>STATUS_LIMIT:raise RuntimeError('Status timeout')
            if last_send is None or now-last_send>=HB:
                seq+=1;ws.settimeout(.05);ws.send(f'hb {token} {id} {seq}');sent=time.monotonic();pending[seq]=sent;record['sent']=seq
                # ACKs are telemetry, not a motion authorization. Bound memory if replies are absent.
                pending.pop(seq-ACK_HISTORY,None)
                if last_send is not None:record['send_gap_max_ms']=max(record['send_gap_max_ms'],round((sent-last_send)*1000))
                last_send=sent
            msg=wire.read_message(ws,websocket,min(last_send+HB,time.monotonic()+.025))
            if msg is None:continue
            typ=msg.get('type');now=time.monotonic()
            if typ=='ack':
                n=msg.get('seq')
                if msg.get('id')!=id or type(n) is not int or not 1<=n<=seq:raise RuntimeError('ACK invalido')
                if n<=acked:continue  # duplicate or delayed cumulative ACK
                acked=n;record['acks']+=1
                if n in pending:record['rtt_max_ms']=max(record['rtt_max_ms'],round((now-pending[n])*1000))
                pending={k:v for k,v in pending.items() if k>n}
            elif typ in ('ended','stopped'):
                if msg.get('id')!=id:raise RuntimeError('Fin de otra mision')
                ended=True;record['end_type']=typ;break
            elif typ in ('reject','start_rejected'):raise RuntimeError(str(msg))
            elif 'result' in msg:
                if msg.get('id')!=id:raise RuntimeError('Estado de otra mision')
                if msg['result']=='running' and (msg.get('route_ir_only') is not False or msg.get('fuzzy_alpha10')!=round(args.alpha*10) or msg.get('fuzzy_stop_mm')!=args.stop_mm):raise RuntimeError('Politica o version inesperada')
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
    if r.get('id')!=id or r.get('path')!=path or r.get('ir_only') is not False:raise RuntimeError('Registro no corresponde a la orden')
    for offset in range(24,r['total'],24):
        part=base.request(f'/api/route/log?id={id}&offset={offset}')
        if part.get('id')!=id or part.get('total')!=r['total']:raise RuntimeError('Registro cambio')
        r['events'].extend(part['events'])
    if len(r['events'])!=r['total'] or r.get('events_truncated') is not False:raise RuntimeError('Eventos incompletos')
    record['route_log']=r
    u=r.get('steering',{})
    if (u.get('smooth') is not (args.linea=='suave') or r.get('turn_test') is not (args.medir_giro or args.medir_centro)
        or r.get('center_test') is not args.medir_centro or r['settings'].get('hybridStopCenter')!=args.centro_paso_ms
        or r['settings'].get('turn90L')!=args.giro_i_ms or r['settings'].get('turn90R')!=args.giro_d_ms):
        raise RuntimeError('La configuracion aplicada no corresponde a RC25')
    if u.get('samples'):
        print('Recta | muestras',u['samples'],'| 010 %.1f %%'%(100*u['centered']/u['samples']),
              '| cambios de lado',u['reversals'],'| variacion de consigna',u['variation_raw'],'->',u['variation_out'])
    for ev in r['events']:
        if ev[1] in (5,6,90,93):
            print('Giro',graph.label(ev[2]),ev[0],'ms', {5:'inicio',6:'corte',90:'IR estable en reposo',93:'010 confirmado en movimiento'}[ev[1]],format(ev[4],'03b')[::-1])
    if record['error'] or not ended:raise RuntimeError(record['error'] or 'Fin no confirmado')
    return s

def center_candidate(s,route,heading,rec,dest,center_ms):
    if not (s.get('id')==rec['mission_id'] and s.get('result')=='obstacle_checkpoint' and s.get('route_phase')=='finished' and s.get('checkpoint') is True and s.get('route_uncertain') is True and s.get('position_uncertain') is True and s.get('route_origin_confirmed') is True and s.get('ir_fresh') is True and s.get('pattern') in CHECKPOINT_PATTERNS and s.get('applied_i')==s.get('applied_d')==0):
        raise RuntimeError('Candidato de centrado no acreditado')
    i=s.get('route_index')
    if not isinstance(i,int) or not 0<=i<len(route)-1 or s.get('route_node')!=route[i] or s.get('route_heading')!=graph.direction(route[i],route[i+1]):raise RuntimeError('Pose incompatible')
    n=s.get('blocked_node')
    if n!=route[i+1] or n in (dest,route[i]):raise RuntimeError('Bloqueo invalido')
    ev=rec['route_log']['events']; starts=[x for x in ev if x[1]==14]; stops=[x for x in ev if x[1]==15]
    if len(starts)!=1 or len(stops)!=1 or starts[0][4]!=7 or stops[0][5:7]!=[0,0] or not center_ms<=stops[0][0]-starts[0][0]<=center_ms+50:raise RuntimeError('Ciclo de centrado no acreditado')
    if starts[0][2]!=route[i] or stops[0][2]!=route[i]:raise RuntimeError('Nodo de centrado incompatible')
    # Require firmware completion event to attest a valid tracking pattern and zero PWM.
    cert=[x for x in ev if x[1]==132]
    if len(cert)!=1 or cert[0][0]<stops[0][0]+100 or cert[0][2]!=route[i] or cert[0][3]!=s['route_heading'] or cert[0][4] not in CHECKPOINT_BITS or cert[0][5:7]!=[0,0]:raise RuntimeError('Acreditacion IR valida del checkpoint ausente')
    rec['checkpoint_ir_certified']=''.join(str((cert[0][4]>>i)&1) for i in range(3));rec['checkpoint_ir_live']=s['pattern']
    rec['center_ms_command']=center_ms;rec['center_ms_actual']=stops[0][0]-starts[0][0]
    print('Centrado temporizado:',rec['center_ms_actual'],'ms; medir error fisico del eje.',flush=True)
    return route[i],s['route_heading'],n

def center_done(s,log,path,heading):
    ev=log.get('events',[])
    matched=[e[1] for e in ev if e[1] in (3,4,5,6,90,91,93,121,123)]
    return (len(path)>=3 and log.get('turn_test') is True and log.get('center_test') is True
            and log.get('result')=='route_center_done' and s.get('result')=='route_center_done'
            and s.get('route_phase')=='finished' and s.get('route_index')==len(path)-2
            and s.get('route_node')==path[-2] and s.get('route_heading')==heading and s.get('route_turns')==0
            and s.get('applied_i')==s.get('applied_d')==0 and matched==[3,121])

def measurement_done(s,log,path,heading):
    ev=log.get('events',[])
    matched=[e[1] for e in ev if e[1] in (5,6,90,91,93,123)]
    return (len(path)>=3 and log.get('turn_test') is True and log.get('result')=='route_turn_test_done'
            and s.get('result')=='route_turn_test_done' and s.get('route_phase')=='finished'
            and s.get('route_index')==len(path)-2 and s.get('route_node')==path[-2]
            and s.get('route_turns')==1 and s.get('route_heading')==graph.direction(*path[-2:])
            and s.get('ir_fresh') is True and s.get('pattern') in CHECKPOINT_PATTERNS
            and s.get('applied_i')==s.get('applied_d')==0 and matched==[5,6,90,123]
            and (graph.direction(*path[-2:])-heading)%4 in (1,3))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('origin')
    p.add_argument('destination')
    p.add_argument('--heading',choices='NESW',required=True)
    p.add_argument('--interior',action='store_true',help='Iniciar detenido en 111, no en extension exterior')
    p.add_argument('--vmax',choices=PROFILES,default='MEDIUM')
    p.add_argument('--alpha',type=float,choices=[.8,1,1.2],default=1.2)
    p.add_argument('--stop-mm',type=int,choices=[120,200],default=None)
    p.add_argument('--validated-stop',action='store_true')
    p.add_argument('--reverse-tested',action='store_true',help=argparse.SUPPRESS)
    p.add_argument('--reverse-test',action='store_true',help=argparse.SUPPRESS)
    p.add_argument('--auto-replan',action='store_true',help='A* desde checkpoint calibrado, solo con retorno validado')
    p.add_argument('--return-only',action='store_true',help='Retorno supervisado MEDIUM, sin replanificar')
    p.add_argument('--center-ms',type=int,default=0)
    p.add_argument('--recovery-center-ms',type=int,default=500)
    p.add_argument('--block',nargs='*',default=[])
    p.add_argument('--preview',action='store_true',help='Solo calcular la ruta localmente')
    p.add_argument('--out',type=Path,default=Path('evidencias_110_rc25'))
    p.add_argument('--linea',choices=['suave','original'],default='suave',help='Modificar solo el seguimiento regular')
    modo=p.add_mutually_exclusive_group()
    modo.add_argument('--medir-centro',action='store_true',help='Detener tras centrar el eje, antes de girar')
    p.add_argument('--centro-paso-ms',type=int,default=550,choices=sorted(set(range(300,801,10)) | set(range(682,803,10))),help='Centrado intermedio desde 111 confirmado')
    modo.add_argument('--medir-giro',action='store_true',help='Detener al girar hacia el ultimo tramo, sin recorrerlo')
    p.add_argument('--giro-i-ms',type=int,default=600,choices=range(560,641,10),help='Tiempo izquierdo en ms')
    p.add_argument('--giro-d-ms',type=int,default=600,choices=range(570,651,10),help='Tiempo derecho en ms')
    a=p.parse_args()
    measurement=a.medir_giro or a.medir_centro
    if a.stop_mm is None:a.stop_mm=200 if measurement else 120
    if not measurement and a.stop_mm!=120:p.error('Operacion normal: CBF exclusivamente 120 mm')
    if (a.auto_replan or a.return_only) and a.stop_mm!=120:
        p.error('Los retornos de RC24 solo son compatibles con su configuracion de 120 mm previamente validada')
    if (a.medir_giro or a.medir_centro) and (not a.interior or a.vmax!='MEDIUM' or a.auto_replan or a.return_only
                         or a.reverse_test or a.reverse_tested or a.center_ms or a.stop_mm!=200):
        p.error('Medicion: --interior, MEDIUM, 200 mm, salida recta y sin retorno')
    a.resume_checkpoint=0
    if a.auto_replan and (a.return_only or a.reverse_test or a.reverse_tested or a.recovery_center_ms!=500 or a.alpha!=1.2 or a.center_ms):p.error('auto-replan requiere centrado validado de 500 ms, alpha 1.2 y sin otros modos de retorno')
    if not 200<=a.recovery_center_ms<=800:p.error('recovery-center-ms fuera de 200..800')
    if not 0<=a.center_ms<=2000:p.error('center-ms fuera de 0..2000')
    if a.stop_mm<200 and not a.validated_stop and not a.preview:p.error('Validar frenado antes de habilitar umbral reducido')
    if a.reverse_tested:p.error('Usar --auto-replan con centrado calibrado de 500 ms')
    if a.vmax=='LOW':p.error('LOW no es perfil de crucero: usar HIGH o MEDIUM')
    if a.reverse_test:p.error('Usar --return-only para retorno MEDIUM supervisado')
    if a.reverse_test and (a.reverse_tested or a.vmax!='LOW' or a.stop_mm!=200):p.error('Prueba de retorno: solo LOW, 200 mm, sin reverse-tested')
    if a.return_only:
        if a.reverse_test or a.reverse_tested or a.vmax not in ('MEDIUM','HIGH') or a.stop_mm!=120 or a.alpha!=1.2 or a.center_ms or a.block or not a.interior or (a.origin.upper(),a.destination.upper(),a.heading)!=('A2','D2','S'):
            p.error('return-only: exclusivamente A2 D2 --heading S --interior --vmax HIGH (o MEDIUM) --alpha 1.2 --stop-mm 120 --validated-stop, sin otros modos de retorno')
        a.reverse_test=True
    if a.auto_replan:a.reverse_test=True
    if a.reverse_tested and not a.center_ms and not a.preview:p.error('Se exige center-ms medido desde la pose recuperada antes de replanificar con giro')
    origin,dest=graph.node(a.origin),graph.node(a.destination);current=origin;heading='NESW'.index(a.heading);blocked={graph.node(n) for n in a.block};exterior=not a.interior
    route=graph.astar(current,dest,heading,blocked,exterior=exterior)
    if a.medir_giro or a.medir_centro:
        if len(route)<3 or any(graph.direction(x,y)!=heading for x,y in zip(route[:-2],route[1:-1])) or (graph.direction(*route[-2:])-heading)%4 not in (1,3):
            p.error('Usar unicamente un giro de 90 grados en el penultimo nodo, tras al menos un tramo recto')
        print('MEDICION: parada en',graph.label(route[-2]),('antes del giro.' if a.medir_centro else 'tras el giro.'),'NO se recorrera el ultimo tramo.')
    print('Centrado intermedio',a.centro_paso_ms,'ms | Giro I/D',a.giro_i_ms,a.giro_d_ms,'ms | seguimiento',a.linea)
    print('Aproximacion a nodos de giro: techo MEDIUM; LOW de Mamdani conserva prioridad. fuzzy_profile muestra la seleccion difusa; PWM refleja la consigna efectiva.')
    print('Salida de nodos: MEDIUM original. NO_ECHO y FAULT recientes se admiten como fuera de alcance en control; FAULT no acredita despeje de obstaculo confirmado. Laterales informativos; pista supervisada.')
    print('Ruta inicial:', ' -> '.join(map(graph.label,route)), '|', a.vmax, '| alpha',a.alpha,'| stop',a.stop_mm,'mm CBF | evaluacion 5000 ms | limite de reevaluacion',a.stop_mm*110//100,'mm')
    if a.return_only:print('Retorno habilitado: umbral 120 mm CBF; reversa MEDIUM (base 35%, matriz MEDIUM original invertida en reversa, Soft Start 55%/100 ms), watchdog 15000 ms; sin reinicio ni replanificacion.');print('Centrado de prueba desde 111: avance MEDIUM guiado por IR durante',a.recovery_center_ms,'ms, luego STOP.')
    if a.preview:
        if a.auto_replan:
            for i in range(len(route)-2):
                n=route[i+1]
                try:alt=graph.astar(route[i],dest,graph.heading_at(route,heading,i),blocked|{n});print('Si bloqueo',graph.label(n),'desde',graph.label(route[i]),':',' -> '.join(map(graph.label,alt)))
                except ValueError as e:print('Sin alternativa:',e)
        return 0
    import AS07_stage as base
    import B08_run as wire
    import websocket
    boot=base.request('/api/boot')
    if boot.get('version')!='1.10.0-rc25-adt-precision':raise RuntimeError('Version incompatible; no se inicia movimiento')
    print('ACK de heartbeat solo informativo: sin ACK timeout PC; watchdog ESP32 y Status timeout activos.')
    print('Pista cerrada y supervisada, trayecto posterior despejado, pose comprobada, corte fisico accesible. No bloquear conexiones del destino. Abrir dashboard antes de iniciar. Reversa experimental:',a.reverse_tested or a.reverse_test)
    if a.auto_replan:print('A* automatico: sin limite de replanificaciones ni plazo global. Watchdogs por trayectoria activos. Checkpoint ligado al ID anterior; centrado 500 ms. Pista despejada y corte fisico accesible.')
    if a.return_only:print('Sin sensor posterior: comprobar sentido de reversa, pista trasera libre y corte fisico. Confirmar pose al terminar. Centrado temporizado experimental; medir error del eje antes de cualquier nueva orden.')
    if input('Escribe ARRANCAR para autorizar la orden completa: ').strip()!='ARRANCAR':return 0
    a.out.mkdir(parents=True,exist_ok=True);order_id=uuid.uuid4().hex;started=time.monotonic();deadline=float('inf') if a.auto_replan else started+ORDER_MAX;legs=[];replans=0;success=False;reason='unknown';finished=started
    try:
        while True:
            rec={};legs.append(rec);route=graph.astar(current,dest,heading,blocked,exterior=exterior)
            print('Ruta:', ' -> '.join(map(graph.label,route)),flush=True)
            s=run_leg(base,wire,websocket,route,heading,blocked,a,exterior,deadline,rec);finished=rec['finished_pc']
            if a.medir_centro:
                if not center_done(s,rec['route_log'],route,heading):
                    raise RuntimeError('Ensayo de centrado no confirmado: '+str(s.get('result')))
                print('Detenido antes del giro en',graph.label(route[-2]),'| medir desplazamiento del eje en mm.')
                reason='center_test_done'
                break
            if a.medir_giro:
                if not measurement_done(s,rec['route_log'],route,heading):
                    raise RuntimeError('Medicion no confirmada: '+str(s.get('result'))+' IR '+str(s.get('pattern')))
                print('Ensayo terminado en',graph.label(route[-2]),'IR',s['pattern'],'| medir fisicamente eje y angulo. No se declara llegada al destino.')
                reason='turn_test_done'
                break
            if s.get('result')=='line_junction'  and s.get('route_node')==dest and s.get('route_index')==len(route)-1 and s.get('route_uncertain') is False and s.get('position_uncertain') is False:
                success=True;reason='completed';break
            if a.reverse_test:
                if s.get('result')!='obstacle_checkpoint':
                    raise RuntimeError('Trayectoria no completada: '+str(s.get('result'))+'; fase='+str(s.get('route_phase'))+'; reverse_ms='+str(s.get('reverse_ms')))
                recovered,hd,n=center_candidate(s,route,heading,rec,dest,a.recovery_center_ms)
                if n in blocked:raise RuntimeError('Bloqueo duplicado')
                blocked.add(n)
                if a.auto_replan:
                    current,heading=recovered,hd;exterior=False
                    try:
                        alt=graph.astar(current,dest,heading,blocked,exterior=False)
                    except ValueError as e:
                        reason='no_route: '+str(e)
                        print('STOP:',reason,'; robot detenido en',graph.label(current),flush=True)
                        break
                    a.resume_checkpoint=rec['mission_id'];replans+=1
                    print('CHECKPOINT CENTRADO',graph.label(current),'BLOCK',graph.label(n),'A*:', ' -> '.join(map(graph.label,alt)),flush=True)
                    save_json(a.out/f'{order_id}_parcial.json',{'order_id':order_id,'legs':legs,'blocked':sorted(blocked),'replans':replans,'next_route':alt})
                    continue
                print('CENTER_CANDIDATE',graph.label(recovered),'BLOCK',graph.label(n),'heading', 'NESW'[hd], 'SIN REINICIO',flush=True)
                reason='center_candidate_no_restart';break
            result=str(s.get('result'))
            raise RuntimeError(('Retorno no autorizado; ' if result=='line_obstacle' else 'Parada: ')+result)
    except (Exception,KeyboardInterrupt) as e:reason=str(e) or 'interrupted';finished=time.monotonic();print('STOP:',reason,'; verificar robot fisicamente')
    statuses=[x for l in legs for x in l.get('statuses',[])+([l['final_status']] if 'final_status' in l else [])]
    vals=[x['min_raw_mm'] for x in statuses if isinstance(x.get('min_raw_mm'),int) and x['min_raw_mm']>0]
    cbf_vals=[x['min_cbf_mm'] for x in statuses if isinstance(x.get('min_cbf_mm'),int) and x['min_cbf_mm']>0]
    fs=[l['final_status'] for l in legs if 'final_status' in l]
    row={'order_id':order_id,'utc':datetime.now(timezone.utc).isoformat(),'origin':a.origin.upper(),'destination':a.destination.upper(),'vmax':a.vmax,'vmax_m_s':SPEED[PROFILES[a.vmax]],'alpha':a.alpha,'stop_mm':a.stop_mm,'time_s':round(max(0,finished-started),3),'min_front_m':min(cbf_vals)/1000 if cbf_vals else '', 'min_raw_m':min(vals)/1000 if vals else '', 'distance_source':'CBF', 'collision':'UNVERIFIED','replans':replans,'obstacle_stops':sum(x.get('obstacle_stops',0) for x in fs),'obstacle_clears':sum(x.get('obstacle_clears',0) for x in fs),'profile_changes':sum(x.get('profile_changes',0) for x in fs),'eval_s':sum(x.get('eval_ms',0) for x in fs)/1000,'reverse_s':sum(x.get('reverse_ms',0) for x in fs)/1000,'blocked_nodes':';'.join(graph.label(n) for n in sorted(blocked)),'success':int(success),'reason':reason,'firmware':'1.10.0-rc25-adt-precision','metrics_complete':int(len(fs)==len(legs) and all('route_log' in l for l in legs))}
    row.update(mode='medir_centro' if a.medir_centro else 'medir_giro' if a.medir_giro else 'ruta',hybridStopCenter=a.centro_paso_ms,linea=a.linea,turn90L=a.giro_i_ms,turn90R=a.giro_d_ms,measurement_complete=int(reason in ('turn_test_done','center_test_done')))
    save_json(a.out/f'{order_id}.json',{'summary':row,'legs':legs,'collision_note':'No inferir ausencia de colision; confirmar por observacion fisica.'})
    cp=a.out/'orders_cbf.csv';new=not cp.exists()
    with cp.open('a',newline='',encoding='utf-8') as f:
        w=csv.DictWriter(f,fieldnames=list(row));
        if new:w.writeheader()
        w.writerow(row)
    print('RESULTADO',row,flush=True);return 0 if success or reason in ('turn_test_done','center_test_done') else 1

if __name__=='__main__':
    try:sys.exit(main())
    except (OSError,ValueError,RuntimeError,ImportError) as e:sys.exit('ERROR: '+str(e))
