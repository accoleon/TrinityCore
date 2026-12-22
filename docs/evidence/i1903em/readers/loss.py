"""Health the members (tank left out) lose a second in our +24 trash fights, percent of their maximum, by the number of enemies the party hits: 10 s windows with
every member alive, Feast of Misery ticks (1238725) left out."""
import sqlite3,json,collections,pickle,bisect,statistics as st
from table import O
g=collections.defaultdict(list)
for d,o in O.items():
    c=sqlite3.connect(f'../scratch/{d}.sqlite'); L=collections.defaultdict(float); mem=collections.defaultdict(set)
    for r,n,cl,t,p in c.execute("select run_id,b.name,b.class,t,payload from event e join bot b using(guid) where subsystem='Combat' and feature='damage' and type='taken'"):
        k=(r,n[-2:])
        if k not in o['other']: continue
        p=json.loads(p)
        if cl!=10: mem[k].add(n)
        if cl==10 or p['spell']==1238725 or not p.get('max_hp'): continue
        L[(k,t//10000)]+=p['health_removed']/p['max_hp']
    for k,v in o['other'].items():
        W=collections.defaultdict(set)
        for t,g_,e,gg,a,kl,x,y in v: W[t//10000].add((e,gg))
        dead={t//10000 for t,_ in o['dead'].get(k,[])}
        for w,s in W.items():
            if w in dead or w-1 in dead: continue
            g[min(len(s),16)].append(100*L[(k,w)]/10/max(1,len(mem[k])))
for n in sorted(g): print(n,len(g[n]),'mean %/s',round(st.mean(g[n]),2),'per enemy',round(st.mean(g[n])/n,3))
