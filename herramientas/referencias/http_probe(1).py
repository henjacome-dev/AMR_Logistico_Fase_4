#!/usr/bin/env python3
"""Read-only HTTP timing probe: status and preview only, NEVER starts or renews motors."""
import argparse, http.client, json, time, secrets, statistics
from pathlib import Path
from urllib.parse import urlencode
HOST='192.168.4.1'; PORT=80

def call(path, data=None, timeout=.25):
    c=http.client.HTTPConnection(HOST,PORT,timeout=timeout)
    out={'path':path,'http':None}; start=time.perf_counter(); phase='connect'
    try:
        c.connect(); out['connect_ms']=round((time.perf_counter()-start)*1000,3)
        phase='send'; t=time.perf_counter()
        c.request('GET' if data is None else 'POST',path,body=None if data is None else urlencode(data),headers={'Connection':'close','Cache-Control':'no-cache','Content-Type':'application/x-www-form-urlencoded'})
        out['send_ms']=round((time.perf_counter()-t)*1000,3)
        phase='headers'; t=time.perf_counter(); r=c.getresponse();out['headers_ms']=round((time.perf_counter()-t)*1000,3);out['http']=r.status
        phase='body'; t=time.perf_counter(); raw=r.read();out['body_ms']=round((time.perf_counter()-t)*1000,3)
        phase='decode'; payload=json.loads(raw) if r.status==200 else None
        return out,payload
    except Exception as e:
        out['error']=type(e).__name__+': '+str(e);out['phase']=phase
        return out,None
    finally:
        out['total_ms']=round((time.perf_counter()-start)*1000,3);c.close()

def safe(s):
    return isinstance(s,dict) and s.get('ready') is True and s.get('blocked') is False and s.get('result')!='running' and all(s.get(k)==0 for k in ('target_a','target_b','applied_a','applied_b'))

def read(path):
    last=None
    for _ in range(3):
        last,data=call(path,timeout=1.0)
        if last['http']==200 and data is not None:return data
        if last['http'] in (400,403,404,409):break
        time.sleep(.15)
    return {'read_error':last}

def main():
    p=argparse.ArgumentParser();p.add_argument('--count',type=int,default=120);p.add_argument('--out',type=Path,default=Path('HTTP_evidencia.json'));a=p.parse_args()
    if not 1<=a.count<=180:p.error('count: 1–180')
    boot=read('/api/boot');before=read('/api/motor/status');assert safe(before),'Robot no listo o inmovil; cancelar.'
    token=before.pop('token');runtime0=read('/api/runtime');tag0=secrets.randbelow(4000000000)+1
    evidence={'boot':boot,'before':before,'runtime_before':runtime0,'timeout_s':.25,'interval_s':.1,'requests':[]}
    print('SOLO LECTURA. Motores desenergizados; no abrir otras pestanas durante la captura.')
    try:
        for i in range(a.count):
            start=time.perf_counter();tag=tag0+i;is_get=i%2==0
            path=('/api/motor/status' if is_get else '/api/loc/preview')+'?diag_seq='+str(tag)
            q,data=call(path,None if is_get else {'token':token,'mode':'kin_ground','v':'0.15','w':'0'})
            q['tag']=tag;q['kind']='status' if is_get else 'preview'
            q['ok']=q['http']==200 and data is not None and (safe(data) if is_get else data.get('preview_only') is True)
            evidence['requests'].append(q)
            print(i+1,q['kind'], 'OK' if q['ok'] else q.get('error',f"HTTP {q['http']}"),q['total_ms'],'ms',flush=True)
            if is_get and data is not None and not safe(data):raise RuntimeError('Robot dejo de estar listo/inmovil; prueba cancelada.')
            time.sleep(max(0,.1-(time.perf_counter()-start)))
    except (Exception,KeyboardInterrupt) as e:evidence['aborted']=str(e)
    finally:
        after=read('/api/motor/status');after.pop('token',None);evidence['after']=after;evidence['runtime_after']=read('/api/runtime')
        if boot.get('version')=='1.9.6-b01h1' and safe(after):
            pages=[];rows=[];cursor=0;end=None
            for _ in range(15):
                page=read('/api/http/diag?after='+str(cursor));pages.append({k:v for k,v in page.items() if k!='rows'})
                if 'rows' not in page:break
                if end is None:end=page['total']
                rows.extend(r for r in page['rows'] if r[0]<end)
                if page['next']>=end or page['next']<=cursor:break
                cursor=page['next']
            evidence['server_pages']=pages;evidence['server_rows']=rows;evidence['server_columns']=['serial','tag','at_us','mutex_wait_us','handler_us','handle_client_us','kind','outcome']
            index={r[1]:r for r in rows if r[1]}
            for q in evidence['requests']:
                if q['tag'] in index:q['server']=index[q['tag']]
        good=[q['total_ms'] for q in evidence['requests'] if q['ok']]
        evidence['summary']={'sent':len(evidence['requests']),'ok':len(good),'errors':len(evidence['requests'])-len(good),'mean_ok_ms':statistics.mean(good) if good else None,'max_ok_ms':max(good) if good else None,'fail_phases':{ph:sum(not q['ok'] and q.get('phase','http_or_validation')==ph for q in evidence['requests']) for ph in ('connect','send','headers','body','decode','http_or_validation')}}
        a.out.write_text(json.dumps(evidence,indent=2)+'\n',encoding='utf-8');print(json.dumps(evidence['summary'],indent=2));print('Evidencia:',a.out.resolve())
if __name__=='__main__':main()
