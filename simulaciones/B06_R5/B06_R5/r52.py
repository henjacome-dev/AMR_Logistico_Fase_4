import numpy as np,pandas as pd,math,sys
from pathlib import Path
from numba import njit,prange,set_num_threads
from experimento import adv,geom,ir,sonar,wrap,clip,lookup,LUT,INPUT
from pf import init,update,estimate,propagate,post,audit,risk
import opt,base
O=Path(__file__).parent;V=base.V;DT=.05
@njit
def run(p,seed,mode,R,ns,lut,strict):
 np.random.seed(seed);P,W=init();gf,gr,ga,drift,pivot,ex,ey,et,bx,by,off,half=p[:12];x=bx-34+ex;y=ey;a=et*np.pi/180
 ll=0.;rr=0.;t=0.;md,hit=geom(x,y,a,bx,by);stop=0;first=-1;node=False;accepted=False;false=False;route=False;nt=-1.;streak=0;exitst=0;it=0;echoes=0;inf=0;idx=0;j=0;bs=np.random.normal(0,.3,3);r=np.full(3,101.);riskmax=0.;prob=0.
 nph=4;nodephase=3;exitphase=3; edgeL=-1.;edgeR=-1.; travelled=0.; line_streak=0; approach=False; cand=False; cands=0; validcount=0; totalcount=0; auditcandidate=False; candidate_valid=False; current111=0; exitcount=0; prevb=0; candx=0.; candy=0.; canda=0.; caudit=False; obsstart=-1.; obsstop=-1.; lastphase=0
 for j in range(nph):
  if hit or stop:break
  lastphase=j;idx=min(j,7);sign=1.;rotating=j in (0,2);n=ns[j];hold=0;streak=0;exitst=0
  for i in range(n+500):
   btrue,ixtrue,iytrue=ir(x,y,a,off,half);b=btrue
   if np.random.random()<.01:b^=1<<np.random.randint(0,3)
   streak=streak+1 if b==7 else 0;exitst=exitst+1 if b==2 else 0
   if it%4==0:
    for k in range(3):
     q=sonar(x,y,a,bx,by,k)
     if q<100 and np.random.random()>.06:
      q+=np.random.normal()*.45+bs[k]
      if np.random.random()<.025:q+=np.random.normal()*5
      r[k]=q if 2<=q<=100 else 101.
     else:r[k]=101.
     echoes+=int(r[k]<100)
    update(P,W,r,b)
   hx,hy,ha=estimate(P,W)
   z=min(i,n-1);ref=R[j,z];rn=R[j,z+1];goal=R[j,n];dx=ref[0]-hx;dy=ref[1]-hy;ea=wrap(ref[2]-ha)
   if i>=n:dx=goal[0]-hx;dy=goal[1]-hy;ea=wrap(goal[2]-ha)
   if j==1:dx=0.;ea=wrap(np.pi/2-ha)
   ep=dx*math.cos(ha)+dy*math.sin(ha);ec=-dx*math.sin(ha)+dy*math.cos(ha)
   v0=0. if i>=n or rotating else sign*math.hypot(rn[0]-ref[0],rn[1]-ref[1])/DT;w0=0. if i>=n else wrap(rn[2]-ref[2])/DT
   fv,fw=lookup(lut,ep/2,sign*ec/2,ea/.18);inf+=1
   if rotating:v=0.;w=w0+2.8*ea+.35*fw
   else:
    v=v0+2.5*ep+1.8*fv;w=w0+3.4*ea+sign*.65*ec+.45*fw
    if i>=n and abs(ep)<.18:v=0.
   if j==1:
    # row acquisition; no exact x constraint. Drive in y, IR/PF estimates crossing.
    v=clip(1.5*(45.-hy),0.,5.2);w=2.6*wrap(np.pi/2-ha)
   if j==3:
    # follow adjacent row with actual IR; use PF only to bound heading and identify crossing.
    v=4.0;ecir=0.
    if b in (4,6):ecir=-1.
    elif b in (1,3):ecir=1.
    if b==0:v=2.4
    w=clip(1.8*wrap(-ha)+.28*(45.-hy)+.85*ecir+.20*fw,-.85,.85)
    if b==7:w=clip(2.0*wrap(-ha),-.4,.4)
    if hx>55:stop=4;break
    # Crossing evidence: 010 beforehand, two lateral edges, then stable 010.
    if b==2 and not cand:line_streak+=1
    elif b not in (6,3,7) and not cand:line_streak=0
    if line_streak>=5:approach=True
    if approach and not cand:
     if b&4 and not prevb&4:edgeL=travelled
     if b&1 and not prevb&1:edgeR=travelled
     if b==7 and edgeL>=0 and edgeR>=0 and abs(edgeL-edgeR)<=.85:
      cand=True;cands=0;validcount=0;totalcount=0;exitcount=0;obsstart=travelled;caudit=False
    if cand:
     if b==7:
      cands+=1;totalcount+=1
      if btrue==7 and abs(ixtrue-45)<=2 and abs(iytrue-45)<=2 and abs(wrap(a))<=8*np.pi/180:validcount+=1
     if b==2:exitcount+=1
     else:exitcount=0
     if exitcount>=5:
      # Node identity determined from posterior x at the crossing, not from true pose.
      mass=0.
      for kk in range(len(W)):
       if abs(P[kk,0]+P[kk,10]*math.cos(P[kk,2])-45.)<=12 and abs(P[kk,1]-45)<=8:mass+=W[kk]
      if cands>=3 and mass>=.985 and abs(wrap(ha))<=.12 and travelled-obsstart<=9.:
       accepted=True;node=validcount>=3 and validcount>=.65*totalcount;false=not node;nt=t;route=node and btrue==2 and abs(y-45)<=2 and abs(wrap(a))<=8*np.pi/180;prob=mass
       break
      cand=False;approach=False;line_streak=0;edgeL=-1.;edgeR=-1.
     elif travelled-obsstart>10.:
      cand=False;approach=False;line_streak=0;edgeL=-1.;edgeR=-1.
    prevb=b
   v=max(0.,v)
   scale=max(1.,(abs(v)+7*abs(w))/V);v/=scale;w/=scale
   if v>.15 and r[0]<20:stop=1;break
   if it%2==0:
    rrisk=risk(P,W,v,w,.2+max(abs(ll),abs(rr))/40.);riskmax=max(riskmax,rrisk)
    if rrisk>strict:stop=2;break
   ll+=clip(v-7*w-ll,-40*DT,40*DT);rr+=clip(v+7*w-rr,-40*DT,40*DT);vv=(ll+rr)/2;ww=(rr-ll)/14
   sr=((gf if vv>=0 else gr)+p[12+idx])*vv*DT+pivot*7*ww*DT;ar=(ga+p[20+idx])*ww*DT+drift*np.pi/180*vv*DT
   x,y,a=adv(x,y,a,sr,ar);propagate(P,vv,ww,DT);travelled+=max(0.,vv)*DT;t+=DT;it+=1;d,hit=geom(x,y,a,bx,by);md=min(md,d)
   if hit:first=j;break
   if j==1:
    # Row axle centering is guided by the posterior after IR cross; no demand for exact x.
    good=abs(hy-45.)<.8 and abs(wrap(ha-np.pi/2))<.18
    hold=hold+1 if good else 0
    if hold>=4:break
   elif j in (0,2) and i>=n:
    good=abs(wrap(goal[2]-ha))<.06
    hold=hold+1 if good else 0
    if hold>=4:break
   if i==n+499:stop=3
 if (stop or accepted) and not hit:
  for k in range(20):
   ll+=clip(-ll,-40*DT,40*DT);rr+=clip(-rr,-40*DT,40*DT);vv=(ll+rr)/2;ww=(rr-ll)/14
   sr=((gf if vv>=0 else gr)+p[12+idx])*vv*DT+pivot*7*ww*DT;ar=(ga+p[20+idx])*ww*DT+drift*np.pi/180*vv*DT
   x,y,a=adv(x,y,a,sr,ar);t+=DT;d,hit=geom(x,y,a,bx,by);md=min(md,d)
   if hit:first=j;break
   if abs(ll)+abs(rr)<1e-8:break
 return np.array([hit,stop,first,md,accepted,node,false,route and not hit,route and not hit and md>=2.5,nt,t,inf,echoes,x,y,a,lastphase,riskmax,prob])
@njit(parallel=True)
def batch(P,seeds,mode,R,ns,lut,strict):
 out=np.empty((len(P),19))
 for i in prange(len(P)):out[i]=run(P[i],seeds[i],mode,R,ns,lut,strict)
 return out
COLS=['colision','parada','primera_colision','holgura_cm','nodo_aceptado','nodo_valido','nodo_falso','ruta_valida','exito_margen','tiempo_nodo_s','tiempo_s','inferencias','ecos','x_final','y_final','theta_final','fase_final','riesgo_max','posterior_nodo']
def ref(mode):
 if mode==0:
  paths=opt.paths(65,26,17.7,52,-.85)
  for i in (0,1,2):paths[i][:,0]-=11.5
  paths[3][:,0]=np.linspace(paths[2][-1,0],22.5,len(paths[3]))
 else:
  q=np.array([[-11.5,0,0],[-11.5,0,np.pi/2],[-11.5,45,np.pi/2],[-11.5,45,0],[57,45,0]])
  paths=[np.linspace(a,b,401) for a,b in zip(q[:-1],q[1:])]
 refs=[]
 for p in paths:
  d=np.diff(p,axis=0);l=np.r_[0,np.cumsum(np.linalg.norm(d[:,:2],axis=1)+7*abs(d[:,2]))];n=max(1,math.ceil(l[-1]/(V*.48)/DT));z=np.linspace(0,l[-1],n+1);refs.append(np.array([np.interp(z,l,p[:,k]) for k in range(3)]).T)
 R=np.zeros((len(refs),max(map(len,refs)),3));ns=np.array([len(a)-1 for a in refs]);
 for j,a in enumerate(refs):R[j,:len(a)]=a
 return R,ns
if __name__=='__main__':
 limit=int(sys.argv[1]);seeds=[int(i) for i in sys.argv[2:]] or [4512026,7812026,5512027];set_num_threads(5)
 for seed in seeds:
  if (O/f'inputs_{seed}.csv').exists():df=pd.read_csv(O/f'inputs_{seed}.csv',float_precision='round_trip')
  elif seed in (4512026,7812026):df=pd.read_csv(O.parent/'B06_MC_realimentado'/f'baseline_{seed}.csv.gz')
  else:
   rng=np.random.default_rng(seed);base.run('nominal',base.P['nominal'],1,rng);df=pd.concat([pd.DataFrame(base.run(name,base.P[name],5000,rng)[0]) for name in ['bajo','medio','alto','sesgo']],ignore_index=True)
  for c,(name,g) in enumerate(df.groupby('escenario',sort=False)):
   g=g.iloc[:limit];ss=np.random.default_rng(np.random.SeedSequence([seed,c,815])).integers(1,2**31-1,len(g));
   for mode in (1,):
    R,ns=ref(mode);a=pd.DataFrame(batch(g[INPUT].to_numpy(),ss,mode,R,ns,LUT,.025),columns=COLS);a.insert(0,'id',g.id.to_numpy());a.insert(0,'escenario',name);a.insert(0,'seed',seed);a.insert(0,'modelo',mode);a.to_csv(O/f'r52_{seed}_{name}_{mode}.csv.gz',index=False)
    print(seed,name,mode,len(a),'hit',int(a.colision.sum()),'ok',int(a.exito_margen.sum()),'false',int(a.nodo_falso.sum()),'safe',int(((a.parada>0)&(a.holgura_cm>=2.5)&(a.colision==0)).sum()),'min',a.holgura_cm.min(),'phase',a.fase_final.value_counts().to_dict(),'stop',a.parada.value_counts().to_dict(),flush=True)
