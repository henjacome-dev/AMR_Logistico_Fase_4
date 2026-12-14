"""Offline accreditation of original RC25. Never opens a connection to AMR."""
import csv, json, hashlib, itertools, sys, contextlib, io, tempfile, types, time
from pathlib import Path
from collections import deque, Counter
from unittest.mock import patch
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT/'original'))
import planner_v110 as p
import mission_v110_rc25 as m
OUT=ROOT/'resultados'
# Independent reference: coordinates rather than original neighbor generator.
DIR=((-1,0),(0,1),(1,0),(0,-1))
def ref(a,b,h,blocked):
    q=deque([(a,h,0)]); seen={(a,h)}
    while q:
        n,hd,d=q.popleft()
        if n==b:return d
        r,c=divmod(n,4)
        for k,(dr,dc) in enumerate(DIR):
            rr,cc=r+dr,c+dc
            if not(0<=rr<4 and 0<=cc<4) or (k-hd)%4==2:continue
            z=4*rr+cc
            if z in blocked or (z,k) in seen:continue
            seen.add((z,k));q.append((z,k,d+1))
    return None

def verify_route(route,a,b,h,blocked):
    assert route[0]==a and route[-1]==b and not set(route)&set(blocked)
    for u,v in zip(route,route[1:]):
        r,c=divmod(u,4);rr,cc=divmod(v,4)
        d=DIR.index((rr-r,cc-c)); assert (d-h)%4!=2;h=d

def write_csv(path,rows):
    with path.open('w',newline='',encoding='utf-8') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)

def exhaustive():
    rows=[]; counts=Counter()
    for a,b in itertools.permutations(range(16),2):
        options=[()]+[(x,) for x in range(16) if x not in (a,b)]
        for blocked in options:
            for h in range(4):
                expected=ref(a,b,h,blocked)
                try: route=p.astar(a,b,h,blocked)
                except ValueError: route=None
                if route is not None:verify_route(route,a,b,h,blocked)
                actual=None if route is None else len(route)-1
                assert actual==expected,(a,b,h,blocked,actual,expected)
                counts['sin_bloqueo' if not blocked else 'un_bloqueo']+=1
                counts['ruta' if route else 'sin_ruta']+=1
                rows.append(dict(origen=p.label(a),destino=p.label(b),rumbo='NESW'[h],bloqueos=';'.join(map(p.label,blocked)),tramos_astar='' if actual is None else actual,tramos_bfs='' if expected is None else expected,resultado='sin_ruta' if route is None else 'ruta',coincide=1))
    write_csv(OUT/'comparacion_astar_bfs.csv',rows)
    return dict(counts)

def make_checkpoint(route,n,ident):
    i=route.index(n)-1;a=route[i];h=p.direction(a,n)
    s=dict(id=ident,result='obstacle_checkpoint',route_phase='finished',checkpoint=True,route_uncertain=True,position_uncertain=True,route_origin_confirmed=True,ir_fresh=True,pattern='010',applied_i=0,applied_d=0,route_index=i,route_node=a,route_heading=h,blocked_node=n)
    ev=[[100,14,a,h,7,0,0],[600,15,a,h,2,0,0],[700,132,a,h,2,0,0]]
    return s,dict(mission_id=ident,route_log=dict(events=ev))

def replan_sequence():
    a,b,h=p.node('A4'),p.node('D2'),3; blocked=set(); rows=[]
    for k,name in enumerate(['C2','C1','C3',None]):
        route=p.astar(a,b,h,blocked); verify_route(route,a,b,h,blocked)
        assert len(route)-1==ref(a,b,h,blocked)
        n=p.node(name) if name else None
        actual=route[:route.index(n)] if name else route
        rows.append(dict(etapa=k,origen=p.label(a),rumbo='NESW'[h],bloqueos_previos=';'.join(map(p.label,sorted(blocked))),ruta_planificada=' -> '.join(map(p.label,route)),prefijo_hasta_checkpoint=' -> '.join(map(p.label,actual)),nuevo_bloqueo=name or '',tramos_planificados=len(route)-1,fuente='reconstruccion_computacional'))
        if name:
            s,rec=make_checkpoint(route,n,k+1)
            with contextlib.redirect_stdout(io.StringIO()):a,h,n=m.center_candidate(s,route,h,rec,b,500)
            blocked.add(n)
    write_csv(OUT/'secuencia_replanificada.csv',rows)
    assert [r['prefijo_hasta_checkpoint'] for r in rows]==['A4 -> A3 -> A2 -> B2','B2 -> B1','B1 -> B2 -> B3','B3 -> B4 -> C4 -> D4 -> D3 -> D2']
    return rows

def supervisor(blocks,mutation=None):
    """Exercise actual main() with fake run_leg/boot; no real serial, socket or HTTP."""
    fake=types.SimpleNamespace(request=lambda path: {'version':'1.10.0-rc25-adt-precision'} if path=='/api/boot' else (_ for _ in ()).throw(AssertionError(path)))
    ncall=0
    def leg(base,wire,ws,route,h,blocked,args,exterior,deadline,rec):
        nonlocal ncall
        ncall+=1; rec.update(path=route,heading=h,blocked=sorted(blocked),finished_pc=time.monotonic())
        if ncall>1: assert args.resume_checkpoint==ncall-1
        if ncall<=len(blocks):
            s,r=make_checkpoint(route,p.node(blocks[ncall-1]),ncall);rec.update(r)
            if mutation and ncall==1:mutation(s,rec)
        else:
            s=dict(result='line_junction',route_node=route[-1],route_index=len(route)-1,route_uncertain=False,position_uncertain=False)
            rec.update(mission_id=ncall,route_log=dict(events=[]))
        rec['final_status']=s
        return s
    with tempfile.TemporaryDirectory() as t:
        argv=['mission','A4','D2','--heading','W','--interior','--vmax','HIGH','--auto-replan','--validated-stop','--out',t]
        with patch.dict(sys.modules,{'AS07_stage':fake,'B08_run':types.SimpleNamespace(),'websocket':types.SimpleNamespace()}),patch.object(m,'run_leg',leg),patch('builtins.input',return_value='ARRANCAR'),patch.object(sys,'argv',argv),contextlib.redirect_stdout(io.StringIO()):
            rc=m.main()
        f=next(f for f in Path(t).glob('*.json') if not f.stem.endswith('_parcial'))
        result=json.loads(f.read_text())['summary']
    return rc,result,ncall

def tests():
    checks=[]
    def check(name,func):
        func();checks.append(dict(prueba=name,resultado='PASS'))
    def reject(fn):
        try:fn()
        except (RuntimeError,ValueError):return
        raise AssertionError('No rechazado')
    a,b=p.node('A4'),p.node('D2');r=p.astar(a,b,3);n=p.node('C2')
    check('origen igual destino',lambda:reject(lambda:p.astar(a,a,3)))
    check('destino bloqueado',lambda:reject(lambda:p.astar(a,b,3,{b})))
    check('origen bloqueado',lambda:reject(lambda:p.astar(a,b,3,{a})))
    check('orientacion exterior invalida',lambda:reject(lambda:p.astar(a,b,0,exterior=True)))
    check('sin ruta con vecinos bloqueados',lambda:reject(lambda:p.astar(a,b,3,{p.node('A3'),p.node('B4')})))
    for name,mod in [('ID incorrecto',lambda s,rec:s.update(id=99)),('IR no fresco',lambda s,rec:s.update(ir_fresh=False)),('PWM no cero',lambda s,rec:s.update(applied_i=30)),('patron invalido',lambda s,rec:s.update(pattern='000')),('nodo bloqueado incorrecto',lambda s,rec:s.update(blocked_node=b)),('rumbo incompatible',lambda s,rec:s.update(route_heading=0)),('sin evento certificacion',lambda s,rec:rec['route_log']['events'].pop()),('centrado insuficiente',lambda s,rec:rec['route_log']['events'][1].__setitem__(0,550)),('certificacion prematura',lambda s,rec:rec['route_log']['events'][2].__setitem__(0,650))]:
        def f():
            s,rec=make_checkpoint(r,n,1);mod(s,rec);reject(lambda:m.center_candidate(s,r,3,rec,b,500))
        check('checkpoint: '+name,f)
    def full():
        rc,row,calls=supervisor(['C2','C1','C3']);assert rc==0 and row['success']==1 and row['replans']==3 and calls==4 and row['blocked_nodes']=='C1;C2;C3'
    check('supervisor: tres replans y destino virtual',full)
    def bad():
        rc,row,calls=supervisor(['C2'],lambda s,rec:s.update(ir_fresh=False));assert rc==1 and row['success']==0 and row['replans']==0 and calls==1
    check('supervisor: checkpoint rechazado sin nuevo tramo',bad)
    def no_route():
        # At initial A4, block A3; subsequently B4. With both neighbors blocked, no escape.
        rc,row,calls=supervisor(['A3','B4']);assert rc==1 and row['success']==0 and row['reason'].startswith('no_route:') and row['replans']==1 and calls==2,(rc,row,calls)
    check('supervisor: sin ruta alternativa, termina orden',no_route)
    write_csv(OUT/'pruebas_checkpoint_supervisor.csv',checks)
    return checks

def plots(rows):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    fig,axs=plt.subplots(2,2,figsize=(10,9),layout='constrained')
    for ax,row in zip(axs.flat,rows):
        for i in range(4):
            ax.plot([0,3],[i,i],color='#cbd5e1',lw=1);ax.plot([i,i],[0,3],color='#cbd5e1',lw=1)
        for i,j in itertools.product(range(4),repeat=2):
            ax.scatter(j,i,c='#64748b',s=18);ax.text(j+.08,i+.10,p.label(4*i+j),fontsize=9,color='#334155')
        def coords(s):return [(p.node(n)%4,p.node(n)//4) for n in s.split(' -> ')]
        xy=coords(row['ruta_planificada']);ax.plot(*zip(*xy),ls='--',c='#64748b',lw=2,label='Ruta calculada')
        xy=coords(row['prefijo_hasta_checkpoint']);ax.plot(*zip(*xy),c='#2563eb',lw=3,marker='o',ms=4,label='Prefijo / tramo reconstruido')
        for name in filter(None,row['bloqueos_previos'].split(';')):
            n=p.node(name);ax.scatter(n%4,n//4,marker='X',c='#dc2626',s=120,zorder=5)
        if row['nuevo_bloqueo']:
            n=p.node(row['nuevo_bloqueo']);ax.scatter(n%4,n//4,marker='X',c='#ea580c',s=150,zorder=6,label='Nuevo bloqueo')
        ax.set_title(f"Etapa {row['etapa']} | {row['origen']} → D2",loc='left',fontsize=13);ax.set(xlim=(-.35,3.45),ylim=(3.4,-.35),aspect='equal',xticks=range(4),xticklabels=list('1234'),yticks=range(4),yticklabels=list('ABCD'))
        ax.spines[['top','right','left','bottom']].set_visible(False);ax.tick_params(length=0)
    fig.suptitle('RC25 | Reconstrucción A* con tres bloqueos de nodo\nAzul: prefijo histórico reproducido; gris: ruta planificada; X: bloqueo',fontsize=14)
    fig.savefig(OUT/'rutas_replanificadas.png',dpi=180);plt.close(fig)

def main():
    OUT.mkdir(exist_ok=True)
    c=exhaustive();rows=replan_sequence();t=tests();plots(rows)
    summary={'naturaleza':'pruebas offline; no ensayos fisicos','astar':c,'total_comparaciones':c['sin_bloqueo']+c['un_bloqueo'],'coincidencias':c['sin_bloqueo']+c['un_bloqueo'],'pruebas_especificas':len(t),'etapas_reconstruidas':len(rows),'replanificaciones_reconstruidas':3,'sha256_fuentes':{f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in sorted((ROOT/'original').glob('*.py'))}}
    (OUT/'resumen.json').write_text(json.dumps(summary,indent=2,ensure_ascii=False),encoding='utf-8');print(json.dumps(summary,indent=2,ensure_ascii=False))
if __name__=='__main__':main()
