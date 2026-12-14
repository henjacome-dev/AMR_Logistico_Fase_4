import argparse,csv,math,time,pathlib,statistics
P=pathlib.Path(__file__).resolve().parent

def read(name,field):
 with (P/name).open(newline='') as f:
  rows=list(csv.DictReader(f)); out={}
  for r in rows:
   i=int(r['id']); assert i not in out,'ID duplicado'; v=float(r[field]); assert math.isfinite(v),'Valor no finito';out[i]=(int(r['mm']),int(r['alpha10']),v)
  assert set(out)==set(range(1,11)),'Faltan casos';return out

def capture(port):
 import serial
 with serial.Serial(port,115200,timeout=1) as s:
  time.sleep(3);s.reset_input_buffer();s.write(b'RUN\n');end=time.monotonic()+20;rows=[];started=False;finished=False
  while time.monotonic()<end:
   line=s.readline().decode(errors='replace').strip()
   if line=='INIT_ERROR':raise RuntimeError(line)
   if line=='BEGIN_B':started=True;rows=[];continue
   if line=='END_B':finished=started;break
   if started and line:rows.append(line.split(','))
  if not finished or len(rows)!=10:raise RuntimeError('Captura incompleta: revisar puerto y firmware')
  for r in rows:
   if len(r)!=5:raise RuntimeError('Fila inválida')
  with (P/'resultados_efll.csv').open('w',newline='') as f:
   w=csv.writer(f);w.writerow(['id','mm','alpha10','efll_cm_s','latencia_us']);w.writerows(rows)

def compare(tol):
 ref=read('referencia_numerica.csv','referencia_cm_s');mat=read('resultados_matlab.csv','matlab_cm_s');ef=read('resultados_efll.csv','efll_cm_s');errs=[];res=[]
 for i in sorted(ref):
  assert ref[i][:2]==mat[i][:2]==ef[i][:2],f'Entradas distintas en caso {i}'
  m,e=mat[i][2],ef[i][2];err=abs(m-e);errs.append(err);res.append([i,*ref[i],m,e,err,abs(m-ref[i][2]),abs(e-ref[i][2]),'PASS' if err<=tol else 'FAIL'])
 with (P/'comparacion_final.csv').open('w',newline='') as f:
  w=csv.writer(f);w.writerow(['id','mm','alpha10','referencia_cm_s','matlab_cm_s','efll_cm_s','error_matlab_efll','error_matlab_ref','error_efll_ref','estado']);w.writerows(res)
 print(f'Coincidencias bajo tolerancia {tol} cm/s: {sum(x<=tol for x in errs)}/10; MAE={statistics.mean(errs):.9f}; máximo={max(errs):.9f}; RMSE={math.sqrt(statistics.mean(x*x for x in errs)):.9f}')
 if max(errs)>tol:raise SystemExit(2)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--port');p.add_argument('--tolerancia',type=float,default=.05);a=p.parse_args();assert a.tolerancia>=0 and math.isfinite(a.tolerancia)
 if a.port:capture(a.port)
 if not (P/'resultados_matlab.csv').exists() or not (P/'resultados_efll.csv').exists():print('Pendiente: resultados_matlab.csv y resultados_efll.csv reales. No se genera comparación final.');raise SystemExit(1)
 compare(a.tolerancia)
