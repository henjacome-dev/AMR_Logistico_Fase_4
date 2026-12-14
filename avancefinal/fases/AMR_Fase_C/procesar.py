"""AMR: auditoría conservadora de órdenes RC25 y CSV compatibles. Python 3.10+, sin dependencias."""
import argparse,csv,json,math,statistics,collections,pathlib,itertools
P=pathlib.Path
SPEED={'LOW':.11121749,'MEDIUM':.14187874,'HIGH':.17253999}
ALPHAS=(.8,1.,1.2)
FIELDS=['order_id','utc','origin','destination','vmax','vmax_m_s','alpha','stop_mm','time_s','min_front_m','min_raw_m','distance_source','collision','replans','success','reason','firmware','metrics_complete','campaign','scenario_id','fuzzy_active','configuration_id','source','quality','issues']
ALIASES={'order_id':('orden','id_orden'),'origin':('origen',),'destination':('destino',),'vmax':('perfil',),'vmax_m_s':('velocidad_max_m_s',),'alpha':('escala','factor_escala'),'time_s':('tiempo_s','tiempo_total_s'),'min_front_m':('distancia_min_m','distancia_minima_m'),'collision':('colision',),'replans':('replanificaciones',),'success':('exito',),'firmware':('version_firmware',),'campaign':('campana',)}
def num(v):
 try:
  x=float(str(v).replace(',','.'));return x if math.isfinite(x) else None
 except (ValueError,TypeError):return None
def flag(v):
 s=str(v).strip().lower()
 return 1 if s in ('1','true','yes','si','sí') else 0 if s in ('0','false','no') else None
def readcsv(p):
 with p.open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
def write(p,rows,fields):
 with p.open('w',encoding='utf-8',newline='') as f:
  w=csv.DictWriter(f,fieldnames=fields,extrasaction='ignore');w.writeheader();w.writerows(rows)
def canonical(r,src):
 d={k:r.get(k,'') for k in FIELDS}
 for k,aa in ALIASES.items():
  if d[k]=='':d[k]=next((r[a] for a in aa if r.get(a,'')!=''),'')
 d['source']=src;d['vmax']=str(d['vmax']).upper();d['order_id']=str(d['order_id']).strip()
 for k in ('vmax_m_s','alpha','stop_mm','time_s','min_front_m','min_raw_m','replans'):d[k]=num(d[k])
 for k in ('collision','success','metrics_complete','fuzzy_active'):d[k]=flag(d[k])
 return d
def audit(d):
 issues=[]
 for k in ('order_id','origin','destination','firmware','configuration_id','scenario_id','campaign'):
  if not d[k]:issues.append('missing_'+k)
 if d['vmax'] not in SPEED:issues.append('unknown_profile')
 if d['vmax_m_s'] is None or d['vmax_m_s']<=0:issues.append('invalid_speed')
 if d['alpha'] is None or d['alpha']<=0:issues.append('invalid_alpha')
 elif d['campaign']=='factorial' and not any(abs(d['alpha']-a)<1e-6 for a in ALPHAS):issues.append('alpha_not_factorial')
 if d['time_s'] is None or d['time_s']<=0:issues.append('invalid_time')
 if d['min_front_m'] is None or d['min_front_m']<0:issues.append('missing_or_invalid_distance')
 if d['collision'] is None:issues.append('collision_unverified')
 if d['success'] is None:issues.append('success_unknown')
 if d['replans'] is None or d['replans']<0 or d['replans']%1:issues.append('invalid_replans')
 if d['metrics_complete']!=1:issues.append('metrics_incomplete')
 if d['fuzzy_active']!=1:issues.append('fuzzy_effect_unverified')
 if d['campaign'] not in ('factorial','validation','baseline','optimized'):issues.append('campaign_unknown')
 if d.get('_conflicts'):issues.append('conflicting_sources:'+','.join(d['_conflicts']))
 d['issues']=';'.join(issues);d['quality']='eligible' if not issues else 'review';return d

def run(inp,out):
 out.mkdir(parents=True,exist_ok=True); rows={};diagnostics=[];inventory=[];errors=[];partials=[];annotations={}
 for p in sorted(inp.rglob('*.csv')):
  if p.name=='confirmaciones.csv':
   for r in readcsv(p):annotations[r['order_id']]=r
 for p in sorted(inp.rglob('*')):
  if not p.is_file() or p.suffix.lower() not in ('.csv','.json') or p.name=='confirmaciones.csv':continue
  try:
   if p.suffix.lower()=='.json':
    obj=json.loads(p.read_text(encoding='utf-8-sig'))
    if not isinstance(obj,dict) or not isinstance(obj.get('summary'),dict):
     partials.append({'source':p.name,'order_id':obj.get('order_id','') if isinstance(obj,dict) else '', 'status':'no_final_summary'});inventory.append({'file':p.name,'type':'partial_or_other_json','rows':1});continue
    raw=[obj['summary']]
   else:raw=readcsv(p)
   if not raw:inventory.append({'file':p.name,'type':'empty','rows':0});continue
   keys=set(raw[0]); is_order=bool(keys&{'order_id','id_orden','orden'}) and bool(keys&{'time_s','tiempo_s','tiempo_total_s'})
   if not is_order:
    typ='turns' if 'estado_giro' in keys else 'legs' if 'fin_tramo' in keys else 'track_template' if 'ensayo' in keys else 'turn_evidence' if 'confirmacion_010_ms' in keys else 'other'
    inventory.append({'file':p.name,'type':typ,'rows':len(raw)})
    if typ=='legs':
     by=collections.defaultdict(list)
     for r in raw:by[r['orden']].append(r)
     for oid,legs in by.items():
      legs.sort(key=lambda r:num(r['tramo']) or 0);diagnostics.append({'order_id':oid,'firmware':legs[-1]['firmware'],'legs':len(legs),'checkpoints':sum(r['fin_tramo']=='obstacle_checkpoint' for r in legs),'last_result':legs[-1]['fin_tramo'],'source':p.name})
    continue
   inventory.append({'file':p.name,'type':'order_summary','rows':len(raw)})
   for i,r in enumerate(raw):
    d=canonical(r,f'{p.name}:{i+1}');key=d['order_id'] or f'{p.name}:{i+1}:missing_id'
    if key in rows:
     old=rows[key];conflicts=[]
     for k in FIELDS:
      if k in ('source','quality','issues'):continue
      a,b=old[k],d[k]
      if a in ('',None):old[k]=b
      elif b not in ('',None) and a!=b:conflicts.append(k)
     old['source']+='|'+d['source'];old['_conflicts']=sorted(set(old.get('_conflicts',[])+conflicts))
    else:rows[key]=d
  except (OSError,ValueError,KeyError,TypeError) as e:errors.append({'file':p.name,'error':str(e)})
 for key,d in rows.items():
  a=annotations.get(d['order_id'],{})
  for k in ('collision','fuzzy_active','campaign','scenario_id','configuration_id'):
   if a.get(k,'')!='':
    v=flag(a[k]) if k in ('collision','fuzzy_active') else a[k]
    if d[k] not in ('',None) and d[k]!=v:d.setdefault('_conflicts',[]).append(k)
    else:d[k]=v
  audit(d)
 allrows=list(rows.values());eligible=[r for r in allrows if r['quality']=='eligible'];factor=[r for r in eligible if r['campaign']=='factorial'];train=[r for r in factor if r['success']==1 and r['collision']==0]
 # Keep failures in coverage but not ordinary successful-time regression.
 cov=[]
 for v,a in itertools.product(SPEED,ALPHAS):
  rr=[r for r in factor if r['vmax']==v and abs(r['alpha']-a)<1e-6];n=len(rr);cov.append({'vmax':v,'alpha':a,'required':3,'eligible_attempts':n,'success_no_collision':sum(r['success']==1 and r['collision']==0 for r in rr),'remaining':max(0,3-n)})
 # IQR flags are advisory only; do not remove observations.
 outliers=[]
 for k in ('time_s','min_front_m'):
  for v,a in itertools.product(SPEED,ALPHAS):
   rr=[r for r in train if r['vmax']==v and abs(r['alpha']-a)<1e-6]
   if len(rr)<4:continue
   q1,_,q3=statistics.quantiles([r[k] for r in rr],n=4,method='inclusive');lo=q1-1.5*(q3-q1);hi=q3+1.5*(q3-q1)
   for r in rr:
    if not lo<=r[k]<=hi:outliers.append({'order_id':r['order_id'],'variable':k,'value':r[k],'low':lo,'high':hi})
 write(out/'ordenes_auditadas.csv',allrows,FIELDS);write(out/'ordenes_elegibles.csv',eligible,FIELDS);write(out/'regresion_candidatas.csv',train,FIELDS);write(out/'cobertura_factorial.csv',cov,list(cov[0]));write(out/'diagnostico_tramos.csv',diagnostics,['order_id','firmware','legs','checkpoints','last_result','source']);write(out/'inventario.csv',inventory,['file','type','rows']);write(out/'atipicos_revision.csv',outliers,['order_id','variable','value','low','high']);write(out/'parciales.csv',partials,['source','order_id','status']);write(out/'errores_importacion.csv',errors,['file','error'])
 summary={'summaries_unique':len(allrows),'eligible':len(eligible),'factorial_eligible':len(factor),'factorial_covered_slots':sum(min(3,r['eligible_attempts']) for r in cov),'factorial_remaining':sum(r['remaining'] for r in cov),'regression_candidates':len(train),'diagnostic_orders':len({r['order_id'] for r in diagnostics}),'diagnostic_legs':sum(r['legs'] for r in diagnostics),'diagnostic_turns':sum(r['rows'] for r in inventory if r['type']=='turns'),'partial_json':len(partials),'errors':len(errors),'note':'Coverage counts attempts, not successes; review comparability and independence before training.'}
 (out/'resumen.json').write_text(json.dumps(summary,indent=2,ensure_ascii=False),encoding='utf-8');print(json.dumps(summary,indent=2,ensure_ascii=False));return summary
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--entrada',type=P,default=P('entrada'));p.add_argument('--salida',type=P,default=P('resultados'));a=p.parse_args();run(a.entrada,a.salida)
