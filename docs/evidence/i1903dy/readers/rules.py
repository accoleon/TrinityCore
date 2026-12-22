"""Offline checks of two changed rules on the logged runs.
A. Trinket rule: party-seconds in which two members other than the tank take 35 percent of their maximum health within the next
   5 s (hits before absorbs), in and outside a Feast of Misery; and the uses the 120 s cooldown leaves.
B. Defensive claims: own defensives pressed one after the other on one Feast; the second is held under the new claims when the
   first one's reduction, applied to every tick left, keeps the member above the 10 percent floor (no healing counted)."""
import sqlite3,json,collections,bisect,pickle
rows=pickle.load(open('ours_feast.pkl','rb')); F=collections.defaultdict(set)
for r in rows: F[(r['set'],r['run'],r['party'])].add(r['t0'])
B={1:1099296,4:1050258,7:1146948,11:1198916}
KEEP={118038:.7,22812:.8,61336:.5,108271:.6,1966:.8,31224:0.,5277:.8,23920:.8}
TAKEN={1:.93,4:.85,7:.775,11:.875}
RUNS=collections.defaultdict(set)
for s,r,p in F: RUNS[s].add(r)
for d in ('dd','df','dn'):
    c=sqlite3.connect(d+'.sqlite'); bots={g:(n,k) for g,n,k in c.execute("select guid,name,class from bot")}
    q=f"run_id in ({','.join(map(str,RUNS[d]))})"
    dm=collections.defaultdict(list); hp=collections.defaultdict(list)
    for r,t,g,p in c.execute(f"select run_id,t,guid,payload from event where subsystem='Combat' and feature='damage' and type='taken' and {q} order by t"):
        p=json.loads(p)
        if bots[g][1] in B:
            if p['original']: dm[(r,bots[g][0][-2:],g)].append((t,p['original']))
            hp[(r,g)].append((t,p['hp'],p['health_removed']))
    parties=collections.defaultdict(list)
    for k in dm: parties[k[:2]].append(k)
    true=near=uses=usesnear=feasts=first=0
    for (r,pa),ks in parties.items():
        ts=sorted(F.get((d,r,pa),[])); hits=[]
        for k in ks:
            L=dm[k]; j=0; s=0; i=0; b=B[bots[k[2]][1]]; ok=set()
            T=[t for t,_ in L]; C=[0]
            for _,o in L: C.append(C[-1]+o)
            for sec in sorted({t//1000-x for t in T for x in range(6)}):
                a=bisect.bisect_left(T,sec*1000); e=bisect.bisect_right(T,sec*1000+5000)
                if (C[e]-C[a])*100/b>=35: ok.add(sec)
            hits.append(ok)
        cnt=collections.Counter(s for h in hits for s in h); secs=sorted(s for s,n in cnt.items() if n>=2)
        def isnear(sec): i=bisect.bisect_left(ts,sec*1000-5000); return i<len(ts) and ts[i]-sec*1000<=5500
        true+=len(secs); near+=sum(map(isnear,secs)); last=-999
        for s in secs:
            if s-last>=120: last=s; uses+=1; usesnear+=isnear(s)
    print(d,'A: party-seconds true',true,'at a Feast',near,'| uses on a 120 s cooldown',uses,'of them at a Feast',usesnear)
    P=collections.defaultdict(list)
    for r,t,g,p in c.execute(f"select run_id,t,guid,payload from event where feature='rotation' and type='cast_verified' and {q}"):
        s=json.loads(p)['spell']
        if s in KEEP and bots[g][1] in B: P[(r,g)].append((t,s))
    pairs=held=0; which=collections.Counter()
    for (r,g),L in P.items():
        L.sort(); k=bots[g][1]
        for t0 in sorted(F.get((d,r,bots[g][0][-2:]),[])):
            w=[(t,s) for t,s in L if t0-5000<=t<=t0+4300 and s!=23920]
            if len(w)<2: continue
            keep=1.
            for (ta,a),(tb,b) in zip(w,w[1:]):
                pairs+=1; keep*=KEEP[a]; H=hp[(r,g)]; i=bisect.bisect_left(H,(tb,))
                h=H[i][1]+0 if i<len(H) and H[i][0]-tb<3000 else B[k]
                left=sum(1 for n in range(5) if t0+n*1000>tb)
                per=309333*TAKEN[k]*keep
                if h-left*per>=.1*B[k]: held+=1; which[(a,b)]+=1
    print(d,'B: second defensives on one Feast',pairs,'held now',held,dict(which.most_common(8)))
