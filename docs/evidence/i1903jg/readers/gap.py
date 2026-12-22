"""gap.py DB:RUN SUFFIX FROM TO: the decisions of a party in a gap, seconds of the stretch, without the repeated rows"""
import sys; from heart import *
P=party(sys.argv[2]); a,b=map(float,sys.argv[3:5]); last=None
SK={('pull','capacity'),('lead','regroup')}
for t,m,f,ty,d,x,y in rows(P,['pull','recovery','lead','run','step','boon','gate','hold','executor','route','way','wipe','death','consumable','prep','door','navlink','loot','encounter']):
    if not a<=t<=b or f=='encounter' and ty!='move_ability' or (f,ty) in(('pull','engaged'),('pull','stand_pack'),('pull','target_damage'),('pull','stats'),('pull','route_skip')) or ty=='capacity' and d.get('result') in('incoming','learn'): continue
    d={k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k not in('group','instance_id')}
    print(f"{t:6.1f} {m} ({x or 0:.0f},{y or 0:.0f}) {f}.{ty} "+' '.join(f'{k}={v}' for k,v in d.items())[:int(sys.argv[5]) if len(sys.argv)>5 else 210])
