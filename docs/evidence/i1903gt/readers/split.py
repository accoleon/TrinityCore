#!/usr/bin/env python3
"""The seconds of each walking party by route pull (18-21) and cause: fight, recovery (a member dead or run back), wind (nobody fights
while a wind blows or is announced), drink, walk/other. One second belongs to the first cause that holds, in the order recovery, fight, wind, drink, walk.
usage: split.py DB RUN GUIDE SUFFIXES [END_S]"""
import sqlite3,json,sys,re,collections,statistics
db,run,guide,suf=sys.argv[1],int(sys.argv[2]),sys.argv[3],sys.argv[4].split(','); endS=float(sys.argv[5]) if len(sys.argv)>5 else 1e9
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); L=json.loads; route={}
for l in open(guide):
    m=re.match(r'route keystone (\d+) spawn ([\d,]+).*?reference first hit (\d+)',l)
    if m:
        for s in m[2].split(','): route[int(s)]=int(m[1])
names=dict(c.execute("select guid,name from bot")); now=c.execute("select max(t) from event where run_id=?",(run,)).fetchone()[0]
A=collections.defaultdict(list)
for s in suf:
    m=[g for g,n in names.items() if n.endswith(s) and n[:4] in('Viad','Kuko','Tufl','Tret','Saed')]; q=",".join(map(str,m))
    o=c.execute(f"select t from event where run_id=? and guid in({q}) and feature='stage' and type='afterboss'",(run,)).fetchone()[0]
    sp=c.execute(f"select min(t) from event where run_id=? and guid in({q}) and t>=? and feature='damage' and type in('done','white') and json_extract(payload,'$.target')='Sentinel of Winter'",(run,o)).fetchone()[0]
    e=min(sp or now,o+int(endS*1000),now); first={}
    for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='pull' and type='engaged' order by t",(run,o,e)):
        r=route.get(L(p).get('spawn_id'))
        if r and 15<=r<22: first.setdefault(r,t)
    cuts=sorted((t,r) for r,t in first.items())
    def spans(ts,gap):
        out=[]
        for t in ts:
            if out and t-out[-1][1]<=gap: out[-1][1]=t
            else: out.append([t,t])
        return out
    F=spans([t for (t,) in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and feature='damage' and type in('done','white','taken') order by t",(run,o,e))],3500)
    Rk=[];st=None
    for t,f,ty in c.execute(f"select t,feature,type from event where run_id=? and guid in({q}) and t between ? and ? and ((feature='recovery' and type in('start','resume')) or (feature='death' and type='died')) order by t",(run,o,e)):
        if ty in('start','died'): st=st or t
        elif st: Rk.append((st,t)); st=None
    if st: Rk.append((st,e))
    W=[]
    for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='shelter' and type='phase' order by t",(run,o,e)):
        d=L(p)
        if d.get('phase') in('warning','wind'): W.append((t,t+d['ms_until_calm']))
    Dk=[(t,t+8000) for t,p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='consumable' and type='used'",(run,o,e)) if L(p)['category'] in('drink','food')]
    K=[t for (t,) in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and feature='pull' and type='kill'",(run,o,e))]
    IN=lambda S,t: any(a<=t<=b for a,b in S)
    out=[]
    for i,(t,r) in enumerate(cuts):
        u=cuts[i+1][0] if i+1<len(cuts) else e; n=collections.Counter()
        for x in range(t,u,1000):
            n['recovery' if IN(Rk,x) else 'fight' if IN(F,x) else 'wind' if IN(W,x) else 'drink' if IN(Dk,x) else 'walk']+=1
        out.append(f"{r}: {(u-t)/1000:.0f} s {dict(n)} kills {sum(t<=k<u for k in K)}")
        for k in('recovery','fight','wind','drink','walk'): A[r,k].append(n[k])
    print(s,'\n   '+'\n   '.join(out))
print('\nroute pull | cause: median (min-max)')
for r in range(15,22): print(r,'|',' | '.join(f"{k} {statistics.median(A[r,k]):.0f} ({min(A[r,k])}-{max(A[r,k])})" for k in('fight','recovery','wind','drink','walk') if A[r,k]))
