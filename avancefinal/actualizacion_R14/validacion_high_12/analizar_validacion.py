from pathlib import Path
import csv, json, math, statistics as st
p=Path(__file__).resolve().parent
with (p/'referencia_35/combinaciones_9.csv').open(newline='',encoding='utf-8') as f:
    candidate=next(r for r in csv.DictReader(f) if float(r['vmax_m_s'])==.193 and float(r['alpha'])==1.2)
pt=float(candidate['tiempo_pred_s']); pd=float(candidate['distancia_entregas_pred_m'])*1000
with (p/'referencia_35/datos_reales.csv').open(newline='',encoding='utf-8') as f: history=list(csv.DictReader(f))
ids={r['id'] for r in history}; assert len(ids)==len(history)==35
rows=[]
for i,f in enumerate(sorted((p/'ordenes_originales').glob('*.json')),1):
    d=json.loads(f.read_text(encoding='utf-8')); assert d['id'] not in ids; ids.add(d['id'])
    req=d['requested']; ss=[l['final_status'] for l in d['legs']]; last=ss[-1]
    assert d['model']=='factorial' and d['firmware_revision']==14 and d['experimental'] and req['speed']=='HIGH' and req['settings']['alpha']==1.2 and req['settings']['stopMm']==120
    assert d['initial_path']==[15,11,7,3] and d['heading']==0 and len(ss)==2 and d['legs'][1]['path']==[11,10,6,2,3]
    assert all(s['profile_slot']==3 and s['model_mm_s']==193 and s['fuzzy_alpha10']==12 for s in ss)
    assert all(not l['route_log']['events_truncated'] and l['route_log']['total']==len(l['route_log']['events']) for l in d['legs'])
    assert ss[0]['blocked_node']==7 and ss[0]['checkpoint'] and ss[0]['result']=='obstacle_checkpoint'
    ok=d['success'] and d['result']=='completed' and last['route_node']==3 and last['result']=='line_junction' and not last['route_uncertain'] and not last['position_uncertain'] and last['applied_i']==last['applied_d']==0
    t=sum(s['elapsed_ms'] for s in ss)/1000; cbf=min(s['min_cbf_mm'] for s in ss); raw=min(s['min_raw_mm'] for s in ss)
    stopped=[s for l in d['legs'] for s in l['statuses'] if s.get('route_phase')=='obstacle_confirmation' and s.get('applied_i')==s.get('applied_d')==0 and s.get('front_fresh') and s.get('front_mm',0)>0]
    assert stopped
    rows.append(dict(orden=i,id=d['id'],archivo=f.name,modelo='factorial',velocidad='HIGH',alpha=1.2,vmax_m_s=.193,origen='D4',destino='A4',obstaculo='B4',tiempo_s=t,tiempo_pred_s=pt,error_tiempo_s=t-pt,cbf_min_mm=cbf,cbf_pred_mm=pd,error_cbf_mm=cbf-pd,raw_min_mm=raw,cumple_cbf_100=cbf>=100,front_primera_parada_mm=stopped[0]['front_mm'],front_min_parada_mm=min(s['front_mm'] for s in stopped),n_muestras_parada=len(stopped),cumple_front_parada_100=all(s['front_mm']>100 for s in stopped),exito=ok,replanes=d['replans'],giros=sum(s['route_turns'] for s in ss),colision='desconocida',uso='validacion_independiente_no_entrenar'))
assert len(rows)==5 and len(ids)==40
with (p/'validacion_5.csv').open('w',newline='',encoding='utf-8') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
def stats(key,pred):
    v=[r[key] for r in rows]; e=[x-pred for x in v]
    return dict(prediccion=pred,media=st.mean(v),de_muestral=st.stdev(v),minimo=min(v),maximo=max(v),mae=st.mean(map(abs,e)),rmse=math.sqrt(st.mean(x*x for x in e)),sesgo_real_menos_pred=st.mean(e),diferencia_media_pct=100*(st.mean(v)/pred-1))
m=dict(n=5,exitos=sum(r['exito'] for r in rows),cumple_cbf_100=sum(r['cumple_cbf_100'] for r in rows),cumple_front_parada_100=sum(r['cumple_front_parada_100'] for r in rows),front_primera_parada_media_mm=st.mean(r['front_primera_parada_mm'] for r in rows),front_min_parada_global_mm=min(r['front_min_parada_mm'] for r in rows),confirmacion_operador='El operador confirma que todas las paradas fisicas fueron superiores a 10 cm; sin medicion externa adjunta.',replanes=sum(r['replanes'] for r in rows),giros=sum(r['giros'] for r in rows),colisiones='no acreditadas por JSON',tiempo_s=stats('tiempo_s',pt),distancia_cbf_mm=stats('cbf_min_mm',pd),distancia_bruta_media_mm=st.mean(r['raw_min_mm'] for r in rows),entrenamiento_congelado=35,registros_totales=40,exitos_totales=sum(r['success'].lower()=='true' for r in history)+sum(r['exito'] for r in rows),perfil_final='no evaluado')
(p/'metricas.json').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n',encoding='utf-8'); print(json.dumps(m,ensure_ascii=False,indent=2))
