"""ev.py: enemy casts of a fight as (second, 'begin', spell, unit, entry); ours from the creatures' samples, tomb waves from the root's first tick."""
import os
SETS=(os.environ.get("SETS") or "ra,rb").split(",")
import base,json,collections as C,statistics as st
RUNS=json.load(open('logs.json'))
def allsets():
    L=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS]
    O=[(f"{d}-{S['label']}",S) for d in SETS for S in base.keys(d)]
    return L,O
def casts(S,spell):
    if S['label'].startswith('log '): return sorted(e[0] for e in S['enemy'] if e[2]==spell and e[1]=='begin')
    out=[]
    for u,v in S['ctarget'].items():
        last=None
        for t,tg,fl,sp in v:
            if sp==spell and (last is None or t-last>6): out.append(t)
            if sp==spell: last=t
    return sorted(out)
def fight(S):
    """Avatar's first and last blow, the end of the pack: the last blow on a creature struck during the Avatar's life."""
    a=[r for r in S['dealt'] if r[3]==241869 and r[0]>=S['from']-1]
    lo,hi=a[0][0],a[-1][0];first={}
    last={}
    for r in S['dealt']:
        if r[0]<S['from']-1: continue
        first.setdefault(r[2],r[0]);last[r[2]]=r[0]
    end=max(last[u] for u in last if first[u]<=hi and last[u]>=lo)
    return lo,hi,end
def waves(S):
    """[(landing, {member:(first tick,last tick,ticks,sum)})]"""
    w=[]
    for r in S['taken']:
        if r[4]!=1241464: continue
        if not w or r[0]-w[-1][0]>16: w.append((r[0],{}))
        m=w[-1][1];x=m.get(r[1]);d=r[5]+(r[6] or 0)
        m[r[1]]=(x[0],r[0],x[2]+1,x[3]+d) if x else (r[0],r[0],1,d)
    return w
