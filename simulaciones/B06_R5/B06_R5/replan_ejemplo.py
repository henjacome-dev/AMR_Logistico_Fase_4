"""Ejemplo exclusivamente topológico: no simula la ejecución de la nueva ruta."""
from heapq import heappush,heappop
nodes={(x,y) for x in (-45,0,45,90) for y in (0,45,90,135)}
start=(-45,0);goal=(90,0)
# Arista con caja y acceso que vuelve a activar el guard frontal antes de A.
blocked={((0,0),(45,0)),((45,0),(0,0)),((-45,0),(0,0))}
def astar():
 q=[(0,0,start,[start])];best={start:0}
 while q:
  _,cost,u,path=heappop(q)
  if cost!=best[u]:continue
  if u==goal:return cost,path
  for dx,dy in ((45,0),(-45,0),(0,45),(0,-45)):
   v=(u[0]+dx,u[1]+dy)
   if v not in nodes or (u,v) in blocked:continue
   g=cost+45
   if g<best.get(v,float('inf')):
    best[v]=g;h=abs(goal[0]-v[0])+abs(goal[1]-v[1]);heappush(q,(g+h,g,v,path+[v]))
 return None
if __name__=='__main__':print(astar())
