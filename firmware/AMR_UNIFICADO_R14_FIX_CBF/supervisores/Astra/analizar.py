#!/usr/bin/env python3
"""Lee solo JSON locales completos de RC24/RC25. No se conecta al robot."""
import argparse,csv,json
from collections import Counter
from pathlib import Path
from planner_v110 import label

def ir(e):return format(e[4],'03b')[::-1] if e else ''
def pct(n,total):return round(100*n/total,2) if total else ''
def save(path,rows):
    if not rows:return
    with path.open('w',newline='',encoding='utf-8-sig') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)

def read(orders):
    turns=[];runs=[];errors=[]
    for order in orders:
        summary=order['summary']
        for j,leg in enumerate(order['legs'],1):
            common=dict(orden=summary['order_id'],tramo=j,firmware=summary['firmware'])
            r=leg.get('route_log')
            if not r or r.get('events_truncated',True) or len(r['events'])!=r['total']:
                errors.append((common['orden'],j));continue
            ev=r['events']; st=r.get('steering',{}); ns=st.get('samples',0)
            f=r.get('failure') or {}
            runs.append(dict(**common,ruta='-'.join(map(label,r['path'])),fin_tramo=r['result'],fase_fallo=f.get('phase',''),
                IR_fallo=format(f['ir']['pattern_bits'],'03b')[::-1] if f else '',
                modo=summary.get('mode','ruta'),linea=summary.get('linea','RC24'),
                muestras_recta=st.get('samples',''),centro_pct=pct(st.get('centered',0),ns),
                extremo_pct=pct(st.get('edge',0),ns),cambios_lado_por_100=pct(st.get('reversals',0),ns),
                variacion_matriz_pp=st.get('variation_raw',''),variacion_salida_pp=st.get('variation_out','')))
            for idx,start in enumerate(ev):
                if start[1]!=5:continue
                end=next((k for k in range(idx+1,len(ev)) if ev[k][1] in (3,5,11,12,30)),len(ev))
                block=ev[idx:end]
                def get(code):return next((v for v in block if v[1]==code),None)
                def at(code):return get(code)[0]-start[0] if get(code) else ''
                cut=get(6);stable=get(90);confirm=get(93)
                powered=next((v for v in block if v[1]==70 and v[5]*v[6]<0),None)
                rise=next((v for v in block if v[1]==70 and abs(v[5])==563 and abs(v[6])==512 and v[5]*v[6]<0),None)
                side=('I' if powered[5]<0 else 'D') if powered else ''
                cp=j>1 and idx==next(i for i,v in enumerate(ev) if v[1]==5) and not any(v[1]==30 for v in ev[:idx])
                if get(123):reason='ensayo_detenido'
                elif confirm:reason='centro_confirmado'
                elif get(91):reason='salida_sin_confirmacion_93'
                else:reason=r['result']
                turns.append(dict(**common,nodo=label(start[2]),sentido=side,desde_checkpoint=int(cp),
                  inicio_ms=start[0],orden_ms=r['settings'].get('turn90'+('L' if side=='I' else 'R'),'') if side else '',
                  giro_ms=at(6),ms_a_pico=rise[0]-start[0] if rise else '',ms_evento_73=at(73),
                  evento_73_pwm_cero=int(get(73)[5]==get(73)[6]==0) if get(73) else '',
                  IR_inicio=ir(start),IR_corte=ir(cut),IR_tras_pausa=ir(get(7)),
                  IR_estable_90=ir(stable),IR_al_seguir=ir(get(1)),IR_confirmado_93=ir(confirm),
                  tiempo_al_centro_ms=confirm[0]-get(91)[0] if confirm and get(91) else '',estado_giro=reason))
    return runs,turns,errors

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('carpeta',type=Path)
    p.add_argument('--salida',type=Path,default=Path('analisis'))
    a=p.parse_args()
    unique={}
    for f in a.carpeta.glob('*.json'):
        if f.name.endswith('_parcial.json'):continue
        obj=json.loads(f.read_text(encoding='utf-8-sig'))
        if isinstance(obj,dict) and 'summary' in obj and 'legs' in obj:
            key=obj['summary']['order_id']
            if key in unique and unique[key]!=obj:raise ValueError('Conflicto de orden '+key)
            unique[key]=obj
    if not unique:p.error('Sin registros finales en esta carpeta')
    orders=sorted(unique.values(),key=lambda z:z['summary']['utc'])
    runs,turns,errors=read(orders)
    a.salida.mkdir(parents=True,exist_ok=True)
    save(a.salida/'tramos.csv',runs);save(a.salida/'giros.csv',turns)
    print(len(orders),'ordenes,',len(runs),'tramos con log completo,',len(turns),'giros iniciados')
    print('IR en evento 90',dict(Counter(t['IR_estable_90'] or 'sin evento' for t in turns)))
    print('Fallas finales',dict(Counter(t['fin_tramo'] for t in runs if t['fase_fallo'])))
    print('Confirmaciones en movimiento (93)',sum(bool(t['IR_confirmado_93']) for t in turns))
    if errors:print('Tramos omitidos por falta de eventos completos',errors)
if __name__=='__main__':main()
