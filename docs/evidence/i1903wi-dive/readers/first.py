"""first.py FILE.sqlite...: seconds from the summon of each second-gather effigy to the first target order on it, by member, with the effigy's yards to the tank 4 s after the summon, the pull's phase rows (stand) and how the Spirit was woken."""
from hunger import *
def dist(a,b): return ((a[1]-b[1])**2+(a[2]-b[2])**2)**.5 if a and b else None
G=C.defaultdict(list)
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    for K in keys(f):
        E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
        if not E: continue
        e=E[0];S=K['start'];tk=next(g for g in K['members'] if K['members'][g][2]=='tank')
        w=c.execute("select w.how from creature_combat b join creature_woken w on w.combat=b.id where b.run_id=? and b.instance_id=? and b.begin_ms between ? and ? and b.unit in (select id from unit where entry=241814) order by b.begin_ms desc limit 1",(K['run'],K['instance'],S+(e[0]-9)*1000,S+e[0]*1000)).fetchone()
        o=[];st=None
        for t,g,ft,ty,d in K['ev']:
            if e[0]-6<t<e[0]+30 and ft=='pull' and ty=='chain' and d.get('result')=='stand' and st is None: st=t-e[0]
            if e[0]<=t<=e[2] and ft=='controller' and ty=='order' and d.get('kind')=='target' and d.get('target_entry')==245567 and d.get('state')=='issued': o.append((round(t-e[0],1),SP.get(K['members'][g][1])[:4]))
        P=K['pos'].get(f'u{e[4]}') or [None];d=dist(P[0],near(K,tk,e[0]+4))
        G[w and w[0]].append((e[2]-e[0],d,o[0][0] if o else None))
        print(f"{K['label']} lived {e[2]-e[0]:.1f} woken by {w and w[0]} effigy {d or -1:.0f} yd, stand row {st and round(st,1)}, orders {o[:4]}")
for k,v in G.items(): print(k,len(v),'lived median',round(q([x[0] for x in v]),1),'p90',round(q([x[0] for x in v],.9),1),'over 14 s',sum(x[0]>14 for x in v),'effigy yd',round(q([x[1] for x in v if x[1] is not None])),'first order',q([x[2] for x in v if x[2] is not None]))
