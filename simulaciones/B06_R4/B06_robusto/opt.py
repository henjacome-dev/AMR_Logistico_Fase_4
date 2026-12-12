import base, numpy as np
from scipy.optimize import differential_evolution
t=np.linspace(0,1,401); u=(t[1:]+t[:-1])/2

def paths(A,H,C,xe,skew):
 a=np.deg2rad(A); ang=a*(1-3*u*u+2*u**3); s=(H-C*np.sin(ang).mean())/np.sin(a); x0=s*np.cos(a); y0=s*np.sin(a)
 xx=x0+np.r_[0,np.cumsum(C/400*np.cos(ang))]; yy=y0+np.r_[0,np.cumsum(C/400*np.sin(ang))]; x1=xx[-1]
 if s<0 or x1>22.5:return None
 z=t+skew*t*(1-t); dz=1+skew*(1-2*t); yy2=H*(1-3*z*z+2*z**3); x2=22.5+(xe-22.5)*t; a2=-np.pi+np.arctan2(-H*(6*z-6*z*z)*dz,xe-22.5)
 return [np.stack([t*0,t*0,a*t],1),np.stack([x0*t,y0*t,t*0+a],1),np.stack([xx,yy,a*(1-3*t*t+2*t**3)],1),np.stack([x1+(22.5-x1)*t,H+t*0,t*0],1),np.stack([22.5+t*0,H+t*0,-np.pi*t],1),np.stack([x2,yy2,a2],1),np.stack([xe+(55-xe)*t,t*0,t*0-np.pi],1),np.stack([55+t*0,t*0,-np.pi+np.pi*t],1),np.stack([55+10*t,t*0,t*0],1)]
def metrics(arr):
 mins=[]; times=[]
 for p in arr:
  d,h=base.clearance(*p.T,np.full(len(p),22.5),np.zeros(len(p))); mins.append(d.min()); times.append((np.linalg.norm(np.diff(p[:,:2],axis=0),axis=1)+7*abs(np.diff(p[:,2]))).sum()/base.V)
 return np.array(mins),np.array(times)
def objective(z):
 arr=paths(*z)
 if arr is None:return 1e3
 m,T=metrics(arr); return sum(T[:6])+12*max(0,5.4-min(m[:6]))**2+max(0,5.4-min(m[6:]))**2
if __name__=='__main__':
 r=differential_evolution(objective,[(55,90),(22,29),(6,19),(51.8,52.7),(-.85,.1)],seed=2026,maxiter=25,popsize=6,tol=.003); print(r.x,r.fun); print(metrics(paths(*r.x))); np.save('params.npy',r.x)
