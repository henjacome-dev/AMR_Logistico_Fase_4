import csv, re, pathlib
import numpy as np
P=pathlib.Path(__file__).resolve().parent
# Physical distance mm and alpha*10; includes overlaps, shoulders and saturation.
CASES=[(0,10),(200,10),(300,10),(350,10),(450,10),(600,10),(650,10),(800,10),(360,8),(1200,12)]
IN=np.array([[0,0,20,40],[25,45,45,70],[55,80,100,100]],dtype=float)
OUT=np.array([[8.055624,11.121749,11.121749,14.187874],[11.121749,14.187874,14.187874,17.253999],[14.187874,17.253999,17.253999,20.320124]])
def mf(x,p):
 a,b,c,d=p; x=np.asarray(x,dtype=float)
 l=np.ones_like(x) if a==b else (x-a)/(b-a)
 r=np.ones_like(x) if c==d else (d-x)/(d-c)
 return np.clip(np.minimum(np.minimum(l,r),1),0,1)*(x>=a)*(x<=d)
def evaluate(mm,alpha10):
 x=np.clip(mm/alpha10,0,100)
 mu=np.array([mf(x,p) for p in IN]); y=np.linspace(OUT.min(),OUT.max(),100001)
 agg=np.max([np.minimum(m,mf(y,p)) for m,p in zip(mu,OUT)],axis=0)
 v=np.trapezoid(y*agg,y)/np.trapezoid(agg,y)
 return x,*mu,v
if __name__=='__main__':
 with (P/'referencia_numerica.csv').open('w',newline='') as f:
  w=csv.writer(f); w.writerow(['id','mm','alpha10','cm_normalizado','mu_cerca','mu_media','mu_lejos','referencia_cm_s']);
  for i,(mm,a) in enumerate(CASES,1): w.writerow([i,mm,a,*[f'{v:.9f}' for v in evaluate(mm,a)]])
 # test monotonicity and coverage across full universe
 vals=np.array([evaluate(x*10,10)[-1] for x in np.linspace(0,100,501)])
 assert np.all(np.diff(vals)>=-1e-7) and np.all(np.isfinite(vals))
 print('Referencia numérica: 10 casos, 501 puntos monótonos y finitos.')
