import numpy as np, pandas as pd, math, json
from pathlib import Path
from numba import njit, prange
import base
O=Path(__file__).parent; V=base.V; M=base.M
DS=np.array([p[0] for p in base.ph]); DT=np.array([p[1] for p in base.ph]); T=np.maximum((abs(DS)+7*abs(DT))/V,abs(DT)/1.5)
@njit
def wrap(a):return (a+np.pi)%(2*np.pi)-np.pi
@njit
def clip(x,a,b):return min(max(x,a),b)
@njit
def adv(x,y,a,s,d):
 c=1. if abs(d)<1e-10 else math.sin(d/2)/(d/2)
 return x+s*c*math.cos(a+d/2),y+s*c*math.sin(a+d/2),a+d
REF=np.zeros((8,M+1,3));q=(0.,0.,0.)
for j in range(8):
 REF[j,0]=q
 for i in range(M):
  q=adv(*q,DS[j,i],DT[j,i]);REF[j,i+1]=q
@njit
def geom(x,y,a,bx,by):
 c=math.cos(a);s=math.sin(a);dx=x-bx;dy=y-by
 xmin=1e9;xmax=-1e9;ymin=1e9;ymax=-1e9;uxmin=1e9;uxmax=-1e9;uymin=1e9;uymax=-1e9;d=1e9
 for i in range(4):
  rx=-18. if i<2 else 9.;ry=-8. if i==0 or i==3 else 8.
  xx=dx+c*rx-s*ry;yy=dy+s*rx+c*ry
  xmin=min(xmin,xx);xmax=max(xmax,xx);ymin=min(ymin,yy);ymax=max(ymax,yy)
  d=min(d,max(abs(xx)-5,0.)**2+max(abs(yy)-5,0.)**2)
  xx=(-5. if i<2 else 5.)-dx;yy=(-5. if i==0 or i==3 else 5.)-dy
  u=c*xx+s*yy;v=-s*xx+c*yy
  uxmin=min(uxmin,u);uxmax=max(uxmax,u);uymin=min(uymin,v);uymax=max(uymax,v)
  d=min(d,max(-18-u,u-9,0.)**2+max(abs(v)-8,0.)**2)
 hit=xmin<=5 and xmax>=-5 and ymin<=5 and ymax>=-5 and uxmin<=9 and uxmax>=-18 and uymin<=8 and uymax>=-8
 return 0. if hit else math.sqrt(d),hit
@njit
def ray(x,y,a,bx,by):
 c=math.cos(a);s=math.sin(a);lo=0.;hi=100.
 if abs(c)<1e-9:
  if abs(x-bx)>5:return 101.
 else:
  r1=(bx-5-x)/c;r2=(bx+5-x)/c;lo=max(lo,min(r1,r2));hi=min(hi,max(r1,r2))
 if abs(s)<1e-9:
  if abs(y-by)>5:return 101.
 else:
  r1=(by-5-y)/s;r2=(by+5-y)/s;lo=max(lo,min(r1,r2));hi=min(hi,max(r1,r2))
 return lo if lo<=hi and lo>=2 else 101.
@njit
def sonar(x,y,a,bx,by,k):
 sx=9. if k==0 else 7.;sy=0. if k==0 else (6. if k==1 else -6.);ang=0. if k==0 else (np.pi/4 if k==1 else -np.pi/4)
 xx=x+sx*math.cos(a)-sy*math.sin(a);yy=y+sx*math.sin(a)+sy*math.cos(a)
 return min(ray(xx,yy,a+ang-np.pi/24,bx,by),ray(xx,yy,a+ang,bx,by),ray(xx,yy,a+ang+np.pi/24,bx,by))
@njit
def ir(x,y,a,off,half):
 bits=0
 for i in range(3):
  l=(i-1)*4.;xx=x+off*math.cos(a)-l*math.sin(a);yy=y+off*math.sin(a)+l*math.cos(a)
  bits=bits*2+int(min(abs(xx-45*round(xx/45)),abs(yy-45*round(yy/45)))<=half)
 return bits,x+off*math.cos(a),y+off*math.sin(a)
@njit
def ircost(x,y,a,bits):
 cost=0.
 for i in range(3):
  l=(i-1)*4.;xx=x+7*math.cos(a)-l*math.sin(a);yy=y+7*math.sin(a)+l*math.cos(a)
  z=(min(abs(xx-45*round(xx/45)),abs(yy-45*round(yy/45)))-2.)/.45
  cost+=max(0.,z if (bits>>(2-i))&1 else -z)**2
 return cost
@njit
def irupdate(x,y,a,bits):
 best=1e9;bx=x;by=y;ba=a
 for i in range(-1,2):
  for j in range(-1,2):
   for k in range(-1,2):
    dx=.6*i;dy=.6*j;da=.035*k;score=ircost(x+dx,y+dy,a+da,bits)+.22*(i*i+j*j+k*k)
    if score<best:best=score;bx=x+dx;by=y+dy;ba=a+da
 return bx,by,ba
@njit
def fuzzy(e1,e2,e3):
 m=np.empty((3,3)); vals=(e1,e2,e3)
 for i in range(3):
  x=clip(vals[i],-1.,1.);m[i,0]=max(-x,0.);m[i,1]=1.-abs(x);m[i,2]=max(x,0.)
 av=np.zeros(3);aw=np.zeros(5)
 for i in range(3):
  for j in range(3):
   for k in range(3):
    z=min(m[0,i],m[1,j],m[2,k]);iw=j+k;av[i]=max(av[i],z);aw[iw]=max(aw[iw],z)
 sv=0.;nv=0.;sw=0.;nw=0.
 for i in range(41):
  z=-1.+i*.05;v=0.;w=0.
  for j in range(3):v=max(v,min(av[j],max(0.,1.-abs(z-(j-1)))))
  for j in range(5):w=max(w,min(aw[j],max(0.,1.-abs(z-(j-2)*.5)/.5)))
  sv+=v;nv+=z*v;sw+=w;nw+=z*w
 return nv/max(sv,1e-9),nw/max(sw,1e-9)
@njit
def lutmake():
 out=np.zeros((41,41,41,2))
 for i in range(41):
  for j in range(41):
   for k in range(41):out[i,j,k,0],out[i,j,k,1]=fuzzy(i/20-1,j/20-1,k/20-1)
 return out
LUT=lutmake()
@njit
def lookup(lut,x,y,z):
 i=int(round((clip(x,-1,1)+1)*20));j=int(round((clip(y,-1,1)+1)*20));k=int(round((clip(z,-1,1)+1)*20));return lut[i,j,k,0],lut[i,j,k,1]
@njit
def runone(p,noise,mode,ds,dt,ts,ref,lut):
 gf,gr,ga,drift,pivot,ex,ey,et,bx,by,off,half=p[:12];x=bx-22.5+ex;y=ey;a=et*np.pi/180
 hx=0.;hy=0.;ha=0.;sigma=1.;clock=0.;lastscan=-1;lastir=-1;streak=0;true_streak=0;exitst=0;accepted=False;node=False;node_time=np.nan;badclaim=False;first=-1;stop=-1;mins,coll=geom(x,y,a,bx,by);steps=0;fc=0;echoes=0;irc=0
 ranges=np.full((3,5),101.);preds=np.full((3,5),101.);jac=np.zeros((3,5,3));pos=np.zeros(3,np.int64);raw=np.full(3,101.)
 for j in range(8):
  if stop>=0 or coll:break
  if j==6 and mode>=3 and not accepted:stop=3;break
  for i in range(M):
   h=ts[j,i]/.85;sn=ds[j,i];an=dt[j,i];v0=sn/h;w0=an/h;v=v0;w=w0
   scan=int(clock/.2+1e-8)
   if mode>=1 and scan!=lastscan:
    lastscan=scan
    for k in range(3):
     r=sonar(x,y,a,bx,by,k);ix=min(scan,noise.shape[0]-1)
     r=r+noise[ix,k,0]*.45+noise[0,k,3]*.3 if r<101 and noise[ix,k,1]>.06 else 101.
     if r<101 and noise[ix,k,2]<.025:r+=5.*noise[ix,k,3]
     if r<2 or r>100:r=101.
     raw[k]=r;slot=pos[k]%5;pos[k]+=1;pr=sonar(hx,hy,ha,22.5,0.,k);ranges[k,slot]=r;preds[k,slot]=pr
     if pr<101:
      jac[k,slot,0]=(sonar(hx+.15,hy,ha,22.5,0.,k)-pr)/.15;jac[k,slot,1]=(sonar(hx,hy+.15,ha,22.5,0.,k)-pr)/.15;jac[k,slot,2]=(sonar(hx,hy,ha+.015,22.5,0.,k)-pr)/.015
     else:jac[k,slot,:]=0.
     idx=np.argsort(ranges[k])[2];z=ranges[k,idx];pr=preds[k,idx]
     if mode>=2 and z<101 and pr<101 and abs(z-pr)<12.:
      gx,gy,g=jac[k,idx];norm=gx*gx+gy*gy+(g/12)**2
      if .1<norm<200:
       e=clip(z-pr,-3.,3.);hx+=.42*e*gx/(norm+.5);hy+=.42*e*gy/(norm+.5);ha+=.42*e*g/144/(norm+.5);echoes+=1;sigma=max(.8,sigma*.91)
   ib=int(clock/.05+1e-8)
   if mode>=3 and ib!=lastir:
    lastir=ib;bits,_,_=ir(x,y,a,off,half);ix=min(scan,noise.shape[0]-1)
    if noise[ix,0,4]<.01:bits=bits^1
    if (j==5 and i>=M//2) or j==7:
     hx,hy,ha=irupdate(hx,hy,ha,bits);irc+=1
     if j==5:streak=streak+1 if bits==7 else 0
   if mode>=2:
    rx,ry,ra=ref[j,i];dx=rx-hx;dy=ry-hy
    if abs(v0)>1e-6:
     sign=1. if v0>0 else -1.;ep=(dx*math.cos(ha)+dy*math.sin(ha))*sign;ec=(-dx*math.sin(ha)+dy*math.cos(ha))*sign
     fv,fw=lookup(lut,ep/4,ec/4,wrap(ra-ha)/.25);v=sign*max(0.,(v0+sign*3.*fv)*sign);w=w0+.7*fw
    else:
     _,fw=lookup(lut,0.,0.,wrap(ra-ha)/.25);w=w0+.8*fw
    fc+=1
   scale=max(1.,(abs(v)+7*abs(w))/V,abs(w)/1.5);v/=scale;w/=scale
   if mode>=1:
    d0,_=geom(hx,hy,ha,22.5,0.);hor=.15+(abs(v)+7*abs(w))/70.
    for f in (.5,1.):
     px,py,pa=adv(hx,hy,ha,v*hor*f,w*hor*f);dd,_=geom(px,py,pa,22.5,0.);d0=min(d0,dd)
    if d0<2.5+.10*sigma or (v>.1 and raw[0]<2.5+abs(v)*.15+v*v/70.+.5):stop=1;break
    if sigma>5.5:stop=2;break
   sr=((gf if v>=0 else gr)+p[12+j])*v*h+pivot*7*w*h;ar=(ga+p[20+j])*w*h+drift*np.pi/180*v*h
   x,y,a=adv(x,y,a,sr,ar);hx,hy,ha=adv(hx,hy,ha,v*h,w*h);sigma+=.015*abs(v*h)+.09*abs(w*h);clock+=h;steps+=1
   d,hit=geom(x,y,a,bx,by);mins=min(mins,d)
   if hit:coll=True;first=j;break
   if j==5:
    b,ix,iy=ir(x,y,a,off,half);true_streak=true_streak+1 if b==7 else 0
   if j==7:
    b,ix,iy=ir(x,y,a,off,half);exitst=exitst+1 if b==2 else 0
  if j==5 and stop<0 and not coll:
   b,ix,iy=ir(x,y,a,off,half);node=true_streak>=3 and abs(ix-45)<=2 and abs(iy)<=2 and abs(wrap(a-np.pi))<=8*np.pi/180
   if mode>=3:
    hb,hix,hiy=ir(hx,hy,ha,7.,2.);accepted=streak>=3 and abs(hix-45)<=2 and abs(hiy)<=2 and abs(wrap(ha-np.pi))<=8*np.pi/180;badclaim=accepted and not node
   node_time=clock
 exitok=exitst>=3 and abs(y)<=2 and abs(wrap(a))<=8*np.pi/180
 complete=stop<0 and not coll and node and exitok and (mode<3 or accepted)
 return np.array([coll,stop,first,mins,node,exitok,complete,complete and mins>=2.5,clock,node_time,accepted,badclaim,fc,echoes,irc,steps,x,y,a,sigma])
@njit(parallel=True)
def batch(P,noise,mode,ds,dt,ts,ref,lut):
 out=np.empty((len(P),20))
 for i in prange(len(P)):out[i]=runone(P[i],noise[i],mode,ds,dt,ts,ref,lut)
 return out
COLS=['colision','stop_code','primera_colision','holgura_cm','nodo_valido','salida_valida','ruta_valida','exito_margen','tiempo_s','tiempo_nodo_s','nodo_aceptado','nodo_falso','inferencias','actualizaciones_us','actualizaciones_ir','pasos','x_final','y_final','theta_final','incertidumbre_heuristica']
INPUT=['ganancia_avance','ganancia_reversa','ganancia_giro','deriva_deg_cm','desequilibrio_pivote','error_distancia_cm','error_lateral_cm','error_angulo_deg','caja_x_cm','caja_y_cm','IR_offset_cm','IR_semiancho_cm']+[f'ganancia_s_{i}' for i in range(1,9)]+[f'ganancia_theta_{i}' for i in range(1,9)]
def make(seed):
 if seed==4512026:return pd.read_csv(O/'original.csv')
 rng=np.random.default_rng(seed);parts=[];base.run('nominal',base.P['nominal'],1,rng)
 for name in ['bajo','medio','alto','sesgo']:
  D,S,_=base.run(name,base.P[name],5000,rng);parts.append(pd.DataFrame(D));print('baseline',seed,name,S['outcomes'],flush=True)
 return pd.concat(parts,ignore_index=True)
def main():
 for seed in [4512026,7812026]:
  df=make(seed);df.to_csv(O/f'baseline_{seed}.csv.gz',index=False,compression='gzip')
  for name,g in df.groupby('escenario',sort=False):
   P=g[INPUT].to_numpy();rng=np.random.default_rng(np.random.SeedSequence([seed,{'bajo':1,'medio':2,'alto':3,'sesgo':4}[name],991]))
   noise=rng.normal(size=(len(g),100,3,5)).astype(np.float32);noise[:,:,:,1:3]=rng.random((len(g),100,3,2),dtype=np.float32);noise[:,:,:,4]=rng.random((len(g),100,3),dtype=np.float32)
   frames=[]
   for mode in [1,2,3]:
    r=batch(P,noise,mode,DS,DT,T,REF,LUT);a=pd.DataFrame(r,columns=COLS);a.insert(0,'id',g.id.to_numpy());a.insert(0,'escenario',name);a.insert(0,'seed',seed);a.insert(0,'modelo',mode);frames.append(a)
    print(seed,name,mode,'coll',int(a.colision.sum()),'stop',int((a.stop_code>=0).sum()),'success',int(a.exito_margen.sum()),'node',int(a.nodo_valido.sum()),'false',int(a.nodo_falso.sum()),'echo',a.actualizaciones_us.mean(),'time',a.tiempo_nodo_s.median(),flush=True)
   pd.concat(frames).to_csv(O/f'result_{seed}_{name}.csv.gz',index=False,compression='gzip')
if __name__=='__main__':main()
