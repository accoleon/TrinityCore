"""ready.py: the chance of a first death over the creatures met against the deaths, by how many of the party's group defensives (Healing Tide, Spirit Link, Rallying Cry) are ready at the stand and by the haste."""
from calib import *
import math, sqlite3
A='/home/accoleon/wowmidnight-runtime/evidence/i1903ii/work/arc/'
CD={108280:120,98008:180,97462:180}  # the shortest repeats of the record
def casts():
    out=collections.defaultdict(list)
    from extract import SETS as S
    for k,(p,runs) in S.items():
        c=sqlite3.connect(f'file:{A}{p}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
        for r in runs:
            for t,g,s in c.execute("select t,guid,json_extract(payload,'$.spell') from event where run_id=? and subsystem='Combat' and ((feature='cooldown' and type='cast') or (feature='rotation' and type='cast_verified')) and json_extract(payload,'$.spell') in (108280,98008,97462)",(r,)): out[k,r,n.get(g,'')[-2:],s].append(t)
    return out
if __name__=='__main__':
    C=casts(); print({s:sum(len(v) for k,v in C.items() if k[3]==s) for s in CD})
    for s in CD:
        d=[b-a for k,v in C.items() if k[3]==s for v in [sorted(v)] for a,b in zip(v,v[1:]) if b-a>5000]; print(s,'shortest repeats s',[round(x/1000) for x in sorted(d)[:8]])
    T=collections.defaultdict(list); U=collections.defaultdict(list); start={}
    for k,(p,runs) in __import__('extract').SETS.items():
        c=sqlite3.connect(f'file:{A}{p}?mode=ro',uri=True)
        for r in runs:
            for t,g in c.execute("select min(t),json_extract(payload,'$.group') from event where run_id=? and feature='run' and type='keystone' and payload like '%\"running\"%' group by 2",(r,)): start[k,r,g]=t
    for f in F:
        if not met(f) or f['d']['chain'] not in (12,21,11): continue
        _,r,g=f['key']; name=next(iter(f['role']))[-2:]; at=start[f['set'],r,g]+f['tkey']*1000+max(0,(f['o'].get('draw_s') or 0))*1000
        n=sum(not any(0<at-x<CD[s]*1000 for x in C.get((f['set'],r,name,s),[])) for s in CD)
        x=(chance(N,f),died(f),f); T[n].append(x); U[f['d']['lust'],n].append(x)
    def row(l,g):
        ex=sum(min(2.0,-math.log(max(1e-9,1-x[0]))) for x in g); d=sum(x[1] is not None for x in g); print(f'{l:36} n {len(g):3} deaths {d:2} hazard projected {ex:5.1f} ratio {d/ex:.2f}')
    for n in sorted(T): row(f'{n} ready at the stand',T[n])
    for n in sorted(U): row(f'haste {n[0]}, {n[1]} ready',U[n])
