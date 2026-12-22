"""The same rule over the reference fights: the creatures struck, the health left, the pulls ahead from the guide's route."""
import sys; sys.path.insert(0,'/tmp/ed')
from refs import load as L; import ref_lust as R, collections, statistics
from replay import Rule,HP,PULLS,NAMED,SP,ahead
mpc=L(); C=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); rule=Rule()
SPN={}
for p in PULLS:
    for s in p['spawns']: SPN[s]=p['n']
for sel in sys.argv[1:] or ['26582959','g1yVTahJpmx7ndZk#33','8AfJQyt2FxjqMhZD#1','KdxzMVGT7PgJZ4LW#4','VqtQ1w4mBkYLD68A#29']:
    ref=mpc.resolve_ref(sel,C); pl=ref.players(); a,_=ref.master(); fr=set(pl)|set(ref.owner())
    ev=[e for e in ref.events('DamageDone','Friendlies',check=False)+ref.events('DamageTaken','Enemies',check=False) if e['type']=='damage' and e.get('sourceID') in fr and a.get(e.get('targetID'),{}).get('gameID') in HP]
    ev.sort(key=lambda e:e['timestamp']); seenk=set(); E=[]
    for e in ev:
        k=(e['timestamp'],e['sourceID'],e['targetID'],e.get('targetInstance'),e['abilityGameID'],e['amount'])
        if k in seenk: continue
        seenk.add(k); E.append((ref.fs(e['timestamp']),(e['targetID'],e.get('targetInstance',0)),a[e['targetID']]['gameID'],e['amount']+e.get('absorbed',0)))
    first={};last={};tot=collections.Counter()
    for t,g,n,x in E: first.setdefault(g,(t,n)); last[g]=t; tot[g]+=x
    # damage on one creature: the party's damage a second over n^0.6, median over the run's seconds of 5 or more enemies
    sec=collections.defaultdict(lambda:[0,set()])
    for t,g,n,x in E: sec[int(t)][0]+=x; sec[int(t)][1].add(g)
    d1=statistics.median(v[0]/len(v[1])**.6 for v in sec.values() if len(v[1])>=5)
    H={g:tot[g] for g in first}
    casts=[];ready=0;hit=collections.Counter();i=0;start=-1;t0=0;held=0;prev=0;bd=set();tr=[]
    for t in range(1,int(E[-1][0])+1):
        while i<len(E) and E[i][0]<=t: hit[E[i][1]]+=E[i][3]; i+=1
        for g in first:
            if first[g][1] in(241812,244100,246404) and last[g]<t: bd.add(first[g][1])
        if t<ready: continue
        al=[g for g in first if first[g][0]<=t<last[g]]
        if not al: continue
        if t-prev>6: held=0
        prev=t; newest=max(first[g][0] for g in al)
        if t-newest<3 : continue     # still drawing: a creature joined in the last 3 s
        # creatures of the route already met: by entry, in route order
        met=collections.Counter(first[g][1] for g in first if first[g][0]<=t); done=set()
        lastn=max([p['n'] for p in PULLS if not p['boss'] and p['spawns'] and p['n']<=mx] ,default=0) if (mx:=ref_pull(t) if False else 0) else 0
        n_seen=sum(met.values()); k=0
        for p in PULLS:
            if p['boss']: continue
            for s in p['spawns']:
                if k<n_seen: done.add(s); k+=1
        boss=any(first[g][1] in(241812,244100,246404) for g in al)
        r=rule.ask(0,d1,.6,0,-1,(boss,False,False,[max(1e5,H[g]-hit[g]) for g in al]),ahead(done,{},set(),bd|({first[g][1] for g in al if first[g][1] in(241812,244100,246404)})),t-t0,start)
        if start<0: start=r['left']+r['sec']; t0=t
        if held and r['worth']<held*1.2: continue
        held=0 if r['cast'] else max(held,r['worth'])
        tr.append((t,len(al),r))
        if r['cast']: casts.append((t+3,len(al),round(r['worth'],1),'boss' if boss else 'trash')); ready=t+603
    act=sorted({round(ref.fs(e['timestamp'])) for e in ref.events('Casts','Friendlies',check=False,extra_ok=True) if e['type']=='cast' and e.get('abilityGameID') in R.LUST})
    print(sel,'d1 %.0fk'%(d1/1e3),'reference',act,'rule',casts)
    if len(sys.argv)>1:
        for t,n,r in tr: print('  ',t,n,{q:r[q] for q in('cast','worth','castw','holdw','next','nextin','nextw','pace')},' '.join(r['ahead'][:8]))
