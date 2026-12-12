import numpy as np,csv,json
from pathlib import Path
O=Path(__file__).resolve().parent
N=5000; M=160; SEED=4512026; L=14; V=11.121749; W=1.5
A=np.deg2rad(65); H=22.5; t=np.linspace(0,1,M+1); u=(t[1:]+t[:-1])/2; a=A*(1-3*u*u+2*u**3)
s=(H-15*np.sin(a).mean())/np.sin(A); xe=s*np.cos(A)+15*np.cos(a).mean()
x=22.5+29.5*t; y=H*(1-3*t*t+2*t**3); th=-np.pi+np.arctan2(-H*(6*t-6*t*t),29.5)
ph=[(0,A/M),(s/M,0),(15/M,np.diff(A*(1-3*t*t+2*t**3))),((22.5-xe)/M,0),(0,-np.pi/M),(-np.hypot(np.diff(x),np.diff(y)),np.diff(th)),(0,np.pi/M),(10/M,0)]
ph=[(np.broadcast_to(d,(M,)),np.broadcast_to(a,(M,))) for d,a in ph]
# sigma: forward, reverse, angle gain, per-stage distance, per-stage angle, drift deg/cm, pivot imbalance, range cm, lateral cm, heading deg, box x/y cm, IR offset cm, IR halfwidth cm; mean speed bias
P={'nominal':[0]*15,'bajo':[.02,.03,.02,.01,.01,.025,.01,.25,.2,1,.25,.2,.15,.1,0],'medio':[.05,.08,.04,.025,.02,.06,.025,.5,.4,2,.5,.4,.3,.2,0],'alto':[.10,.15,.08,.05,.04,.12,.05,1,.8,4,1,.8,.5,.35,0],'sesgo':[.05,.08,.04,.025,.02,.06,.025,.5,.4,2,.5,.4,.3,.2,-.15]}
rx0=np.array([-18,-18,9,9]); ry0=np.array([-8,8,8,-8]); bx0=np.array([-5,-5,5,5]); by0=np.array([-5,5,5,-5])
def clearance(x,y,t,bx,by):
 c=np.cos(t)[:,None]; s=np.sin(t)[:,None]; dx=(x-bx)[:,None]; dy=(y-by)[:,None]
 rx=dx+c*rx0-s*ry0; ry=dy+s*rx0+c*ry0
 d1=np.min(np.maximum(abs(rx)-5,0)**2+np.maximum(abs(ry)-5,0)**2,axis=1)
 xx=bx0-dx; yy=by0-dy; qx=c*xx+s*yy; qy=-s*xx+c*yy
 d2=np.min(np.maximum(np.maximum(-18-qx,qx-9),0)**2+np.maximum(abs(qy)-8,0)**2,axis=1)
 hit=(rx.min(1)<=5)&(rx.max(1)>=-5)&(ry.min(1)<=5)&(ry.max(1)>=-5)&(qx.min(1)<=9)&(qx.max(1)>=-18)&(qy.min(1)<=8)&(qy.max(1)>=-8)
 return np.where(hit,0,np.sqrt(np.minimum(d1,d2))),hit

def ir(x,y,t,o,h):
 c=np.cos(t)[:,None]; s=np.sin(t)[:,None]; l=np.array([-4,0,4]); px=x[:,None]+o[:,None]*c-l*s; py=y[:,None]+o[:,None]*s+l*c
 b=np.minimum(abs(px-45*np.rint(px/45)),abs(py-45*np.rint(py/45)))<=h[:,None]
 return b@np.array([4,2,1]),px[:,1],py[:,1]
def wrap(t):return (t+np.pi)%(2*np.pi)-np.pi

def run(name,p,n,rng):
 sf,sr,sa,ss,st,sk,sp,sx,sy,sh,sbx,sby,si,sw,bias=p
 z=lambda s:rng.normal(0,s,n)
 gf=1+bias+z(sf); gr=1+bias+z(sr); ga=1+z(sa); drift=z(sk); k=np.deg2rad(drift); pivot=z(sp); ex=z(sx); ey=z(sy); et=z(sh); bx=22.5+z(sbx); by=z(sby); off=7+z(si); half=2+z(sw)
 x=bx-22.5+ex; y=ey.copy(); theta=np.deg2rad(et); sg=rng.normal(0,ss,(8,n)); ag=rng.normal(0,st,(8,n)); md,hit=clearance(x,y,theta,bx,by); first=np.where(hit,0,-1); seen5=np.zeros(n,bool); seen7=np.zeros(n,bool); ordered=np.zeros(n,bool); false7=np.zeros(n,bool); streak=np.zeros(n,int); exitst=np.zeros(n,int); mins=[]; trace=[]
 for j,(dss,dts) in enumerate(ph):
  m=np.full(n,np.inf)
  for i,(ds,dt) in enumerate(zip(dss,dts)):
   dsr=((gf if ds>=0 else gr)+sg[j])*ds+pivot*L/2*dt; dtr=(ga+ag[j])*dt+k*ds
   d=dsr*np.sinc(dtr/(2*np.pi)); x+=d*np.cos(theta+dtr/2); y+=d*np.sin(theta+dtr/2); theta+=dtr
   cl,h=clearance(x,y,theta,bx,by); md=np.minimum(md,cl); m=np.minimum(m,cl); first[(~hit)&h]=j; hit|=h
   if j==5:
    b,ix,iy=ir(x,y,theta,off,half); seen5|=b==5; seen7|=b==7; ordered|=seen5&(b==7); false7|=(b==7)&((abs(ix-45)>2.5)|(abs(iy)>2.5)); streak=np.where(b==7,streak+1,0)
   if j==7:
    b,ix,iy=ir(x,y,theta,off,half); exitst=np.where(b==2,exitst+1,0)
   if name=='nominal': trace.append([j,(i+1)/M,x[0],y[0],theta[0],cl[0],ir(x,y,theta,off,half)[0][0]])
  mins.append(m)
  if j==5:
   nb,ix,iy=ir(x,y,theta,off,half); nx=x.copy(); ny=y.copy(); ne=np.rad2deg(wrap(theta-np.pi)); ni=ix.copy(); nj=iy.copy(); node=(streak>=3)&(abs(ix-45)<=2)&(abs(iy)<=2)&(abs(ne)<=8)
 eb,_,_=ir(x,y,theta,off,half); ee=np.rad2deg(wrap(theta)); exitok=(exitst>=3)&(abs(y)<=2)&(abs(ee)<=8); route=node&exitok
 out=np.where(hit,'colision',np.where(~node,'fallo_nodo',np.where(~exitok,'fallo_salida',np.where(md<2.5,'margen_insuficiente','exito_geometrico'))))
 D=dict(escenario=np.full(n,name),id=np.arange(1,n+1),ganancia_avance=gf,ganancia_reversa=gr,ganancia_giro=ga,deriva_deg_cm=drift,desequilibrio_pivote=pivot,error_distancia_cm=ex,error_lateral_cm=ey,error_angulo_deg=et,caja_x_cm=bx,caja_y_cm=by,IR_offset_cm=off,IR_semiancho_cm=half,**{f'ganancia_s_{j+1}':sg[j] for j in range(8)},**{f'ganancia_theta_{j+1}':ag[j] for j in range(8)},holgura_min_cm=md,colision=hit,primera_etapa_colision=first,**{f'holgura_etapa_{j+1}_cm':mins[j] for j in range(8)},IR101=seen5,IR111=seen7,IR101_111=ordered,IR111_fuera_nodo=false7,IR_nodo=nb,IR_nodo_racha=streak,nodo_eje_x_cm=nx,nodo_eje_y_cm=ny,nodo_IR_x_cm=ni,nodo_IR_y_cm=nj,nodo_error_angulo_deg=ne,nodo_valido=node,salida_x_cm=x,salida_y_cm=y,salida_error_angulo_deg=ee,IR_salida=eb,salida_valida=exitok,ruta_valida=route,resultado=out)
 S=dict(n=n,collision=int(hit.sum()),clearance_below_2_5=int((md<2.5).sum()),node_valid=int(node.sum()),exit_valid=int(exitok.sum()),route_valid_no_collision=int((route&~hit).sum()),sequence=int(ordered.sum()),false111=int(false7.sum()),outcomes={a:int((out==a).sum()) for a in ['colision','fallo_nodo','fallo_salida','margen_insuficiente','exito_geometrico']},clearance_percentiles=np.quantile(md,[0,.05,.5,.95,1]).tolist(),node_error_angle_p95=float(np.quantile(abs(ne),.95)),node_error_xy_p95=float(np.quantile(np.hypot(ni-45,nj),.95)),stage_collision_counts=[int((first==j).sum()) for j in range(8)],stage_min=[float(m.min()) for m in mins],end=[float(nx[0]),float(ny[0]),float(ne[0]),int(nb[0])])
 return D,S,trace

def main():
 rng=np.random.default_rng(SEED); R={}; w=None
 with open(O/'dataset_sintetico.csv','w',newline='') as f:
  for name,p in P.items():
   D,S,T=run(name,p,1 if name=='nominal' else N,rng); R[name]=S; print(name,S,flush=True)
   if name=='nominal':
    with open(O/'trayectoria_nominal.csv','w',newline='') as nf:
     nw=csv.writer(nf); nw.writerow(['etapa_0based','progreso','x_cm','y_cm','theta_rad','holgura_cm','IR_decimal']); nw.writerows(T)
   else:
    if w is None:w=csv.writer(f);w.writerow(D.keys())
    w.writerows(zip(*D.values()))
 R['tiempo_nominal']={'distancia_cm':float(sum(abs(d).sum() for d,a in ph[:6])),'giro_absoluto_deg':float(np.rad2deg(sum(abs(a).sum() for d,a in ph[:6]))),'limite_eje_s':float(sum(np.maximum(abs(d)/V,abs(a)/W).sum() for d,a in ph[:6])),'limite_rueda_s':float(sum(np.maximum((abs(d)+L/2*abs(a))/V,abs(a)/W).sum() for d,a in ph[:6])),'total_eje_s':float(sum(np.maximum(abs(d)/V,abs(a)/W).sum() for d,a in ph)),'total_rueda_s':float(sum(np.maximum((abs(d)+L/2*abs(a))/V,abs(a)/W).sum() for d,a in ph))}; print(R['tiempo_nominal'],flush=True)
 (O/'resumen.json').write_text(json.dumps(R,indent=2))
if __name__=='__main__':main()
