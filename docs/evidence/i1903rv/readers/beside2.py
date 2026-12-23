"""beside2.py: the seconds a recorded key loses to pulls refused beside a fight for the bound of the whole alone: the refusal's added chance is at most 0.05 and the whole passes 0.35; from the first such row to the pull's first blow"""
import json,sqlite3,collections as C
from gap import S
out=C.defaultdict(list)
for k in sorted(S):
    if k[:2] not in('rg','qz'): continue
    db=sqlite3.connect(f'file:{k[:2]}.sqlite?immutable=1',uri=True); s=S[k]; seen={}; beg={}
    for t,p in db.execute("select t,payload from event where run_id=2 and feature='pull' and type in('leftover','capacity') and t between ? and ? order by t",(s.s['start'],s.s['start']+3700000)):
        p=json.loads(p)
        if p.get('instance_id')!=s.s['inst']: continue
        x=(t-s.s['start'])/1000
        if p.get('result')=='decide':
            for u in (p.get('route_pulls') or '').split(','):
                if u: 
                    n=int(u.split('.')[0]); 
                    if n in seen and n not in beg: beg[n]=x
        elif 'added_chance' in p:
            n=p.get('route_pull') or p.get('next_pull') or p.get('refused_pull')
            txt=json.dumps(p)
            if 'projection' in txt and p['added_chance'] is not None and 0<=p['added_chance']<=.05 and p['chance']>.35:
                import re
                m=re.findall(r'(\d+):projection',txt)
                for n in map(int,m): seen.setdefault(n,(x,p['chance'],p['added_chance']))
    out[k[:3]].append({n:(round(beg[n]-seen[n][0]) if n in beg else None,round(seen[n][1],2)) for n in seen})
for g in out:
    print(g)
    for r in out[g]: print('  ',{n:r[n] for n in sorted(r)},'sum',sum(v[0] or 0 for v in r.values()))
