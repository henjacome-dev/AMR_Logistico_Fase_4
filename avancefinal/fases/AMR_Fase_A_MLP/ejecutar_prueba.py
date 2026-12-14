import argparse,csv,time,statistics,json
from pathlib import Path
import serial
p=argparse.ArgumentParser();p.add_argument('--port',required=True);p.add_argument('--n',type=int,default=100);p.add_argument('--solo-replay',action='store_true');p.add_argument('--sin-replay',action='store_true');a=p.parse_args();assert 1<=a.n<=500
root=Path(__file__).resolve().parent; out=root/'evidencia_esp32'/time.strftime('%Y%m%d_%H%M%S');out.mkdir(parents=True)
s=serial.Serial(a.port,115200,timeout=2);time.sleep(2);s.reset_input_buffer()
def send(c):s.write((c+'\n').encode())
def read(prefix,timeout=10):
 end=time.monotonic()+timeout
 while time.monotonic()<end:
  l=s.readline().decode(errors='replace').strip()
  if l.startswith('ERR,'):raise RuntimeError(l)
  if l.startswith(prefix):return l.split(',')
 raise TimeoutError(prefix)
try:
 send('INFO');info=read('INFO,');print(info)
 send('BENCH');b=read('BENCH,');keys=['n','media_us','mediana_us','p95_us','heap_antes','heap_despues','heap_min_antes','heap_min_despues','param_bytes','scaler_bytes','sketch_bytes'];assert len(b)==len(keys)+1,b
 (out/'benchmark.json').write_text(json.dumps(dict(zip(keys,map(float,b[1:]))),indent=2));print(b)
 if not a.sin_replay:
  with (root/'pruebas/vectores_referencia.csv').open() as f: rows=[r for r in csv.DictReader(f) if r['grupo']=='iluminacion_alta']
  with (out/'replay.csv').open('w',newline='') as f:
   w=csv.writer(f);w.writerow(['R','G','B','C','real','python','esp32','coincide','error_prob_max','us']);ok=0
   for r in rows:
    send('P '+' '.join(r[k] for k in ['R','G','B','C']));v=read('P,');match=v[5]==r['python'];ok+=match;err=max(abs(float(v[6+i])-float(r['p'+str(i+1)])) for i in range(4));w.writerow(v[1:5]+[r['estacion'],r['python'],v[5],int(match),err,v[10]]);f.flush()
   print('Replay:',ok,'/',len(rows))
 if not a.solo_replay:
  if info[1]!='READY':raise RuntimeError('TCS no disponible. Revisar conexiones.')
  print('Prueba física: iluminación distinta a entrenamiento; mantener altura y modo documentados. No mover motores.')
  condition=input('Describe iluminación, altura y protección: ').strip();assert condition
  (out/'condiciones.txt').write_text(condition,encoding='utf8')
  counts={}; colors={'E1':'azul','E2':'amarillo','E3':'verde','E4':'rojo'}
  with (out/'captura_real.csv').open('w',newline='') as f:
   w=csv.writer(f);w.writerow(['real','R','G','B','C','esp32','p1','p2','p3','p4','us']);
   for label,color in colors.items():
    input(f'Coloca {color} ({label}) bajo el TCS y pulsa ENTER: ');send(f'CAP {a.n}');hits=invalid=0
    for _ in range(a.n):
     v=read('S,');w.writerow([label]+v[1:]);f.flush();hits+=v[5]==label;invalid+=v[5]=='INVALID'
    read('DONE');counts[label]={'n':a.n,'aciertos':hits,'invalidos':invalid};print(label,counts[label])
  total=sum(x['n'] for x in counts.values());hits=sum(x['aciertos'] for x in counts.values());(out/'exactitud.json').write_text(json.dumps({'condicion':condition,'por_clase':counts,'n':total,'aciertos':hits,'exactitud':hits/total},indent=2));print('Exactitud:',hits/total)
finally:s.close();print('Evidencias:',out)
