#!/usr/bin/env python3
"""cross.py FILE.sqlite...: the walks over the edge of an aura that bars targeting: how many for a heal and for a cure, who walked, how they ended, and the walker's and the other's health when it began."""
import sqlite3,sys,json,collections as C,statistics as S
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); T=C.Counter(); ms=[]; O={}; keys=c.execute('select count(*) from keystone_run').fetchone()[0]
    for g,p in c.execute("select guid,payload from event_row where payload like '%\"what\":\"crossing%' order by t"):
        d=json.loads(p)
        if d.get('what')=='crossing': O[g]=d; T['heal' if d.get('heals') else 'cure','member walks' if d.get('bearer') else 'healer walks']+=1
        elif g in O: o=O.pop(g); T['heal' if o.get('heals') else 'cure','ends',d.get('why')]+=1; ms.append((bool(o.get('heals')),d.get('ms',0)))
    print(f.split('/')[-1],'keys',keys,dict(T),'median ms heal',S.median([m for h,m in ms if h] or [0]),'cure',S.median([m for h,m in ms if not h] or [0]))
