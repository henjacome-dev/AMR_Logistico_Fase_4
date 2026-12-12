import numpy as np,pandas as pd,math
from pathlib import Path
from numba import njit,prange
import opt,base
from experimento import adv,geom,ir,wrap,clip,lookup,LUT,INPUT
O=Path(__file__).parent; V=base.V; DT=.025
# reference uniformly spaced in wheel-equivalent path length
paths=opt.paths(65,26,17.7,52,-.85); refs=[]; durations=[]
for i in (0,1,2): paths[i][:,0]-=11.5
paths[3][:,0]=np.linspace(paths[2][-1,0],22.5,len(paths[3]))
for p in paths:
 d=np.diff(p,axis=0); l=np.r_[0,np.cumsum(np.linalg.norm(d[:,:2],axis=1)+7*abs(d[:,2]))]; T=l[-1]/V/.48; n=max(1,math.ceil(T/DT)); q=np.linspace(0,l[-1],n+1); refs.append(np.array([np.interp(q,l,p[:,k]) for k in range(3)]).T); durations.append(n*DT)
R=np.zeros((9,max(map(len,refs)),3)); sizes=np.array([len(a)-1 for a in refs]);
for j,a in enumerate(refs):R[j,:len(a)]=a
@njit
def run(p,noise,ref,ns,lut,deadline):
 gf,gr,ga,drift,pivot,ex,ey,et,bx,by,off,half=p[:12]; x=bx-22.5+ex-11.5;y=ey;a=et*np.pi/180
 hx=x+noise[0,0]*.18;hy=y+noise[0,1]*.18;ha=a+noise[0,2]*.00873;bbx=bx+noise[0,3]*.20;bby=by+noise[0,4]*.20
 # camera model: 20 Hz, independent noise, 3% dropout, 50 ms hold; box estimate averaged static calibration, error fixed per run
 off_est=off+.10*noise[0,0]
 t=0.; min_d,hit=geom(x,y,a,bx,by); stop=0; first=-1; accepted=False; node=False; nt=-1.; false=False; ll=0.;rr=0.;streak=0; true_streak=0; exitst=0; age=0.; it=0; fx=0.;fy=0.;fa=0.; ninf=0; track=0
 for j in range(9):
  if stop or hit:break
  idx=j if j<6 else (5 if j==6 else j-1)
  sign=-1. if j in (5,6) else 1.
  rotating=j in (0,4,7)
  n=ns[j];hold=0
  for i in range(n+600):
   if t>=deadline and not accepted:stop=4;break
   # sample sensor at 20 Hz; hold on dropout, propagate through commanded wheel increments
   if it%2==0:
    k=min(it//2,noise.shape[0]-1)
    if noise[k,5]>.03:
     hx=.30*hx+.70*(x+.18*noise[k,0]);hy=.30*hy+.70*(y+.18*noise[k,1]);ha+=.70*wrap(a+.00873*noise[k,2]-ha);age=0.
    b,_,_=ir(x,y,a,off,half)
    if noise[k,6]<.01:b^=1
    streak=streak+1 if b==7 else 0
    exitst=exitst+1 if b==2 else 0
   age+=DT
   if age>.25:stop=2;break
   # tracking reference plus hold at final point; endpoint progression only after convergence
   z=min(i,n-1);r=ref[j,z];rn=ref[j,z+1];goal=ref[j,n]; dx=r[0]-hx;dy=r[1]-hy;ea=wrap(r[2]-ha)
   gx=45.+off_est if j==5 else goal[0]
   if i>=n: dx=gx-hx;dy=goal[1]-hy;ea=wrap(goal[2]-ha)
   ep=(dx*math.cos(ha)+dy*math.sin(ha));ec=(-dx*math.sin(ha)+dy*math.cos(ha))
   v0=0. if i>=n or rotating else sign*math.hypot(rn[0]-r[0],rn[1]-r[1])/DT
   w0=0. if i>=n else wrap(rn[2]-r[2])/DT
   # Mamdani bounded additive corrections; proportional outer tracking, symmetric sign treatment in reverse
   fv,fw=lookup(lut,ep/2,sign*ec/2,ea/.18);ninf+=1
   if rotating:
    v=clip(1.2*ep,-1.8,1.8);w=w0+2.8*ea+.35*fw
   else:
    v=v0+3.0*ep+1.8*fv;w=w0+3.4*ea+sign*.65*ec+.45*fw
    if i>=n and abs(ep)<.15:v=0.
   scale=max(1.,(abs(v)+7*abs(w))/V);v/=scale;w/=scale
   # robust supervisor using measured pose and measured box, NOT true clearance
   d0,_=geom(hx,hy,ha,bbx,bby);horizon=.15+max(abs(ll),abs(rr))/55.
   for f in (.33,.67,1.):
    px,py,pa=adv(hx,hy,ha,v*horizon*f,w*horizon*f);dd,_=geom(px,py,pa,bbx,bby);d0=min(d0,dd)
   if d0<3.4:stop=1;break
   # slew-limited wheels and same sampled mechanical perturbations
   ll+=clip(v-7*w-ll,-55*DT,55*DT);rr+=clip(v+7*w-rr,-55*DT,55*DT);vv=(rr+ll)/2;ww=(rr-ll)/14
   sr=((gf if vv>=0 else gr)+p[12+idx])*vv*DT+pivot*7*ww*DT;ar=(ga+p[20+idx])*ww*DT+drift*np.pi/180*vv*DT
   x,y,a=adv(x,y,a,sr,ar);hx,hy,ha=adv(hx,hy,ha,vv*DT,ww*DT);t+=DT;it+=1
   d,hit=geom(x,y,a,bx,by);min_d=min(min_d,d)
   if hit:first=j;break
   btrue,ix,iy=ir(x,y,a,off,half)
   true_streak=true_streak+1 if btrue==7 else 0
   if i>=n:
    epos=math.hypot(gx-hx,goal[1]-hy);eang=abs(wrap(goal[2]-ha))
    good=epos<(2.5 if rotating else (2.0 if j<5 or j==6 else .65)) and eang<.045
    if j==5:
     _,hix,hiy=ir(hx,hy,ha,off_est,2.);good=good and streak>=6 and abs(hix-45)<.65 and abs(hiy)<.65 and eang<.035
    if j==8:good=good and exitst>=3
    hold=hold+1 if good else 0
    if hold>=(8 if j==5 else 4):
     if j==5:
      accepted=True;nt=t;node=true_streak>=3 and abs(ix-45)<=2 and abs(iy)<=2 and abs(wrap(a-np.pi))<=8*np.pi/180;false=not node
     if j==8:track=int(btrue==2 and abs(y)<=2 and abs(wrap(a))<=8*np.pi/180)
     break
    if i==n+599:stop=3
 # brake after stop using measured dynamics not instantaneous
 if stop and not hit:
  for k in range(20):
   ll+=clip(-ll,-55*DT,55*DT);rr+=clip(-rr,-55*DT,55*DT);vv=(ll+rr)/2;ww=(rr-ll)/14
   sr=((gf if vv>=0 else gr)+p[12+idx])*vv*DT+pivot*7*ww*DT;ar=(ga+p[20+idx])*ww*DT+drift*np.pi/180*vv*DT
   x,y,a=adv(x,y,a,sr,ar);t+=DT;d,hit=geom(x,y,a,bx,by);min_d=min(min_d,d)
   if hit:first=j;break
   if abs(ll)+abs(rr)<1e-8:break
 route=accepted and node and track==1 and not hit and stop==0
 return np.array([hit,stop,first,min_d,accepted,node,false,route,route and min_d>=2.5,nt,t,ninf,x,y,a])
@njit(parallel=True)
def batch(P,noise,ref,ns,lut,deadline):
 out=np.empty((len(P),15))
 for i in prange(len(P)):out[i]=run(P[i],noise[i],ref,ns,lut,deadline)
 return out
COLS=['colision','parada','primera_colision','holgura_cm','nodo_aceptado','nodo_valido','nodo_falso','ruta_valida','exito_margen','tiempo_nodo_s','tiempo_s','inferencias','x_final','y_final','theta_final']
if __name__=='__main__':
 import sys
 limit=int(sys.argv[1]) if len(sys.argv)>1 else 5000
 for seed in [4512026,7812026,5512027]:
  if seed in (4512026,7812026): df=pd.read_csv(O.parent/'B06_MC_realimentado'/f'baseline_{seed}.csv.gz')
  else:
   rng=np.random.default_rng(seed);base.run('nominal',base.P['nominal'],1,rng);df=pd.concat([pd.DataFrame(base.run(name,base.P[name],5000,rng)[0]) for name in ['bajo','medio','alto','sesgo']],ignore_index=True)
  for code,(name,g) in enumerate(df.groupby('escenario',sort=False)):
   g=g.iloc[:limit]; rng=np.random.default_rng(np.random.SeedSequence([seed,code,619]));noise=rng.normal(size=(len(g),1800,7)).astype('float32');noise[:,:,5:]=rng.random((len(g),1800,2),dtype=np.float32)
   for deadline in [100.]:
    out=batch(g[INPUT].to_numpy(),noise,R,sizes,LUT,deadline);a=pd.DataFrame(out,columns=COLS);a.insert(0,'id',g.id.to_numpy());a.insert(0,'escenario',name);a.insert(0,'seed',seed);a.insert(0,'deadline',deadline);a.to_csv(O/f'v4_{seed}_{name}_{int(deadline)}.csv.gz',index=False)
    print(seed,name,deadline,len(a), 'coll',int(a.colision.sum()),'ok',int(a.exito_margen.sum()),'route',int(a.ruta_valida.sum()),'false',int(a.nodo_falso.sum()),'stop',int((a.parada>0).sum()),'safe stop',int(((a.parada>0)&(a.holgura_cm>=2.5)&(a.colision==0)).sum()),'time',a.loc[a.nodo_valido==1,'tiempo_nodo_s'].median(),flush=True)
