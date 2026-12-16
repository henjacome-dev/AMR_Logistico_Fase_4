/* A* on 4×4 grid, state includes heading. No 180° turns. */
(function(root){
const name=n=>String.fromCharCode(65+Math.floor(n/4))+(n%4+1);
const dir=(a,b)=>b===a-4?0:b===a+4?2:Math.floor(a/4)===Math.floor(b/4)&&b===a+1?1:Math.floor(a/4)===Math.floor(b/4)&&b===a-1?3:-1;
const neighbors=n=>[n-4,n+1,n+4,n-1].filter(m=>m>=0&&m<16&&dir(n,m)>=0);
const distance=(a,b)=>Math.abs((a>>2)-(b>>2))+Math.abs(a%4-b%4);
const edgeKey=(a,b)=>Math.min(a,b)+":"+Math.max(a,b);
function astar(start,goal,blocked=[],heading=null,blockedEdges=[]){
 const edges=new Set(blockedEdges);
 if(!Number.isInteger(start)||!Number.isInteger(goal)||start<0||start>15||goal<0||goal>15||blocked.includes(goal)||blocked.includes(start))return null;
 const open=[{n:start,h:heading,g:0,path:[start],turns:0}], best=new Map();
 while(open.length){open.sort((a,b)=>(a.g+distance(a.n,goal))-(b.g+distance(b.n,goal))||a.turns-b.turns||a.n-b.n);const s=open.shift(),k=s.n+':'+s.h;if(best.has(k)&&best.get(k)<=s.g)continue;best.set(k,s.g);if(s.n===goal)return s.path;
 for(const n of neighbors(s.n)){const h=dir(s.n,n);if(edges.has(edgeKey(s.n,n))||blocked.includes(n)||(s.h!==null&&(h+4-s.h)%4===2))continue;const t=s.h!==null&&h!==s.h?1:0;open.push({n,h,g:s.g+1+t*.001,turns:s.turns+t,path:[...s.path,n]});}}
 return null;
}
function valid(path){return Array.isArray(path)&&path.length>1&&path.every((n,i)=>Number.isInteger(n)&&n>=0&&n<16&&(!i||dir(path[i-1],n)>=0)&&(i<2||path[i-2]!==n));}
const api={name,dir,neighbors,astar,valid,edgeKey};if(typeof module!=='undefined')module.exports=api;else root.Planner=api;
})(typeof window==='undefined'?globalThis:window);
