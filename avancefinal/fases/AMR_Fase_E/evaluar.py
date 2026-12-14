"""AMR-001 Fase E. Comparación pareada; no controla el robot."""
import argparse,csv,json,math,statistics as st,hashlib
from pathlib import Path
from collections import Counter
ROOT=Path(__file__).resolve().parent
CAMPS=('baseline','optimized')
REQ='order_id origin destination scenario_id campaign configuration_id firmware quality metrics_complete fuzzy_active collision success replans time_s min_front_m distance_source vmax vmax_m_s alpha stop_mm'.split()
NUM='metrics_complete fuzzy_active collision success replans time_s min_front_m vmax_m_s alpha stop_mm'.split()
OUTPUTS=['auditoria.csv','estadisticas.csv','parejas.csv','impacto.csv','criterios.csv','comparacion.png','sim_real.csv','sim_real.png','diagnostico_historico.csv','estado.json']
def read(p,required):
 with Path(p).open(encoding='utf-8-sig',newline='') as f:
  r=csv.DictReader(f);missing=set(required)-set(r.fieldnames or [])
  if missing:raise ValueError(f'{p}: faltan {sorted(missing)}')
  return list(r)
def write(p,rows,fields):
 with p.open('w',encoding='utf-8',newline='') as f:
  w=csv.DictWriter(f,fieldnames=fields,extrasaction='ignore');w.writeheader();w.writerows(rows)
def dump(p,d):p.write_text(json.dumps(d,indent=2,ensure_ascii=False,allow_nan=False),encoding='utf-8')
def number(v):
 try:
  n=float(v);return n if math.isfinite(n) else None
 except (ValueError,TypeError):return None
def same(a,b):return a is not None and b is not None and math.isclose(a,b,rel_tol=1e-6,abs_tol=1e-7)
def safe(r):return r['success']==1 and r['collision']==0
def parse(r):
 r=dict(r)
 for k in NUM:r[k]=number(r.get(k))
 return r
def audit(r):
 issues=[]
 for k in ['order_id','origin','destination','scenario_id','configuration_id','firmware','distance_source','vmax']:
  if not str(r.get(k,'')).strip():issues.append('falta_'+k)
 if r['quality']!='eligible':issues.append('no_elegible_fase_C')
 for k in ['metrics_complete','fuzzy_active']:
  if r[k]!=1:issues.append(k+'_no_acreditado')
 for k in ['collision','success']:
  if r[k] not in (0,1):issues.append(k+'_desconocido')
 for k in ['time_s','vmax_m_s','alpha','stop_mm']:
  if r[k] is None or r[k]<=0:issues.append(k+'_invalido')
 for k in ['min_front_m','replans']:
  if r[k] is None or r[k]<0:issues.append(k+'_invalido')
 if r['replans'] is not None and r['replans']%1:issues.append('replans_no_entero')
 return issues
def index(rows,key):
 ids=[r.get(key,'') for r in rows]
 if any(not str(x).strip() for x in ids) or len(set(ids))!=len(ids):raise ValueError('IDs vacíos o duplicados: '+key)
 return dict(zip(ids,rows))
def stats(vals):
 return {'n':len(vals),'media':st.mean(vals) if vals else None,'sd_muestral':st.stdev(vals) if len(vals)>1 else None,'mediana':st.median(vals) if vals else None,'min':min(vals) if vals else None,'max':max(vals) if vals else None}
def metrics(rows):
 return {'tiempo_entrega_s':[r['time_s'] for r in rows if safe(r)],'duracion_intento_s':[r['time_s'] for r in rows], 'distancia_frontal_min_m':[r['min_front_m'] for r in rows], 'replanificaciones':[r['replans'] for r in rows], 'exito':[r['success'] for r in rows], 'exito_sin_colision':[int(safe(r)) for r in rows], 'colision':[r['collision'] for r in rows]}
def stable(rows,keys):return all(len({r[k] for r in rows})==1 for k in keys)
def pct(a,b,lower=True):return None if not a else (a-b if lower else b-a)/a*100
def evaluate(rows,manifest,out,reviewed=False,selection=None,sim=None,synthetic=False):
 out.mkdir(parents=True,exist_ok=True)
 for n in OUTPUTS:(out/n).unlink(missing_ok=True)
 status={'modo':'PRUEBA_SINTETICA_NO_EXPERIMENTAL' if synthetic else 'EXPERIMENTAL','estado':'BLOQUEADO','esperado_por_campana':10,'filas_entrada':len(rows),'simulacion':'NO_DISPONIBLE','seleccion_D':'NO_ACREDITADA'}
 def finish(reason):
  status['motivo']=reason;dump(out/'estado.json',status);return status
 rows=[parse(r) for r in rows];byid=index(rows,'order_id');c={k:[r for r in rows if r['campaign']==k] for k in CAMPS};errors={r['order_id']:audit(r) for k in CAMPS for r in c[k]}
 status['intentos']={k:len(v) for k,v in c.items()};status['elegibles']={k:sum(not errors[r['order_id']] for r in v) for k,v in c.items()}
 write(out/'auditoria.csv',[{'order_id':r['order_id'],'campaign':r['campaign'],'issues':';'.join(errors[r['order_id']])} for k in CAMPS for r in c[k]],['order_id','campaign','issues'])
 if any(len(v)!=10 for v in c.values()):return finish('Se requieren exactamente 10 intentos registrados por campaña, incluidos fallos. No seleccionar retrospectivamente éxitos; delimitar prospectivamente la campaña.')
 if any(errors.values()):return finish('Hay intentos sin acreditar: resolver auditoría de Fase C sin eliminar fallos.')
 if len(manifest)!=10:return finish('Falta manifiesto de diez parejas predefinidas.')
 index(manifest,'pair_id');ids=[];pairs=[]
 for m in manifest:
  a=byid.get(m['baseline_id']);b=byid.get(m['optimized_id'])
  if a is None or b is None or a['campaign']!='baseline' or b['campaign']!='optimized':return finish('Manifiesto contiene órdenes inexistentes o campañas incorrectas.')
  ids.extend([a['order_id'],b['order_id']]);
  if not m['scenario_id'] or any(a[k]!=b[k] for k in ['scenario_id','origin','destination','configuration_id','firmware','distance_source']) or m['scenario_id']!=a['scenario_id'] or not same(a['stop_mm'],b['stop_mm']):return finish('Pareja no comparable: '+m['pair_id'])
  if not str(m.get('evidence_note','')).strip():return finish('Falta evidencia del escenario en '+m['pair_id'])
  pairs.append((m,a,b))
 if len(set(ids))!=20:return finish('Orden reutilizada en más de una pareja.')
 if not stable(c['baseline']+c['optimized'],['configuration_id','firmware','stop_mm','distance_source']):return finish('Protocolo, firmware, umbral o fuente de distancia no constantes.')
 if any(not stable(v,['vmax','vmax_m_s','alpha']) for v in c.values()):return finish('Parámetros no constantes dentro de cada campaña.')
 if all(same(c['baseline'][0][k],c['optimized'][0][k]) for k in ['vmax_m_s','alpha']):return finish('Las configuraciones inicial y optimizada son idénticas.')
 if not reviewed:return finish('Falta confirmar comparabilidad de obstáculos, orientación, batería, carga y condiciones de medida; usar --confirmar-comparabilidad tras revisión.')
 if selection is not None:
  p=selection.get('candidato_RC25_auto_replan')
  if selection.get('modo')!='EXPERIMENTAL' or not p:return finish('Selección D no experimental o sin candidato ejecutable.')
  if set(ids)&set(selection.get('ids_factoriales',[])):return finish('Fuga: órdenes factoriales reutilizadas en comparación de impacto.')
  if any(r['configuration_id']!=selection.get('configuration_id') or r['firmware']!=selection.get('firmware') or r['distance_source']!=selection.get('distance_source') or not same(r['stop_mm'],selection.get('stop_mm')) or r['vmax']!=p['vmax'] or not same(r['vmax_m_s'],p['vmax_m_s']) or not same(r['alpha'],p['alpha']) for r in c['optimized']):return finish('Configuración optimizada no coincide con candidato congelado de Fase D.')
  status['seleccion_D']='COINCIDE_CANDIDATO_NO_CERTIFICA_VALIDACION_5'
 sr=[]
 for k,v in c.items():
  for metric,vals in metrics(v).items():sr.append({'campana':k,'metrica':metric,**stats(vals)})
 write(out/'estadisticas.csv',sr,['campana','metrica','n','media','sd_muestral','mediana','min','max'])
 pr=[];ta=[];tb=[]
 for m,a,b in pairs:
  ok=safe(a) and safe(b)
  if ok:ta.append(a['time_s']);tb.append(b['time_s'])
  pr.append({'pair_id':m['pair_id'],'scenario_id':m['scenario_id'],'baseline_id':a['order_id'],'optimized_id':b['order_id'],'exito_inicial':a['success'],'exito_optimizado':b['success'],'colision_inicial':a['collision'],'colision_optimizada':b['collision'],'tiempo_inicial_s':a['time_s'],'tiempo_optimizado_s':b['time_s'],'comparable_tiempo_entrega':int(ok),'ahorro_s':a['time_s']-b['time_s'] if ok else None,'mejora_tiempo_pct':pct(a['time_s'],b['time_s']) if ok else None,'distancia_inicial_m':a['min_front_m'],'distancia_optimizada_m':b['min_front_m'],'replans_inicial':a['replans'],'replans_optimizado':b['replans']})
 write(out/'parejas.csv',pr,list(pr[0]));im=[]
 def add(metric,unit,a,b,n,improvement=None,delta=None):im.append({'metrica':metric,'unidad':unit,'inicial':a,'optimizada':b,'n_parejas':n,'delta_opt_menos_ini':delta if delta is not None else (b-a if a is not None and b is not None else None),'mejora_pct':improvement})
 am=st.mean(ta) if ta else None;bm=st.mean(tb) if tb else None
 add('tiempo_entrega_pareado','s',am,bm,len(ta),pct(am,bm) if ta else None)
 for k in ['duracion_intento_s','distancia_frontal_min_m','replanificaciones','exito','exito_sin_colision','colision']:
  a=st.mean(metrics(c['baseline'])[k]);b=st.mean(metrics(c['optimized'])[k]);rate=k in ('exito','exito_sin_colision','colision');unit='%' if rate else ('s' if k.endswith('_s') else 'm' if k.endswith('_m') else 'conteo/orden');add(k,unit,a*100 if rate else a,b*100 if rate else b,10,pct(a,b,k not in ('distancia_frontal_min_m','exito','exito_sin_colision')))
 write(out/'impacto.csv',im,list(im[0]));status['parejas_tiempo_validas']=len(ta);status['ahorro_medio_s']=st.mean([a-b for a,b in zip(ta,tb)]) if ta else None;status['sd_ahorro_s']=st.stdev([a-b for a,b in zip(ta,tb)]) if len(ta)>1 else None
 criteria=[{'criterio':'exito_optimizado_ge_80_pct','valor':sum(r['success'] for r in c['optimized'])/10,'cumple':int(sum(r['success'] for r in c['optimized'])>=8),'nota':'Éxito reportado; colisiones se evalúan aparte.'},{'criterio':'cero_colisiones_optimizado','valor':sum(r['collision'] for r in c['optimized']),'cumple':int(sum(r['collision'] for r in c['optimized'])==0),'nota':'Solo campaña observada.'},{'criterio':'tiempo_entrega_inferior','valor':bm,'cumple':int(bm<am) if ta else None,'nota':f'{len(ta)}/10 parejas con éxito sin colisión en ambos; no equivale a todos los intentos.'},{'criterio':'distancia_frontal_observada_ge_10cm','valor':min(r['min_front_m'] for r in c['optimized']),'cumple':int(min(r['min_front_m'] for r in c['optimized'])>=.1),'nota':'Diagnóstico adicional, no sustituye restricción predicha de Fase D ni acredita separación lateral.'}]
 write(out/'criterios.csv',criteria,list(criteria[0]))
 status['estado']='COMPARACION_DISPONIBLE' if selection is not None else 'COMPARACION_PROVISIONAL_SIN_SELECCION_D'
 plot(pr,im,out,synthetic)
 if sim is not None:status['simulacion']=compare_sim(sim,pairs,out,synthetic)
 return finish('Comparación descriptiva; no certifica seguridad ni causalidad fuera de los escenarios ensayados.')
def plot(pr,im,out,synthetic):
 import matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
 fig,ax=plt.subplots(figsize=(8,4.5));good=[r for r in pr if r['comparable_tiempo_entrega']]
 for i,r in enumerate(good):ax.plot([0,1],[r['tiempo_inicial_s'],r['tiempo_optimizado_s']],marker='o',alpha=.7,label=r['pair_id'])
 ax.set(xticks=[0,1],xticklabels=['Inicial','Optimizada'],ylabel='Tiempo de entrega (s)',title=('PRUEBA SINTÉTICA — ' if synthetic else '')+f'Tiempo pareado: {len(good)}/10 parejas válidas');ax.grid(axis='y',alpha=.2)
 if good:ax.legend(ncol=2,fontsize=8)
 fig.tight_layout();fig.savefig(out/'comparacion.png',dpi=170);plt.close(fig)
def compare_sim(rows,pairs,out,synthetic):
 # Simulation uses a separate source and explicitly matched pair/campaign, never enters real dataset.
 if len(rows)!=20:return 'INCOMPLETA: se requieren 20 registros simulados emparejados'
 lookup={}
 for r in rows:
  k=(r['pair_id'],r['campaign'])
  if k in lookup:return 'DUPLICADOS_SIMULACION'
  lookup[k]=parse(r)
 diffs=[]
 for m,a,b in pairs:
  for k,real in zip(CAMPS,[a,b]):
   s=lookup.get((m['pair_id'],k))
   if not s or s.get('domain')!='simulation' or not s.get('source') or not s.get('sim_version') or any(s.get(x)!=real[x] for x in ['scenario_id','origin','destination','distance_source','vmax']) or any(not same(s.get(x),real[x]) for x in ['vmax_m_s','alpha','stop_mm']):return 'NO_COMPARABLE: revisar escenario, fuente, parámetros y procedencia'
   if any(s.get(x) not in (0,1) for x in ['success','collision']) or s['time_s'] is None or s['time_s']<=0 or s['min_front_m'] is None or s['min_front_m']<0 or s['replans'] is None or s['replans']<0 or s['replans']%1:return 'METRICAS_SIM_INVALIDAS'
   diffs.append((k,s,real))
 result=[]
 for k in CAMPS:
  ds=[(s,r) for campaign,s,r in diffs if campaign==k]
  for metric,key in [('tiempo_entrega_s','time_s'),('distancia_frontal_min_m','min_front_m'),('replanificaciones','replans'),('exito','success'),('colision','collision')]:
   valid=[(s[key],r[key]) for s,r in ds if metric!='tiempo_entrega_s' or (safe(s) and safe(r))];ss=[x for x,y in valid];rr=[y for x,y in valid];ma=st.mean(ss) if ss else None;mb=st.mean(rr) if rr else None;result.append({'campana':k,'metrica':metric,'n':len(valid),'media_sim':ma,'sd_sim':st.stdev(ss) if len(ss)>1 else None,'media_real':mb,'sd_real':st.stdev(rr) if len(rr)>1 else None,'brecha_real_menos_sim':mb-ma if valid else None,'MAE_sim_real':st.mean(abs(y-x) for x,y in valid) if valid else None})
 write(out/'sim_real.csv',result,list(result[0]))
 import matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
 fig,ax=plt.subplots(figsize=(7,4));t=[r for r in result if r['metrica']=='tiempo_entrega_s'];pos=list(range(len(t)))
 ax.bar([i-.18 for i in pos],[r['media_sim'] if r['media_sim'] is not None else float('nan') for r in t],width=.36,label='Simulación');ax.bar([i+.18 for i in pos],[r['media_real'] if r['media_real'] is not None else float('nan') for r in t],width=.36,label='Realidad');ax.set(xticks=pos,xticklabels=[('Inicial' if r['campana']=='baseline' else 'Optimizada')+f' (n={r["n"]})' for r in t],ylabel='Tiempo medio de entrega (s)',title=('PRUEBA SINTÉTICA — ' if synthetic else '')+'Simulación frente a realidad');ax.legend();fig.tight_layout();fig.savefig(out/'sim_real.png',dpi=170);plt.close(fig)
 return 'COMPARACION_DISPONIBLE'
def main():
 p=argparse.ArgumentParser();p.add_argument('--entrada',type=Path,default=ROOT/'datos/ordenes_auditadas.csv');p.add_argument('--parejas',type=Path,default=ROOT/'datos/parejas_plantilla.csv');p.add_argument('--seleccion',type=Path);p.add_argument('--simulacion',type=Path);p.add_argument('--salida',type=Path,default=ROOT/'resultados');p.add_argument('--confirmar-comparabilidad',action='store_true');a=p.parse_args();rows=read(a.entrada,REQ);manifest=read(a.parejas,['pair_id','scenario_id','baseline_id','optimized_id','evidence_note']);sim=read(a.simulacion,['pair_id','campaign','domain','source','sim_version','scenario_id','origin','destination','distance_source','vmax','vmax_m_s','alpha','stop_mm','time_s','min_front_m','replans','success','collision']) if a.simulacion else None;selection=json.loads(a.seleccion.read_text(encoding='utf-8')) if a.seleccion else None
 status=evaluate(rows,manifest,a.salida,a.confirmar_comparabilidad,selection,sim);status['sha256_entrada']=hashlib.sha256(a.entrada.read_bytes()).hexdigest();status['sha256_parejas']=hashlib.sha256(a.parejas.read_bytes()).hexdigest();status['sha256_seleccion']=hashlib.sha256(a.seleccion.read_bytes()).hexdigest() if a.seleccion else None;status['sha256_simulacion']=hashlib.sha256(a.simulacion.read_bytes()).hexdigest() if a.simulacion else None
 h=ROOT/'datos/diagnostico_tramos.csv'
 if h.exists():
  hist=read(h,['order_id','last_result']);counts=Counter(r['last_result'] for r in hist);write(a.salida/'diagnostico_historico.csv',[{'estado_terminal':k,'n':v,'pct':100*v/len(hist)} for k,v in counts.most_common()],['estado_terminal','n','pct']);status['ordenes_diagnostico_historico']=len(hist)
 dump(a.salida/'estado.json',status);print(json.dumps(status,ensure_ascii=False,indent=2))
if __name__=='__main__':main()
