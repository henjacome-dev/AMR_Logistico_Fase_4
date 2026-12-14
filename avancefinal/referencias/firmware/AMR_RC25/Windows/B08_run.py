#!/usr/bin/env python3
"""B08: supervised stop-and-replan with virtual edge injection. Requires websocket-client and AS07_stage.py."""
import argparse
import json
import time
from pathlib import Path
import sys
import AS07_stage as planner

HB = .095
ACK_LIMIT = .35
STATUS_LIMIT = 1.5
MAX_RUN = 45.0
ORIGIN, DESTINATION, HEADING = 3, 7, 2
BASE_BLOCKED = ((3, 2), (7, 6))
NEW_BLOCK = (11, 15)
BLOCKED = BASE_BLOCKED
EXPECTED = [3, 7]
WIRE = "37"
EXTERIOR = True
TURNS = 0
CHECKPOINT = None

def confirmed_checkpoint(s, mission_id):
    return (idle(s) and s.get('id') == mission_id and s.get('result') == 'line_junction'
            and s.get('route_phase') == 'finished' and s.get('route_node') == 7
            and s.get('route_heading') == 2 and s.get('route_index') == 1
            and s.get('route_goal') == 1 and s.get('route_origin_confirmed') is True
            and s.get('route_uncertain') is False and s.get('position_uncertain') is False
            and s.get('route_ir_only') is True and s.get('profile_slot') == 2
            and s.get('ir_fresh') is True and s.get('pattern') == '111')

def configure(second=False):
    global ORIGIN, DESTINATION, BLOCKED, EXPECTED, WIRE, EXTERIOR, TURNS
    ORIGIN, DESTINATION = (7,15) if second else (3,7)
    EXTERIOR = not second
    BLOCKED = BASE_BLOCKED + (NEW_BLOCK,) if second else BASE_BLOCKED
    EXPECTED = planner.astar(ORIGIN,DESTINATION,HEADING,BLOCKED,exterior=EXTERIOR)
    WIRE = ''.join(format(n,'x') for n in EXPECTED)
    h=HEADING; TURNS=0
    for a,b in zip(EXPECTED,EXPECTED[1:]):
        direction=next(d for d,v in planner.neighbors(a) if v==b)
        TURNS += direction != h
        h=direction
    if EXPECTED != ([7,11,10,14,15] if second else [3,7]):
        raise RuntimeError('Ruta no prevista para este ensayo; no arrancar')
    if second and EXPECTED[1]!=11: raise RuntimeError('Inicio interior debe ser recto')

def preview():
    initial=planner.astar(3,15,2,BASE_BLOCKED)
    configure(True)
    print(json.dumps({'initial_plan':[planner.label(n) for n in initial],
        'checkpoint':'B4','heading':'S','new_virtual_block':['C4','D4'],
        'replanned_route':[planner.label(n) for n in EXPECTED], 'hex':WIRE,
        'remaining_segments':len(EXPECTED)-1,'turns':TURNS,'replan_count_simulated':1,
        'motion_command_sent':False},indent=2))


def idle(s):
    return (s.get('ready') is True and s.get('blocked') is False
            and s.get('trace_retained') is False and s.get('result') != 'running'
            and s.get('applied_i') == s.get('applied_d') == 0)

def ready(s):
    return (idle(s) and s.get('ir_fresh') is True and s.get('pattern') == ('010' if EXTERIOR else '111') and (EXTERIOR or confirmed_checkpoint(s,CHECKPOINT)))

def read_message(ws, websocket, deadline):
    while time.monotonic() < deadline:
        ws.settimeout(min(.025, max(.001, deadline-time.monotonic())))
        try:
            raw = ws.recv()
        except websocket.WebSocketTimeoutException:
            continue
        if not raw:
            raise RuntimeError('WebSocket cerrado')
        msg = json.loads(raw)
        if not isinstance(msg, dict):
            raise RuntimeError('Mensaje WS invalido')
        return msg
    return None

def expect(ws, websocket, kind, seconds):
    end = time.monotonic()+seconds
    while time.monotonic()<end:
        d=read_message(ws,websocket,end)
        if d is None: break
        if d.get('type')==kind: return d
        if d.get('type') in ('reject','start_rejected','stopped','ended'):
            raise RuntimeError(str(d))
    raise RuntimeError('Sin respuesta '+kind)

def save_json(name, data):
    p=Path(name); p.write_text(json.dumps(data,indent=2),encoding='utf-8'); print('Archivo:',p.resolve(),flush=True)

def export(id, client):
    deadline=time.monotonic()+4
    while time.monotonic()<deadline:
        try:
            s=planner.request('/api/line/status')
            if s.get('id')==id and s.get('result')!='running' and s.get('applied_i')==s.get('applied_d')==0:
                break
        except OSError: pass
        time.sleep(.2)
    else:
        raise RuntimeError('No se pudo confirmar parada y misma mision; comprobar robot fisicamente')
    r=planner.request(f'/api/route/log?id={id}&offset=0')
    if r['id']!=id or r.get('path')!=EXPECTED or r.get('ir_only') is not True: raise RuntimeError('Registro no corresponde a la ruta')
    for offset in range(24,r['total'],24):
        part=planner.request(f'/api/route/log?id={id}&offset={offset}')
        if part['id']!=id or part['total']!=r['total']: raise RuntimeError('Registro cambio')
        r['events'].extend(part['events'])
    if len(r['events'])!=r['total']: raise RuntimeError('Registro incompleto')
    r['pc_comms']=client; r['final_status']=s
    r['planner']={'algorithm':'A*','checkpoint_mission_id':CHECKPOINT,'replan_count':0 if EXTERIOR else 1,'injected_virtual_block':None if EXTERIOR else ['C4','D4'],'blocked_virtual_edges':[[planner.label(a),planner.label(b)] for a,b in BLOCKED],'path':EXPECTED,'heading_initial':HEADING,'distance_cm':45*(len(EXPECTED)-1)}
    for name,uri in [('esp_comms',f'/api/comms/log?id={id}'),('runtime','/api/runtime')]:
        try:
            d=planner.request(uri)
            if d.get('id' if name=='esp_comms' else 'session_id')!=id: raise RuntimeError('Sesion distinta')
            r[name]=d
        except (OSError,ValueError,RuntimeError) as e: r[name+'_error']=str(e)
    save_json(f'AMR-PC-mision-{id}.json',r)
    print('RESULTADO:',r['result'],'nodos:',s.get('nodes'),'PWM:',s.get('applied_i'),s.get('applied_d'),flush=True)
    return r['result']=='line_junction' and r.get('failure') is None and s.get('route_node')==DESTINATION and s.get('route_index')==len(EXPECTED)-1 and s.get('route_turns')==TURNS and not s.get('route_uncertain') and not s.get('position_uncertain')

def main():
    global CHECKPOINT
    parser=argparse.ArgumentParser(description='B08: replanificacion virtual en parada confirmada')
    group=parser.add_mutually_exclusive_group(required=True)
    group.add_argument('--preview',action='store_true')
    group.add_argument('--phase1',action='store_true')
    group.add_argument('--phase2',metavar='JSON_CHECKPOINT')
    args=parser.parse_args()
    if args.preview: preview(); return 0
    configure(bool(args.phase2))
    if args.phase2:
        record=json.loads(Path(args.phase2).read_text(encoding='utf-8'))
        CHECKPOINT=record['id']
        if (record.get('path') != [3,7] or record.get('failure') is not None
                or record.get('events_truncated') is not False or record.get('ir_only') is not True
                or not confirmed_checkpoint(record['final_status'],CHECKPOINT)):
            raise RuntimeError('JSON no acredita parada segura en B4')
    try:
        import websocket
    except ImportError:
        print('Falta websocket-client. No se ha enviado ninguna orden.'); return 2
    wire=WIRE
    s=planner.request('/api/line/status')
    print(json.dumps({k:s.get(k) for k in ('ready','blocked','result','pattern','ir_fresh','centered','strict_side_clear','us_state','applied_i','applied_d')},indent=2),flush=True)
    if not ready(s):
        print('NO ARRANCAR: estado de inicio incompatible con la fase o checkpoint no confirmado.'); return 2
    print(' -> '.join(map(planner.label,EXPECTED)), '| MEDIUM | SOLO IR | SUR |', 'exterior' if EXTERIOR else 'interior B4, inicio recto')
    print('Bloqueos virtuales:', [(planner.label(a),planner.label(b)) for a,b in BLOCKED], 'No colocar obstaculos fisicos.')
    print('SOLO IR: los tres ultrasonicos no protegen contra obstaculos. Pista cerrada y despejada, sin personas ni animales, posicion y orientacion verificadas, supervision presencial y corte fisico accesible. Ctrl+C para detener.')
    if input('Escribe ARRANCAR para autorizar una sola mision: ').strip()!='ARRANCAR': return 0
    ws=None; id=0; token=None; commit=False; normal=False; error=None; prev_id=s['id']; client={'statuses':[],'sent':0,'acks':0,'rtt_max_ms':0,'send_gap_max_ms':0,'end_reason':None}
    try:
        st=planner.stage(wire,HEADING,ir_confirmed=True,exterior=EXTERIOR)
        if not all(st.get(k) is True for k in ('guard_changed','guard_confirmed','mission_id_unchanged')) or st['profile_pwm']!=[35,35] or st['applied_i']!=0 or st['applied_d']!=0: raise RuntimeError('Stage no conforme')
        s=planner.request('/api/line/status'); prev_id=s['id']; token=s['token']; guard=s['start_guard']
        if not ready(s): raise RuntimeError('Condiciones SOLO IR cambiaron')
        ws=websocket.create_connection('ws://192.168.4.1:81/',timeout=.8,http_proxy_host=None,suppress_origin=True)
        ws.send('nav')
        d=read_message(ws,websocket,time.monotonic()+.8)
        if not d or not ready(d) or d.get('token')!=token or d.get('start_guard')!=guard or d.get('id')!=prev_id: raise RuntimeError('Estado WS previo incompatible')
        ws.settimeout(.1); ws.send(f'prepare {token} {guard}')
        p=expect(ws,websocket,'prepared',.8); nonce=p['seq']
        if p.get('id')!=0 or not isinstance(nonce,int) or nonce<=0: raise RuntimeError('Nonce invalido')
        ws.settimeout(.1); commit=True; ws.send(f'route {token} {guard} {nonce} {st["plan_id"]}')
        d=expect(ws,websocket,'started',.35); id=d['id']
        if not isinstance(id,int) or id<=0 or d['seq']!=nonce: raise RuntimeError('Inicio no confirmado')
        t0=time.monotonic(); last_ack=last_status=t0; last_send=None; pending={}; seq=0; acked=0; last_key=None
        while True:
            now=time.monotonic()
            if now-t0>MAX_RUN: raise RuntimeError('Limite de duracion PC')
            if now-last_ack>ACK_LIMIT or (pending and now-min(pending.values())>ACK_LIMIT): raise RuntimeError('ACK timeout PC')
            if now-last_status>STATUS_LIMIT: raise RuntimeError('Status timeout PC')
            if last_send is None or now-last_send>=HB:
                seq+=1; ws.settimeout(.05); ws.send(f'hb {token} {id} {seq}'); sent=time.monotonic()
                pending[seq]=sent; client['sent']=seq
                if last_send is not None: client['send_gap_max_ms']=max(client['send_gap_max_ms'],round((sent-last_send)*1000))
                last_send=sent
            msg=read_message(ws,websocket,min(last_send+HB,time.monotonic()+.025))
            if msg is None: continue
            typ=msg.get('type'); now=time.monotonic()
            if typ=='ack':
                n=msg.get('seq')
                if msg.get('id')!=id or not isinstance(n,int) or n not in pending or n<=acked: raise RuntimeError('ACK invalido')
                acked=n; last_ack=now; client['acks']+=1; client['rtt_max_ms']=max(client['rtt_max_ms'],round((now-pending[n])*1000)); pending={k:v for k,v in pending.items() if k>n}
            elif typ in ('ended','stopped'):
                if msg.get('id')!=id: raise RuntimeError('Fin de otra mision')
                normal=True; client['end_reason']=typ; break
            elif typ in ('reject','start_rejected'): raise RuntimeError(str(msg))
            elif 'result' in msg:
                if msg.get('id')!=id: raise RuntimeError('Estado de otra mision')
                if msg['result']=='running' and msg.get('route_ir_only') is not True: raise RuntimeError('Politica sensorial inesperada')
                last_status=now; client['statuses'].append(msg)
                key=(msg.get('route_node'),msg.get('route_phase'),msg['result'])
                if key!=last_key:
                    print(round(now-t0,2),'s',key,'nodos',msg.get('nodes'),flush=True);last_key=key
                if msg['result']!='running': normal=True;client['end_reason']=msg['result'];break
    except KeyboardInterrupt:
        error='Interrumpido por operador'
    except Exception as e:
        error=str(e)
    finally:
        if ws is not None:
            if commit and not normal and id and token is not None:
                try:
                    ws.settimeout(.05); ws.send(f'stop {token} {id} 8 4294967295 4294967295 4294967295 4294967295')
                except Exception: pass
            # Close the owning connection; firmware stops on loss of lease/owner.
            try: ws.close(timeout=.1)
            except Exception: pass
        if error: client['end_reason']=error; print('ERROR:',error,'; verificar parada fisica',flush=True)
    if commit and not id:
        print('Arranque incierto. No reintentar. Verificar robot fisicamente.')
        return 1
    if id:
        ok=export(id,client)
        return 0 if ok and normal and not error else 1
    return 1

if __name__=='__main__':
    try: sys.exit(main())
    except (OSError,ValueError,RuntimeError,KeyError) as e:
        print('ERROR:',e);sys.exit(1)
