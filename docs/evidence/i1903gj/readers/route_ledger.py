#!/usr/bin/env python3
"""Seconds and deaths per route pull 15-21 on the way from The Hoardmonger's kill to Sentinel of Winter, against run 26582959 (+24).
A route pull's time runs from its first engaged spawn to the next route pull's first engaged spawn (the last one's to the Sentinel's
pull or the end); what comes before the first one is `walk`. Seconds of a party recovery are given apart.
usage: route_ledger.py DB RUN GUIDE SUFFIXES [kill|stage] [END_S]"""
import sqlite3,json,sys,re,collections,statistics
db,run,guide,suf=sys.argv[1],int(sys.argv[2]),sys.argv[3],sys.argv[4].split(',')
mode=sys.argv[5] if len(sys.argv)>5 else 'kill'; endS=float(sys.argv[6]) if len(sys.argv)>6 else 1e9
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
route={}; ref={}
for l in open(guide):
    m=re.match(r'route keystone (\d+) spawn ([\d,]+).*?reference first hit (\d+)',l)
    if m:
        ref[int(m[1])]=int(m[3])
        for s in m[2].split(','): route[int(s)]=int(m[1])
names=dict(c.execute("select guid,name from bot"))
now=c.execute("select max(t) from event where run_id=?",(run,)).fetchone()[0]
P=range(15,22); T=collections.defaultdict(list); X=collections.Counter()
for s in suf:
    m=[g for g,n in names.items() if n.endswith(s) and n[:4] in('Viad','Kuko','Tufl','Tret','Saed')]; q=",".join(map(str,m))
    inst=[json.loads(p)['instance_id'] for (p,) in c.execute(f"select payload from event where run_id=? and guid in({q}) and feature='run' and type='keystone' order by t",(run,)) if json.loads(p).get('result')=='running'][0]
    if mode=='kill':
        r=c.execute("select ended_ms from encounter where run_id=? and instance_id=? and name like '%Hoardmonger%' and result='kill'",(run,inst)).fetchone()
        if not r: print(s,'no kill of The Hoardmonger'); continue
        o=r[0]
    else: o=c.execute(f"select t from event where run_id=? and guid in({q}) and feature='stage' and type='afterboss'",(run,)).fetchone()[0]
    # The Sentinel's pull: the party's first damage on it (an `encounter` row is written only when the pull ends).
    sp=c.execute(f"select min(t) from event where run_id=? and guid in({q}) and t>=? and feature='damage' and type in('done','white') and json_extract(payload,'$.target')='Sentinel of Winter'",(run,o)).fetchone()[0]
    e=min(sp or now,o+int(endS*1000),now)
    first={}
    for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='pull' and type='engaged' order by t",(run,o,e)):
        r=route.get(json.loads(p).get('spawn_id'))
        if r in P: first.setdefault(r,t)
    seq=sorted((t,r) for r,t in first.items()); cuts=[(o,'walk')]+seq
    D=[t for (t,) in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and feature='death' and type='died'",(run,o,e))]
    rec=[]; st=None
    for t,ty in c.execute(f"select t,type from event where run_id=? and guid in({q}) and t between ? and ? and feature='recovery' and type in('start','resume') order by t",(run,o,e)):
        if ty=='start': st=st or t
        elif st: rec.append((st,t)); st=None
    if st: rec.append((st,e))
    out=[]
    for i,(t,r) in enumerate(cuts):
        u=cuts[i+1][0] if i+1<len(cuts) else e
        d=sum(t<=x<u for x in D); w=sum(max(0,min(u,b)-max(t,a)) for a,b in rec)/1000
        out.append(f"{r}: {(u-t)/1000:.0f} s"+(f" (recovery {w:.0f})" if w>=1 else '')+(f", {d} deaths" if d else ''))
        T[r].append((u-t)/1000); X[r]+=d
    print(f"{s} {'pulled the Sentinel at' if sp and sp<=e else 'not at the Sentinel after'} {(e-o)/1000:.0f} s, {len(D)} deaths | "+' | '.join(out))
print('\nroute pull | reference +24 s | ours median (min-max, parties) | deaths')
ref['walk']=507.5; ref[22]=918.8  # The Hoardmonger's kill and the Sentinel's pull in the log
for r in ['walk']+list(P):
    if T[r]:
        nxt=ref[16] if r=='walk' else ref.get(r+1)
        rs=round(nxt-ref[r]) if nxt and ref.get(r) else '-'
        print(r,'|',rs,'|',f"{statistics.median(T[r]):.0f} ({min(T[r]):.0f}-{max(T[r]):.0f}, {len(T[r])})",'|',X[r])
