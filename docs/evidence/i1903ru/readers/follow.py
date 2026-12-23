"""Every recorded draw of a gather: whether Blood Boil (two charges, 7.5 s each) is ready 2.2 s after a strike would open there, else Death and Decay"""
import sqlite3,json
from collections import Counter,defaultdict
c=sqlite3.connect('file:'+__import__('os').environ['EVENTS']+'?mode=ro',uri=True)
nm={r[0]:r[1] for r in c.execute('select guid,name from bot')}
casts=defaultdict(list)
for g,t,p in c.execute("select guid,t,payload from event where run_id=2 and feature='rotation' and type='cast_verified'"):
    d=json.loads(p); casts[g].append((t,d.get('spell') or d.get('spell_id')))
R=Counter(); n=0; ready=Counter()
for g,t,p in c.execute("select guid,t,payload from event where run_id=2 and feature='pull' and type='chain' and payload like '%\"result\":\"draw\"%'"):
    d=json.loads(p); n+=1; at=t+2200
    L=casts[g]
    bb=[x for x,s in L if s==50842 and x<=at]; dd=[x for x,s in L if s==43265 and x<=t]; dc=[x for x,s in L if s==195292 and x<=t]
    # Blood Boil: two charges, 7.5 s each
    ch=2.0; last=None
    for x in bb:
        if last is not None: ch=min(2.0,ch+(x-last)/7500)
        ch=max(0.0,ch-1); last=x
    if last is not None: ch=min(2.0,ch+(at-last)/7500)
    boil=ch>=.98; decay=not dd or t-dd[-1]>=15000
    ready['Blood Boil at +2.2 s' if boil else 'no Blood Boil, Death and Decay ready' if decay else 'neither']+=1
print('draws',n,dict(ready))
