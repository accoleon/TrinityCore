"""Which logged hits the row gate `loss over 2 s or 3 s >= N percent for the member and two others` separates: for every
defensive the Arms, Feral and Outlaw rows cast, and every Feast's first tick, the health a member's hits took (before absorbs,
percent of its maximum) in the 3 s that followed. Also: the share of Feasts whose member had its defensive on cooldown."""
import sqlite3,json,collections,bisect,pickle
rows=pickle.load(open('ours_feast.pkl','rb')); F=collections.defaultdict(set)
for r in rows: F[(r['set'],r['run'],r['party'])].add(r['t0'])
B={1:1099296,4:1050258,7:1146948,11:1198916}
def q(v,p): v=sorted(v); return round(v[min(len(v)-1,int(len(v)*p))]) if v else None
for d in ('df','dn'):
    c=sqlite3.connect(d+'.sqlite'); bots={g:(n,k) for g,n,k in c.execute("select guid,name,class from bot")}
    dm=collections.defaultdict(list)
    for r,t,g,p in c.execute("select run_id,t,guid,payload from event where subsystem='Combat' and feature='damage' and type='taken' order by t"):
        p=json.loads(p)
        if p['original']: dm[(r,g)].append((t,p['original'],p['source_entry'],p['spell']))
    def loss(r,g,t,ms): L=dm[(r,g)]; i=bisect.bisect_left(L,(t,)); return sum(o for tt,o,_,_ in L[i:i+60] if tt<=t+ms)*100/B[bots[g][1]]
    party=collections.defaultdict(list)
    for r,g in dm:
        if bots[g][1]!=10: party[(r,bots[g][0][-2:])].append(g)
    E=collections.defaultdict(list); N=collections.defaultdict(list)
    for r,t,g,p in c.execute("select run_id,t,guid,payload from event where feature='rotation' and type='cast_verified'"):
        s=json.loads(p)['spell']
        if s not in(118038,22812,61336,1966) or bots[g][1] not in B: continue
        pa=bots[g][0][-2:]; ts=sorted(F.get((d,r,pa),[])); i=bisect.bisect_left(ts,t-4500)
        at='feast' if i<len(ts) and ts[i]-t<=5000 else 'elsewhere'
        E[(s,at)].append(loss(r,g,t,3000)); N[(s,at)].append(sum(loss(r,o,t,3000)>=35 for o in party[(r,pa)] if o!=g))
    for k in sorted(E): print(d,k,'uses',len(E[k]),'loss in 3 s % median',q(E[k],.5),'p90',q(E[k],.9),'own>=35 and two others>=35:',sum(a>=35 and b>=2 for a,b in zip(E[k],N[k])))
    fl=[loss(r,g,t-1500,3000) for (s,r,pa),ts in F.items() if s==d for t in ts for g in party[(r,pa)]]
    print(d,'Feast, 1.5 s before its first tick: loss in 3 s median',q(fl,.5),'p10',q(fl,.1))
