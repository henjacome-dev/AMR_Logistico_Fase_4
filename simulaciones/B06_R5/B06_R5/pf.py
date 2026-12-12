import numpy as np, math
from numba import njit
from experimento import adv,geom,ir,sonar,wrap,clip
NP=96
@njit
def init():
 p=np.empty((NP,12))
 for i in range(NP):
  bx=22.5+np.random.normal()*1.;by=np.random.normal()*.8
  p[i,0]=bx-34+np.random.normal()*.85;p[i,1]=np.random.normal()*.65;p[i,2]=np.random.normal()*.06
  p[i,3]=.95+np.random.normal()*.11;p[i,4]=.95+np.random.normal()*.14;p[i,5]=1+np.random.normal()*.085;p[i,6]=np.random.normal()*.0018;p[i,7]=np.random.normal()*.04
  p[i,8]=bx;p[i,9]=by;p[i,10]=7+np.random.normal()*.4;p[i,11]=2+np.random.normal()*.3
 return p,np.full(NP,1/NP)
@njit
def irlik(x,y,a,off,half,bits):
 z=1.
 for k in range(3):
  l=4*(k-1);xx=x+off*math.cos(a)-l*math.sin(a);yy=y+off*math.sin(a)+l*math.cos(a);d=min(abs(xx-45*round(xx/45)),abs(yy-45*round(yy/45)))
  pp=.025+.95/(1+math.exp(clip((d-half)/.3,-40,40)));z*=pp if bits&(4>>k) else 1-pp
 return z
@njit
def update(P,W,r,bits):
 for i in range(NP):
  p=P[i];ll=irlik(p[0],p[1],p[2],p[10],p[11],bits)**.65
  for k in range(3):
   pr=sonar(p[0],p[1],p[2],p[8],p[9],k)
   if r[k]<100:ll*=.025+.95*math.exp(-.5*((r[k]-pr)/1.2)**2) if pr<100 else .04
   elif pr<100:ll*=.35
  W[i]*=max(ll,1e-14)
 W/=W.sum()
 if 1/(W@W)<NP*.65:
  cum=np.cumsum(W);new=np.empty_like(P);u=np.random.random()/NP;k=0
  for i in range(NP):
   while k<NP-1 and cum[k]<u+i/NP:k+=1
   new[i]=P[k]
   for j,s in enumerate((.15,.15,.012,.004,.006,.004,.00012,.002,.07,.07,.025,.025)):new[i,j]+=np.random.normal()*s
  P[:]=new;W[:]=1/NP
@njit
def estimate(P,W):
 x=0.;y=0.;c=0.;s=0.
 for i in range(NP):
  x+=W[i]*P[i,0];y+=W[i]*P[i,1];c+=W[i]*math.cos(P[i,2]);s+=W[i]*math.sin(P[i,2])
 return x,y,math.atan2(s,c)
@njit
def propagate(P,v,w,dt):
 for k in range(NP):
  q=P[k];s=((q[3] if v>=0 else q[4])*v+q[7]*7*w)*dt;d=(q[5]*w+q[6]*v)*dt
  q[0],q[1],q[2]=adv(q[0],q[1],q[2],s,d);q[0]+=np.random.normal()*.022;q[1]+=np.random.normal()*.022;q[2]+=np.random.normal()*.0018
@njit
def post(P,W,mode,exit):
 nx=45. if mode==0 else 0.;ny=0. if mode==0 else 45.;na=np.pi if mode==0 and not exit else 0.;good=0.
 for i in range(NP):
  p=P[i];b,ix,iy=ir(p[0],p[1],p[2],p[10],p[11]);g=(abs(p[1]-ny)<=1.7 and abs(wrap(p[2]))<=.12 and b==2) if exit else (abs(ix-nx)<=1.7 and abs(iy-ny)<=1.7 and abs(wrap(p[2]-na))<=.12)
  if g:good+=W[i]
 return good
@njit
def audit(x,y,a,off,half,mode,exit):
 b,ix,iy=ir(x,y,a,off,half);nx=45. if mode==0 else 0.;ny=0. if mode==0 else 45.;na=np.pi if mode==0 and not exit else 0.
 if exit:return b==2 and abs(y-ny)<=2 and abs(wrap(a))<=8*np.pi/180
 return b==7 and abs(ix-nx)<=2 and abs(iy-ny)<=2 and abs(wrap(a-na))<=8*np.pi/180
@njit
def risk(P,W,v,w,hor):
 r=0.
 for k in range(NP):
  q=P[k];d,_=geom(q[0],q[1],q[2],q[8],q[9]);px,py,pa=adv(q[0],q[1],q[2],v*hor,w*hor);d2,_=geom(px,py,pa,q[8],q[9]);
  if min(d,d2)<3.0:r+=W[k]
 return r
