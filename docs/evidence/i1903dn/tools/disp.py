# Insatiable Hunger 1238801 applications: how many are dispelled and how soon, for healers, members with Razor Dive 1238439 then, and the others.
import sqlite3,sys,json,statistics as st
from collections import defaultdict
for db in sys.argv[2:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); hi=int(sys.argv[1])*1000; D=defaultdict(list)
    A={};Z=[]
    M={g:(r,s0) for g,r,s0 in q.execute("select m.guid,m.role,k.started_ms from keystone_member m join keystone_run k on k.id=m.keystone_run")}
    for t,ty,p in q.execute("select t,type,payload from event_row where feature='dispel' and type in('applied','ended') order by t"):
        d=json.loads(p); g=d.get('target_guid')
        if g not in M or t>M[g][1]+hi: continue
        k=(d['app'],g)
        if ty=='applied': A[k]=[d['aura'],g,t,None,'']
        elif k in A: A[k][3]=t; A[k][4]=d['why']
    R=[a for a in A.values() if a[0]==1238439]
    for a in A.values():
        if a[0]!=1238801: continue
        rz=any(r[1]==a[1] and r[2]<=a[2]+1000 and (r[3] or 9e18)>=a[2] for r in R)
        cls='healer' if M[a[1]][0]=='healer' else 'razor' if rz else 'other'
        D[cls].append((a[3]-a[2])/1000 if a[4]=='dispel' else None)
    print(db)
    for c,l in D.items():
        x=[z for z in l if z is not None]; print("  ",c,"applied",len(l),"dispelled",len(x),"after s median",round(st.median(x),1) if x else None)
