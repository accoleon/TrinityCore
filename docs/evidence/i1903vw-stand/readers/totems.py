"""totems.py DB: Magma Totem 248666: life of each totem, Searing Magma 1246825 hits by totem, by role, the most one member took within 6 s, distances."""
from common import *
import collections
n=0;hits=0;life=[];most=collections.Counter();dist=[];spec=collections.Counter();six=[]
for k,v in KEYS.items():
    g=','.join(map(str,guids(k)));n+=1
    r=c.execute(f"select d.t,d.guid,d.source,d.x/100.0,d.y/100.0 from damage_taken d where d.run_id=? and d.spell=1246825 and d.guid in ({g}) and d.t between ? and ? order by d.t",(v[1],v[3],v[4])).fetchall()
    hits+=len(r);by=collections.defaultdict(list)
    pos={u:(x,y) for u,x,y in c.execute("select s.unit,s.x/100.0,s.y/100.0 from creature_sample s join unit u on u.id=s.unit where s.run_id=? and s.instance_id=? and u.entry=248666 group by s.unit",(v[1],v[2]))}
    for t,m,s,x,y in r:
        by[s].append(t);spec[who(m)]+=1
        if s in pos: dist.append(math.hypot(x-pos[s][0],y-pos[s][1]))
    life+=[(b[-1]-b[0])/1000+.25 for b in by.values()]
    per=collections.defaultdict(list)
    for t,m,*_ in r: per[m].append(t)
    for m,ts in per.items():
        for i,t in enumerate(ts):
            six.append((sum(1 for q in ts if t-6000<q<=t),v[0],round(sec(k,t),1),who(m)))
life.sort();dist.sort();six.sort(reverse=True)
q=lambda a,p:round(a[int(p*(len(a)-1))],1) if a else None
print('keys',n,'hits a key',round(hits/n,1),'totems a key',round(len(life)/n,1),'hits a totem',round(hits/max(1,len(life)),1),'first to last hit s',q(life,.5),q(life,.9),q(life,1),'distance',q(dist,.5),q(dist,.9),q(dist,1),dict(spec),'most hits on one in 6 s',six[:4])
