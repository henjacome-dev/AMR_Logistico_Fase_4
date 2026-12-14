"""A* orientation-aware 4x4 graph, consistent with original AS07 node encoding."""
import heapq

def node(s):
    s=s.upper()
    if len(s)!=2 or s[0] not in 'ABCD' or s[1] not in '1234':raise ValueError('Nodo invalido: '+s)
    return 4*(ord(s[0])-65)+int(s[1])-1

def label(n):return chr(65+n//4)+str(n%4+1)

def neighbors(n):
    for d,v in enumerate((n-4,n+1,n+4,n-1)):
        if 0<=v<16 and (d in (0,2) or n//4==v//4):yield d,v

def direction(a,b):
    for h,n in neighbors(a):
        if n==b:return h
    raise ValueError('Nodos no adyacentes')

def heading_at(route,initial,index):
    if not 0<=index<len(route):raise ValueError('Indice de ruta invalido')
    return initial if index==0 else direction(route[index-1],route[index])

def astar(a,b,heading,blocked=(),*,exterior=False):
    blocked=frozenset(blocked)
    if not (0<=a<16 and 0<=b<16 and 0<=heading<=3) or a==b or a in blocked or b in blocked:raise ValueError('Extremos invalidos o bloqueados')
    if exterior and not (a//4==3,a%4==0,a//4==0,a%4==3)[heading]:raise ValueError('Orientacion exterior invalida')
    h=lambda n:abs(n//4-b//4)+abs(n%4-b%4)
    q=[(h(a),0,a,heading,(a,))];best={(a,heading):0}
    while q:
        _,g,n,hd,path=heapq.heappop(q)
        if g!=best[(n,hd)]:continue
        if n==b:return list(path)
        for d,v in neighbors(n):
            if v in blocked or (d-hd)%4==2:continue
            if g+1<best.get((v,d),999):
                best[(v,d)]=g+1;heapq.heappush(q,(g+1+h(v),g+1,v,d,path+(v,)))
    raise ValueError('No hay ruta ADT compatible con bloqueos')

def checkpoint(s,route,heading,id,dest):
    if not (s.get('id')==id and s.get('result')=='obstacle_checkpoint' and s.get('route_phase')=='finished' and s.get('checkpoint') is True and s.get('route_uncertain') is False and s.get('position_uncertain') is False and s.get('route_origin_confirmed') is True and s.get('ir_fresh') is True and s.get('pattern')=='111' and s.get('applied_i')==s.get('applied_d')==0):raise ValueError('No se acredito checkpoint de retorno')
    i=s.get('route_index')
    if not isinstance(i,int) or not 0<=i<len(route)-1 or s.get('route_node')!=route[i] or s.get('route_heading')!=heading_at(route,heading,i):raise ValueError('Pose incompatible con orden')
    n=s.get('blocked_node')
    if n!=route[i+1] or n in (dest,route[i]):raise ValueError('Bloqueo invalido o destino protegido')
    return route[i],s['route_heading'],n
