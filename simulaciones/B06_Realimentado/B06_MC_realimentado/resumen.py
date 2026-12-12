import pandas as pd,numpy as np, json
from pathlib import Path
O=Path(__file__).parent
rows=[];pairs=[]
for seed in (4512026,7812026):
 b=pd.read_csv(O/f'baseline_{seed}.csv.gz'); data=pd.concat([pd.read_csv(f) for f in O.glob(f'result_{seed}_*.csv.gz')]);
 for name in ['bajo','medio','alto','sesgo','total']:
  a=b if name=='total' else b[b.escenario==name]; d=data if name=='total' else data[data.escenario==name];a=a.sort_values(['escenario','id']);n=len(a)
  rows.append(dict(seed=seed,escenario=name,modelo=0,n=n,colisiones=int(a.colision.sum()),paradas=0,exitos=int((a.resultado=='exito_geometrico').sum()),ruta=int((a.ruta_valida&~a.colision).sum()),margen_bajo=int((a.holgura_min_cm<2.5).sum()),nodo_aceptado=None,nodo_falso=None,parada_nodo=None,parada_geometrica=None,paradas_margen_ok=None,tiempo_nodo_med=None))
  for m in [1,2,3]:
   c=d[d.modelo==m].sort_values(['escenario','id']); assert list(zip(a.escenario,a.id))==list(zip(c.escenario,c.id));
   stop=c.stop_code>=0
   rows.append(dict(seed=seed,escenario=name,modelo=m,n=n,colisiones=int(c.colision.sum()),paradas=int(stop.sum()),exitos=int(c.exito_margen.sum()),ruta=int(c.ruta_valida.sum()),margen_bajo=int((c.holgura_cm<2.5).sum()),nodo_aceptado=int(c.nodo_aceptado.sum()) if m==3 else None,nodo_falso=int(c.nodo_falso.sum()) if m==3 else None,parada_nodo=int((c.stop_code==3).sum()),parada_geometrica=int((c.stop_code==1).sum()),paradas_margen_ok=int((stop&(c.holgura_cm>=2.5)).sum()),tiempo_nodo_med=float(c.tiempo_nodo_s.median())))
   for met,old,new in [('colision',a.colision.to_numpy(int),c.colision.to_numpy(int)),('exito',(a.resultado=='exito_geometrico').to_numpy(int),c.exito_margen.to_numpy(int))]:
    diff=new-old;delta=diff.mean()*100;se=diff.std(ddof=1)/np.sqrt(n)*100
    pairs.append(dict(seed=seed,escenario=name,modelo=m,metrica=met,delta_pp=delta,ci_lo=delta-1.96*se,ci_hi=delta+1.96*se,antes_si_despues_no=int((diff==-1).sum()),antes_no_despues_si=int((diff==1).sum())))
r=pd.DataFrame(rows);p=pd.DataFrame(pairs);r.to_csv(O/'resumen.csv',index=False);p.to_csv(O/'comparacion_pareada.csv',index=False);print(r[r.escenario=='total'].to_string(index=False));print(p[(p.escenario=='total')&(p.modelo>=2)].to_string(index=False));print(r[r.modelo==3].to_string(index=False))
