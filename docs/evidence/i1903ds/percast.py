"""Feral damage per cast of the builders and finishers by enemies struck around the cast, bleeds attributed to the spell that applies them."""
import sqlite3,json,sys
from collections import defaultdict
c=sqlite3.connect(sys.argv[1]); run=int(sys.argv[2])
G={1822:'Rake',155722:'Rake',106785:'Swipe',213764:'Swipe',405233:'Swipe (Thrash)',285381:'Primal Wrath',1079:'Rip',391356:'Tear',22568:'Bite/Ravage',441591:'Bite/Ravage',391710:'Rampant Ferocity',441812:'Dreadful Wound',5221:'Shred'}
CAST={1822:'Rake',106785:'Swipe',213764:'Swipe',285381:'Primal Wrath',22568:'Bite/Ravage',441591:'Bite/Ravage',5221:'Shred'}
B=[(1,1),(2,3),(4,6),(7,99)]
dm=defaultdict(float); n=defaultdict(int); sec=defaultdict(int); hit=defaultdict(int); amb=defaultdict(int)
for (name,) in c.execute("select distinct name from e where run_id=? and name like 'Tuf%'",(run,)).fetchall():
    tg=defaultdict(set); D=[];C=[]
    for t,ty,f,p in c.execute("select t,type,feature,payload from e where run_id=? and name=?",(run,name)):
        p=json.loads(p)
        if ty=='done' and f=='damage':
            tg[t//1000].add(p['target_guid']); D.append((t,p['spell'],p['amount']))
        elif ty in('cast_verified','cast_unverified') and p['spell'] in CAST: C.append((t,p['spell']))
    def b(t):
        k=len(set().union(*(tg.get(t//1000+d,set()) for d in(-1,0,1))))
        return next((i for i,(lo,hi) in enumerate(B) if lo<=k<=hi),None)
    for s in tg: 
        if b(s*1000) is not None: sec[b(s*1000)]+=1
    for t,s,a in D:
        if s in G and b(t) is not None: dm[b(t),G[s]]+=a; hit[b(t),G[s]]+=1
    for t,s in C:
        if b(t) is not None: n[b(t),CAST[s]]+=1
for i,(lo,hi) in enumerate(B):
    print(f"-- {lo}-{hi} enemies, {sec[i]} s")
    for g in dict.fromkeys(G.values()):
        k={'Swipe (Thrash)':'Swipe','Rip':'Primal Wrath','Tear':'Primal Wrath','Rampant Ferocity':'Bite/Ravage','Dreadful Wound':'Bite/Ravage'}.get(g,g)
        if n[i,k]: print(f"   {g:18} {dm[i,g]/1e3/n[i,k]:8.0f}k per {k} cast ({n[i,k]} casts, {60*n[i,k]/sec[i]:.1f}/min), {hit[i,g]/n[i,k]:.1f} hits")
