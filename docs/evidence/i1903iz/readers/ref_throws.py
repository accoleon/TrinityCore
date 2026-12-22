import sys, math, bisect, collections as C, statistics as st
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import ref_hits as X
REF = {'26582959': (270, 507), '7gZwzt2h9YMVcFTQ#4': (270, 526), '2hWPTdbq1fjvVR6H#24': (282, 556), '27700909': (286, 479), '27596246': (273, 539)}
for sel,(a,b) in REF.items():
    r = X.mpc.resolve_ref(sel, X.mpc.WclCache(X.mpc.runtime_root()/'cache'/'warcraftlogs')); pl=r.players(); fs=r.fs; P=r.positions()
    mx={m:X.med([q[5] for q in P.get(f'{m}.0',[]) if q[5] and a<q[0]<b]) for m in pl}
    nm={k:v['spec'].split('-')[1][:6] for k,v in pl.items()}
    dt=[e for e in r.events('DamageTaken','Friendlies',a,b,check=False) if e.get('abilityGameID')==1234734]
    print('##',r.label,{nm[k]:mx[k] for k in pl}, C.Counter((e['type'],e.get('hitType')) for e in dt)); print('raw',dt[0])
    B=[]
    src=C.Counter(e.get('sourceID') for e in dt).most_common(1)[0][0]
    bk=max([k for k in P if k.split('.')[0]==str(src)],key=lambda k:sum(a<q[0]<b for q in P[k])); B=P[bk]
    def at(k,t):
        v=P[k]; i=bisect.bisect(v,[t]); l=v[max(i-1,0)]; n=v[min(i,len(v)-1)]
        if n[0]==l[0]: return l[1],l[2]
        q=min(max((t-l[0])/(n[0]-l[0]),0),1); return l[1]+(n[1]-l[1])*q,l[2]+(n[2]-l[2])*q
    last=-99; s0=0; 
    for e in dt:
        t=fs(e['timestamp']); 
        if t-last>10: s0=t; print()
        last=t; k=e['targetID']; q=at(f'{k}.0',t); d=math.dist(q,at(bk,t)); near=sorted((round(math.dist(q,at(f'{o}.0',t))),nm[o]) for o in pl if o!=k)
        print(f"{t-a:6.1f} +{t-s0:4.2f} {nm.get(k,k):7} thrown+{t-s0-d/20:5.2f} d {d:4.1f} amt {e.get('amount',0)/mx[k]:.2f} abs {e.get('absorbed',0)/mx[k]:.2f} mit {e.get('mitigated',0)/mx[k]:.2f} unm {e.get('unmitigatedAmount',0)/mx[k]:.2f} raw {e.get('unmitigatedAmount',0)} ht {e.get('hitType')} hp {e.get('hitPoints')} {near[:2]}")
