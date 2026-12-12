"""Extract sparse IR event observations; not a continuous sensor recording."""
import json
from pathlib import Path
root=Path(__file__).resolve().parent
j=json.loads((root/'fixtures/AMR-mision-682968785.json').read_text())
assert j['id']==682968785 and j['result']=='route_acquire_fail' and not j['events_truncated']
assert j['settings']['pivotCoarsePWM']==50 and j['settings']['pivotFinePWM']==35
assert j['event_columns'][:5]==['ms','code','node','heading','pattern']
start=next(e[0] for e in j['events'] if e[1]==80)
assert [(e[0]-start,e[1],e[4]) for e in j['events'] if e[1] in (81,87,118)]==[(480,81,4),(510,87,5),(510,118,5)]
obs={e[0]-start:e[4] for e in j['events'] if e[0]>=start}
# Keep pattern changes only; replay last observed value between events (10 ms grid).
changes=[]
for t,b in sorted(obs.items()):
 if not changes or b!=changes[-1][1]:changes.append((t,b))
assert changes==[(0,2),(400,6),(480,4),(510,5)]
header='// Generated from actual JSON by replay_v191.py. Sparse observations; ZOH replay.\nstatic constexpr unsigned realTrace[][2] = {'+','.join('{%d,%d}'%p for p in changes)+'};\n'
path=root/'fixtures/trace_v191.h'
if __name__=='__main__':path.write_text(header);print('PASS fixture extraction: actual JSON observations 010 -> 011 -> 001 -> 101 at 0/400/480/510 ms.')
