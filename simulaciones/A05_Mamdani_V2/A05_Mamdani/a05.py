import numpy as np,pandas as pd
from pathlib import Path
O=Path(__file__).resolve().parent
V=np.array([0,11.121749,14.187874,17.253999]); H=3.066125
x=np.linspace(0,100,10001); y=np.linspace(V[1]-H,V[3]+H,4001)
mu=np.stack([np.clip((40-x)/20,0,1),np.clip(np.minimum((x-25)/20,(70-x)/25),0,1),np.clip((x-55)/25,0,1)],1)
tri=np.maximum(0,1-np.abs(y[None,:]-V[1:,None])/H); curve=np.empty(len(x))
for i in range(0,len(x),128):
 a=np.max(np.minimum(mu[i:i+128,:,None],tri[None,:,:]),axis=1);curve[i:i+128]=(a*y).sum(1)/a.sum(1)
assert np.isfinite(curve).all() and np.min(np.diff(curve))>-1e-9
print('static',curve.min(),curve.max(),np.max(mu,1).min(),flush=True)
def infer(d,alpha):return np.interp(np.clip(d/alpha,0,100),x,curve)
def quant(v):return 1+(v>(V[1]+V[2])/2+1e-8).astype(int)+(v>(V[2]+V[3])/2+1e-8).astype(int)
def profile(d,alpha,cap,p,h):
 q=np.minimum(cap,quant(infer(d,alpha)));up=np.minimum(cap,quant(infer(np.maximum(0,d-h),alpha)))
 return np.where(q<p,q,np.maximum(p,up))
regs={'nominal':(.3,.3,.195,45,80,.01,.03,.95,1.05),'medio':(.8,1,.195,25,55,.02,.06,.85,1.10),'estres':(1.5,2,.25,12,35,.04,.10,.8,1.15)}
N=500;S=105;rng=np.random.default_rng(4512026);rows=[];ramps=[]
for name,(sigma,bias,period,*_) in regs.items():
 for alpha in [.8,1,1.2]:
  for level,bound in [(1,32.5*alpha),(2,62.5*alpha)]:
   err=rng.normal(0,sigma,(N,S))+rng.uniform(-bias,bias,(N,1));raw=np.round((bound+err)*10)/10
   filt=np.stack([np.median(raw[:,k-4:k+1],1) for k in range(4,S)],1)
   true=bound-10+np.arange(S)*period*5;r2=np.round((true[None,:]+err)*10)/10
   f2=np.stack([np.median(r2[:,k-4:k+1],1) for k in range(4,S)],1)
   for h in [0,1,2,3,4,5]:
    p=np.full(N,level+1);changes=np.zeros(N,int)
    for d in filt.T:
     new=profile(d,alpha,level+1,p,h);changes+=new!=p;p=new
    rows.append([name,alpha,level,h,changes.mean(),np.mean(changes>1),np.percentile(changes,95)])
    p=np.full(N,level);first=np.full(N,np.nan)
    for k,d in enumerate(f2.T,4):
     new=profile(d,alpha,level+1,p,h);first[np.isnan(first)&(new>level)]=true[k]-bound;p=new
    ramps.append([name,alpha,level,h,np.nanmedian(first),np.nanpercentile(first,95)])
hr=pd.DataFrame(rows,columns='scenario alpha boundary h mean_changes fraction_repeated p95_changes'.split());hr.to_csv(O/'hysteresis.csv',index=False)
rr=pd.DataFrame(ramps,columns='scenario alpha boundary h median_accel_offset_cm p95_accel_offset_cm'.split());rr.to_csv(O/'acceleration.csv',index=False)
print(hr.groupby(['scenario','h'])[['mean_changes','fraction_repeated']].mean().round(3),flush=True)
def advance(d,v,target,a,b,dt):
 delta=target-v;rate=np.where(delta>=0,a,b);t=np.minimum(dt,np.abs(delta)/rate);end=v+np.sign(delta)*rate*t
 return d-(v+end)*t/2-end*(dt-t),end
def simulate(alpha,cap,h,policy,reg,r,loss):
 sigma,bias,period,bl,bh,dl,dh,gl,gh=reg;n=len(r['bias']);d=r['d'].copy();gain=gl+(gh-gl)*r['gain'];v=V[cap]*gain;br=bl+(bh-bl)*r['br'];delay=dl+(dh-dl)*r['delay']
 p=np.full(n,cap);hist=np.repeat((d+r['bias']*bias)[:,None],5,axis=1);latch=np.zeros(n,bool);invalid=np.zeros(n,bool);stopd=np.full(n,np.nan);cmd=stopd.copy();tstop=stopd.copy();changes=np.zeros(n,int)
 d,v=advance(d,v,V[p]*gain,45,br,r['phase']*period)
 for k in range(120):
  raw=np.round((d+r['bias']*bias+sigma*r['noise'][:,k])*10)/10;hist[:,k%5]=raw;med=np.median(hist,1)
  missing=(r['missing'][:,k]<.02) if loss else np.zeros(n,bool)
  if policy=='raw20':crit=raw<=20
  elif policy=='raw15':crit=raw<=15
  elif policy=='median15':crit=med<=15
  else:
   vmax=V[cap]*gh;threshold=max(20,15+vmax*(period+dh)+vmax*vmax/(2*bl)+bias+2*sigma+.05);crit=raw<=threshold
  new=(crit|missing)&~latch;invalid|=new&missing;dt=np.minimum(period,delay+missing*.045)
  d,v=advance(d,v,np.where(latch,0,V[p]*gain),45,br,dt);cmd[new]=d[new];latch|=new
  newp=np.where(latch,0,profile(med,alpha,cap,p,h));changes+=(newp!=p)&~latch;p=newp
  d,v=advance(d,v,V[p]*gain,45,br,period-dt);ended=latch&(v<1e-8)&np.isnan(stopd);stopd[ended]=d[ended];tstop[ended]=(k+1)*period
  if np.isfinite(stopd).all():break
 return stopd,invalid,changes,cmd,tstop
N=400;rng=np.random.default_rng(7812026);details=[]
for name,reg in regs.items():
 r={'d':rng.uniform(85,120,N),'bias':rng.uniform(-1,1,N),'gain':rng.random(N),'br':rng.random(N),'delay':rng.random(N),'phase':rng.random(N),'noise':rng.normal(size=(N,120)),'missing':rng.random((N,120))}
 for alpha in [.8,1,1.2]:
  for cap in [1,2,3]:
   for policy,loss in [('raw20',False),('raw15',False),('median15',False),('anticipatory',False),('raw20',True)]:
    d,invalid,changes,cmd,t=simulate(alpha,cap,4,policy,reg,r,loss);assert np.isfinite(d).all()
    details.extend(zip([name]*N,[alpha]*N,[cap]*N,[policy]*N,[loss]*N,range(N),d,invalid,changes,cmd,t))
df=pd.DataFrame(details,columns='scenario alpha cap policy loss trial stop_cm invalid changes command_cm time_s'.split());df.to_csv(O/'approach_trials.csv',index=False)
def summarize(g):return g.agg(n=('stop_cm','size'),invalid=('invalid','sum'),min=('stop_cm','min'),p05=('stop_cm',lambda x:x.quantile(.05)),median=('stop_cm','median'),p95=('stop_cm',lambda x:x.quantile(.95)),below15=('stop_cm',lambda x:(x<15).sum()),below_margin=('stop_cm',lambda x:(x<2.5+np.hypot(18,8)-9).sum()),collision=('stop_cm',lambda x:(x<=0).sum()),mean_changes=('changes','mean'))
summarize(df.groupby(['scenario','alpha','cap','policy','loss'])).to_csv(O/'approach_summary.csv')
agg=summarize(df.groupby(['scenario','policy','loss']));agg.to_csv(O/'approach_aggregate.csv');print(agg.round(3).to_string(),flush=True)
