"""plan.py ARCHIVE [LABEL,..]: per key every errand on one line: second it was given, member, spawn, > second and way it ended (landed, missed, or - when the order was closed before its use), with the
carried pack's draw, the route pull, the healers' wait and the rows none, reserve, handed_over and opening_left between them."""
from common import *
want=set(sys.argv[2].split(',')) if len(sys.argv)>2 else None
K={11000478:'bush478',11000480:'bush480',11000458:'pool458',11000498:'pool498',11000453:'barrel453',11000469:'barrel469',11000479:'barrel479',11000492:'barrel492'}
nm=lambda s:K.get(s,'urn'+str(s)[-2:])
for k,(l,run,inst,start,end) in KEYS.items():
    if want and l not in want: continue
    b=boss_at(k) or end; ev=[]; open_={}
    for ty in('errand','use_end','none','reserve','handed_over','turned_back'):
        for t,g,p in rows(k,'gate',ty,hi=b): ev.append((t,g,ty,p))
    for t,g,p in rows(k,'pull','carry',hi=b):
        if p.get('result') in('opening_left','floor_place','boss_opening'): ev.append((t,g,p['result'],p))
    for t,g,p in rows(k,'pull','route_pull',hi=b): ev.append((t,g,'route_pull '+str(p.get('route_pull')),p))
    ev.sort(key=lambda x:x[0]); print(f"== {l} {ROUTE[k]} boss {sec(k,b):.0f}"); out=[]
    for t,g,ty,p in ev:
        who=SPEC[MEMBERS[g][2]][:4]; s=sec(k,t)
        if ty=='errand':
            if g in open_: out[open_[g]]+=' > - '
            open_[g]=len(out); out.append(f"{s:.0f} {who} {nm(p['spawn'])}")
        elif ty=='use_end' and g in open_: out[open_.pop(g)]+=f" > {s:.0f} {p['result']}"
        elif ty=='use_end': out.append(f"{s:.0f} {who} {nm(p['spawn'])} {p['result']} (own)")
        else: out.append(f"[{s:.0f} {ty}{' '+p['ways'] if 'ways' in p else ''}]")
    print('   '+'; '.join(out))
