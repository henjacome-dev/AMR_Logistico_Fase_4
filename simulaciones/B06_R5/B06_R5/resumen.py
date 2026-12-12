from pathlib import Path
import pandas as pd
O=Path(__file__).parent
rows=[];totals=[]
patterns=[('R5.0','r5_*_0.csv.gz'),('R5.1','r5_*_1.csv.gz'),('R5.2','r52_*_1.csv.gz'),('R5.3 con fondo','r53_*_1.csv.gz'),('R5.3 sin fondo','r53_*_0.csv.gz'),('R5.3b con fondo','r53b_*_1.csv.gz'),('R5.3b sin fondo','r53b_*_0.csv.gz')]
def summarize(d):
 safe=(d.parada>0)&(d.holgura_cm>=2.5)&(d.colision==0)&(d.nodo_falso==0)
 ok=d.exito_margen==1;t=d.loc[ok,'tiempo_s'];n=len(d)
 return dict(n=n,colisiones=int(d.colision.sum()),nodos_aceptados=int(d.nodo_aceptado.sum()),nodos_falsos=int(d.nodo_falso.sum()),exitos=int(ok.sum()),paradas_con_margen_sin_nodo_falso=int(safe.sum()),exito_pct=100*ok.mean(),exito_o_parada_pct=100*(ok|safe).mean(),holgura_min_cm=d.holgura_cm.min(),mediana_t_exito_s=t.median(),p95_t_exito_s=t.quantile(.95))
for m,pat in patterns:
 d=pd.concat([pd.read_csv(p) for p in sorted(O.glob(pat))],ignore_index=True)
 assert len(d)==1200 and not d.duplicated(['seed','escenario','id']).any()
 totals.append(dict(modelo=m,**summarize(d)))
 for (seed,esc),g in d.groupby(['seed','escenario']):rows.append(dict(modelo=m,seed=seed,escenario=esc,**summarize(g)))
pd.DataFrame(rows).to_csv(O/'resumen_por_semilla.csv',index=False)
pd.DataFrame(totals).to_csv(O/'resumen_global.csv',index=False)
print(pd.DataFrame(totals).to_string(index=False))
