#!/usr/bin/env python3
"""Where a party's time goes from its staging: per 20 s the tank's place, creatures damaged, party damage, the run's walk and hold rows.
usage: line.py DB RUN SUFFIX FROM TO"""
import sqlite3,json,sys,collections
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); R=int(sys.argv[2]); s=sys.argv[3]; a,b=int(sys.argv[4]),int(sys.argv[5])
names=dict(c.execute("select guid,name from bot")); m=[g for g,n in names.items() if n.endswith(s) and n[:4] in("Viad","Kuko","Tufl","Tret","Saed")]; q=",".join(map(str,m))
tank=[g for g in m if names[g].startswith('Viad')][0]
o=c.execute(f"select max(t) from event where run_id=? and guid in({q}) and feature='stage' and type in('atboss','afterboss')",(R,)).fetchone()[0]
B=collections.defaultdict(lambda:[None,set(),0,collections.Counter()])
for t,g,f,ty,p,x,y in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in({q}) and t between ? and ?",(R,o+a*1000,o+b*1000)):
    k=int((t-o)/20000)*20; r=B[k]
    if g==tank and x: r[0]=(round(x),round(y))
    if f=='damage' and ty in('done','white'):
        d=json.loads(p); r[2]+=d.get('amount',0) or 0
        if (d.get('target_guid') or '').startswith('Creature'): r[1].add((d['target_guid'],d.get('target')))
    elif g==tank and f in('pull','lead','step','run','shelter','controller','follow','prep','pace','capacity') and ty not in('capacity','order','defensive_hit','melee_gate'): 
        d=json.loads(p); w=d.get('why') or d.get('reason') or d.get('result') or d.get('what') or d.get('state') or ''
        r[3][f"{f}.{ty}:{str(w)[:60]}"]+=1
for k in sorted(B):
    r=B[k]; print(k,r[0],f"{r[2]/1e6:.1f}M",dict(collections.Counter(n for _,n in r[1])),dict(r[3].most_common(6)))
