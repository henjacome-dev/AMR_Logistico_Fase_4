import numpy as np,pandas as pd,math,sys
from pathlib import Path
from numba import njit,prange,set_num_threads
from experimento import adv,geom,ir,sonar,wrap,clip,lookup,LUT,INPUT,ray
from pf import init,update,estimate,propagate,risk
import base
O=Path(__file__).parent;V=base.V;DT=.05
@njit
def wallray(x,y,a):
 # Known free test rectangle; walls provide background echoes, not pose observations.
 d=400.;c=math.cos(a);s=math.sin(a)
 if c>1e-9:d=min(d,(120-x)/c)
 elif c< -1e-9:d=min(d,(-90-x)/c)
 if s>1e-9:d=min(d,(100-y)/s)
 elif s< -1e-9:d=min(d,(-100-y)/s)
 return d
@njit
def sonar_wall(x,y,a,k):
 sx=9. if k==0 else 7.;sy=0. if k==0 else (6. if k==1 else -6.);ang=0. if k==0 else (np.pi/4 if k==1 else -np.pi/4)
 xx=x+sx*math.cos(a)-sy*math.sin(a);yy=y+sx*math.sin(a)+sy*math.cos(a)
 return min(wallray(xx,yy,a+ang-np.pi/24),wallray(xx,yy,a+ang),wallray(xx,yy,a+ang+np.pi/24))
@njit
def run(p,seed,lut,background):
 np.random.seed(seed);P,W=init();gf,gr,ga,drift,pivot,ex,ey,et,bx,by,off,half=p[:12];x=bx-34+ex;y=ey;a=et*np.pi/180
 ll=0.;rr=0.;t=0.;md,hit=geom(x,y,a,bx,by);stop=0;first=-1;node=False;accepted=False;false=False;route=False;nt=-1.;it=0;echoes=0;inf=0;idx=0;bs=np.random.normal(0,.3,3);r=np.full(3,101.);frontlast=20.;riskmax=0.;prob=0.;phase=0;lastphase=0;turn=0.;travel=0.;stable=0;line_streak=0;approach=False;cand=False;edgeL=-1.;edgeR=-1.;prevb=0;obsstart=0.;n111=0;nvalid=0;exitcount=0;lastline=0.;ctr=0.;u=0.;lost=0;age=0.;last_e=0.
 for it in range(2200):
  lastphase=phase
  btrue,ixtrue,iytrue=ir(x,y,a,off,half);b=btrue
  if np.random.random()<.01:b^=1<<np.random.randint(0,3)
  if it%4==0:
   for k in range(3):
    q=sonar(x,y,a,bx,by,k);wall=sonar_wall(x,y,a,k) if background else 401.;obs=min(q if q<101 else 401.,wall)
    if obs<=400 and np.random.random()>.06:
     obs+=np.random.normal()*.45+bs[k]
     if np.random.random()<.025:obs+=np.random.normal()*5
     if 2<=obs<=400:
      if k==0:frontlast=obs;age=0.
      # Distant background readings not used as point observations of the box.
      r[k]=obs if obs<=50 else 101.;echoes+=1
     else:r[k]=101.
    else:r[k]=101.
   update(P,W,r,b)
  age+=DT
  hx,hy,ha=estimate(P,W)
  if phase==0:
   # In-place turn; terminate within expected half-turn window on IR line capture.
   err=wrap(np.pi-ha);_,fw=lookup(lut,0.,0.,err/.3);inf+=1
   v=0.;w=clip(1.6*err+.35*fw,-.75,.75)
   if turn<2.55:w=max(w,.55)
   if turn>3.8 and abs(err)>.25:stop=3;break
   stable=stable+1 if b==2 and turn>2.55 and abs(err)<.25 else 0
   if stable>=6:phase=1;stable=0;prevb=b;line_streak=0;travel=0.;lastline=t
  else:
   # Native IR alignment, no free reverse. Slow down at uncertain patterns.
   e=0.
   if b in (4,6):e=-1.
   elif b in (1,3):e=1.
   # Direct fuzzy correction from IR lateral error and estimated angular error.
   fv,fw=lookup(lut,0.,e,wrap(np.pi-ha)/.22);inf+=1
   # IR priority: heading estimate only supplies weak bounded damping.
   if e!=0:last_e=e
   w=clip(.75*e+.30*fw+clip(.45*wrap(np.pi-ha),-.12,.12),-.85,.85);v=3.6
   if b==2:w=clip(.25*wrap(np.pi-ha),-.08,.08)
   if b in (3,6):w*=.65
   if b==0:
    v=1.5;w=clip(.45*last_e+.15*hy,-.65,.65)
   if b in (5,7):v=2.2;w=clip(.25*wrap(np.pi-ha),-.08,.08)
   if b==2:lastline=t
   if t-lastline>3.0:stop=5;break
   # Guard: actual firmware retains last valid close reading on NO_ECHO.
   # Never clear a close reading from silence. A valid >20cm echo is required.
   if frontlast<=20:
    v=0.;w=0.;ctr+=DT
    if ctr>1.5:stop=1;break
   else:ctr=0.
   if travel>49 or hx<-53:stop=4;break
   if not cand:
    line_streak=line_streak+1 if b==2 else line_streak
    if line_streak>=6:approach=True
    if approach:
     if b&4 and not prevb&4:edgeL=travel
     if b&1 and not prevb&1:edgeR=travel
     if b==7 and edgeL>=0 and edgeR>=0 and abs(edgeL-edgeR)<=.55 and 10<=travel<=45:
      cand=True;obsstart=travel;n111=0;nvalid=0;exitcount=0
   if cand:
    if b==7:
     n111+=1
     if btrue==7 and abs(ixtrue+45)<=2 and abs(iytrue)<=2 and abs(wrap(a-np.pi))<=8*np.pi/180:nvalid+=1
    exitcount=exitcount+1 if b==2 else 0
    if exitcount>=6:
     mass=0.
     for k in range(len(W)):
      if abs(P[k,0]+P[k,10]*math.cos(P[k,2])+45)<=12 and abs(P[k,1])<=7:mass+=W[k]
     if n111>=5 and mass>=.98 and abs(wrap(ha-np.pi))<=.12 and travel-obsstart<=9:
      accepted=True;node=nvalid>=3 and nvalid>=.65*n111;false=not node;nt=t;prob=mass;route=node and btrue==2 and abs(y)<=2 and abs(wrap(a-np.pi))<=8*np.pi/180;break
     cand=False;approach=False;line_streak=0;edgeL=-1.;edgeR=-1.
    elif travel-obsstart>10:cand=False;approach=False;line_streak=0;edgeL=-1.;edgeR=-1.
   prevb=b
  scale=max(1.,(abs(v)+7*abs(w))/V);v/=scale;w/=scale
  if it%2==0:
   rrisk=risk(P,W,v,w,.2+max(abs(ll),abs(rr))/40.);riskmax=max(riskmax,rrisk)
   if rrisk>.025:stop=2;break
  ll+=clip(v-7*w-ll,-40*DT,40*DT);rr+=clip(v+7*w-rr,-40*DT,40*DT);vv=(ll+rr)/2;ww=(rr-ll)/14
  idx=0 if phase==0 else 1
  sr=((gf if vv>=0 else gr)+p[12+idx])*vv*DT+pivot*7*ww*DT;ar=(ga+p[20+idx])*ww*DT+drift*np.pi/180*vv*DT
  x,y,a=adv(x,y,a,sr,ar);propagate(P,vv,ww,DT);t+=DT
  if phase==0:turn+=ww*DT
  else:travel+=max(0.,vv)*DT
  d,hit=geom(x,y,a,bx,by);md=min(md,d)
  if hit:first=phase;break
  if it==2199:stop=3
 # Full deceleration, then audit final line state. No truth-based control.
 if not hit:
  for k in range(20):
   ll+=clip(-ll,-40*DT,40*DT);rr+=clip(-rr,-40*DT,40*DT);vv=(ll+rr)/2;ww=(rr-ll)/14
   sr=((gf if vv>=0 else gr)+p[12+idx])*vv*DT+pivot*7*ww*DT;ar=(ga+p[20+idx])*ww*DT+drift*np.pi/180*vv*DT
   x,y,a=adv(x,y,a,sr,ar);t+=DT;d,hit=geom(x,y,a,bx,by);md=min(md,d)
   if hit:first=phase;break
   if abs(ll)+abs(rr)<1e-8:break
  if route:
   btrue,_,_=ir(x,y,a,off,half);route=btrue==2 and abs(y)<=2 and abs(wrap(a-np.pi))<=8*np.pi/180
 return np.array([hit,stop,first,md,accepted,node,false,route and not hit,route and not hit and md>=2.5,nt,t,inf,echoes,x,y,a,lastphase,riskmax,prob])
@njit(parallel=True)
def batch(P,seeds,lut,background):
 out=np.empty((len(P),19))
 for i in prange(len(P)):out[i]=run(P[i],seeds[i],lut,background)
 return out
COLS=['colision','parada','primera_colision','holgura_cm','nodo_aceptado','nodo_valido','nodo_falso','ruta_valida','exito_margen','tiempo_nodo_s','tiempo_s','inferencias','ecos','x_final','y_final','theta_final','fase_final','riesgo_max','posterior_nodo']
if __name__=='__main__':
 limit=int(sys.argv[1]);seeds=[int(i) for i in sys.argv[2:]] or [4512026,7812026,5512027];set_num_threads(5)
 for seed in seeds:
  if (O/f'inputs_{seed}.csv').exists():df=pd.read_csv(O/f'inputs_{seed}.csv',float_precision='round_trip')
  elif seed in (4512026,7812026):df=pd.read_csv(O.parent/'B06_MC_realimentado'/f'baseline_{seed}.csv.gz')
  else:
   rng=np.random.default_rng(seed);base.run('nominal',base.P['nominal'],1,rng);df=pd.concat([pd.DataFrame(base.run(name,base.P[name],5000,rng)[0]) for name in ['bajo','medio','alto','sesgo']],ignore_index=True)
  for c,(name,g) in enumerate(df.groupby('escenario',sort=False)):
   g=g.iloc[:limit];ss=np.random.default_rng(np.random.SeedSequence([seed,c,815])).integers(1,2**31-1,len(g));
   for bg in (True,False):
    a=pd.DataFrame(batch(g[INPUT].to_numpy(),ss,LUT,bg),columns=COLS);a.insert(0,'id',g.id.to_numpy());a.insert(0,'escenario',name);a.insert(0,'seed',seed);a.insert(0,'fondo',int(bg));a.to_csv(O/f'r53b_{seed}_{name}_{int(bg)}.csv.gz',index=False)
    print(seed,name,bg,len(a),'hit',int(a.colision.sum()),'ok',int(a.exito_margen.sum()),'false',int(a.nodo_falso.sum()),'safe',int(((a.parada>0)&(a.holgura_cm>=2.5)&(a.colision==0)).sum()),'min',a.holgura_cm.min(),'phase',a.fase_final.value_counts().to_dict(),'stop',a.parada.value_counts().to_dict(),flush=True)
