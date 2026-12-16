"""Captura MLP desde R13, exclusivamente observacion HTTP en reposo."""
import argparse,csv,json,statistics,time,urllib.request,urllib.error
from pathlib import Path

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--ip',default='192.168.4.1')
    p.add_argument('--estacion',choices=['E1','E2','E3','E4'],required=True)
    p.add_argument('--muestras',type=int,default=100)
    p.add_argument('--salida',type=Path,required=True)
    args=p.parse_args()
    if not 1<=args.muestras<=1000:p.error('muestras debe estar entre 1 y 1000')
    if args.salida.exists():p.error('El archivo de salida ya existe; elija otro para conservar evidencia')
    rows=[];last=None;attempts=0
    fields=['model','engine','status','valid','station','color','probabilities','r','g','b','c','samples','age_ms','sample_mode','inference_us','parameter_bytes','scaler_bytes','heap_before_bytes','heap_after_bytes','min_heap_bytes','sketch_bytes','expected','correct']
    args.salida.parent.mkdir(parents=True,exist_ok=True)
    try:
        with args.salida.open('x',newline='',encoding='utf-8') as f:
            w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
            while len(rows)<args.muestras and attempts<args.muestras*5:
                attempts+=1
                req=urllib.request.Request('http://'+args.ip+'/api/mlp',headers={'Cache-Control':'no-cache'})
                with urllib.request.urlopen(req,timeout=3) as response:d=json.load(response)
                if d.get('model')!='MLP-3-8-4':raise RuntimeError('Respuesta no corresponde a MLP R13')
                key=(d['engine'],d['samples'])
                if last and (key[0]!=last[0] or key[1]<last[1]):raise RuntimeError('Cambio de motor de navegacion o reinicio: cerrar la captura')
                if key!=last and d['samples']>0:
                    last=key;d['expected']=args.estacion;d['correct']=int(d['valid'] and d['station']==args.estacion)
                    d['probabilities']=json.dumps(d['probabilities']);w.writerow({k:d[k] for k in fields});f.flush();rows.append(d)
                    print(f"{len(rows)}/{args.muestras}: {d['station']} {d['status']} {d['inference_us']} us")
                time.sleep(.25)
    except (KeyboardInterrupt,urllib.error.URLError,RuntimeError,KeyError,ValueError) as e:
        print('Captura interrumpida; se conservan las filas adquiridas:',e)
    times=[r['inference_us'] for r in rows if r['valid']]
    print(json.dumps({'muestras':len(rows),'objetivo':args.muestras,'completa':len(rows)==args.muestras,'correctas':sum(r['correct'] for r in rows),'exactitud_pct':100*sum(r['correct'] for r in rows)/len(rows) if rows else None,'latencia_mediana_us':statistics.median(times) if times else None},ensure_ascii=False,indent=2))
    return 0 if len(rows)==args.muestras else 1
if __name__=='__main__':raise SystemExit(main())
