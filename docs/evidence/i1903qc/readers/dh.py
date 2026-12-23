import sys,json,collections as C;sys.path.insert(0,'readers')
from mj import load
# defensive_hit outcome by driver spell, set, +24
for d in('po','no'):
  T=C.Counter();W=C.Counter()
  for P in load(d):
    if P['lv']!=24: continue
    for e in P['ev']:
        q=e[4]
        if e[3]=='defensive_hit' and q['driver_spell'] in(1234681,1235125,1234734,1238725,1238687):
            st='covered' if q['covered'] else 'standing' if q['own_standing'] else 'none' if q['no_defensive'] else 'order:'+q['order_state']+':'+q['order_reason']
            T[(q['driver_spell'],P['mem'].get(e[1]),st)]+=1; 
            if q['died']: W[(q['driver_spell'],P['mem'].get(e[1]),st)]+=1
  print('==',d)
  for k,v in sorted(T.items(),key=str): print(k,v,'died',W[k])
