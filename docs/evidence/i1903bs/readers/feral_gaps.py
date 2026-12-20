import sqlite3, json, collections, bisect
db=sqlite3.connect(__import__('sys').argv[1])
ferals=[g for (g,) in db.execute("select guid from bot where class=11")]
cost={441591:50,22568:50,5221:40,106785:35,1822:35,285381:20,1079:20}
CB=set(cost)|{5217,102543,1243807,22812,106839}
n=0;nall=0;tg=0;cat=collections.Counter();catt=collections.Counter()
for g in ferals:
    rows=[(t,json.loads(p)) for t,p in db.execute("select t,payload from event where guid=? and run_id in (3,4) and feature='rotation' and type='cast_verified' order by t",(g,))]
    mv=list(db.execute("select t,feature,type,payload from event where guid=? and run_id in (3,4) and ((feature='avoid' and type='hazard') or (feature='spacing' and type='posture' and payload like '%take_spot_behind%') or (feature='encounter') or (feature='target')) order by t",(g,)))
    ts=[m[0] for m in mv]
    for (a,pa),(b,pb) in zip(rows,rows[1:]):
        if pa['spell'] not in CB or pb['spell'] not in CB: continue
        d=b-a
        if d>8000: continue
        nall+=1
        if d<1750: continue
        n+=1; ex=d-1000; tg+=ex
        pw=pb.get('power_before',999); c=cost.get(pb['spell'])
        energy = c is not None and pw<=c+8
        i=bisect.bisect_left(ts,a); j=bisect.bisect_right(ts,b)
        tags=set()
        for t,f,ty,p in mv[i:j]:
            if f=='avoid' and '"clear"' not in p: tags.add('hazard')
            elif f=='spacing': tags.add('behind')
            elif f=='encounter': tags.add('encounter')
            elif f=='target': tags.add('target_switch')
        if pa.get('target')!=pb.get('target'): tags.add('new_target')
        k=('energy' if energy else 'not_energy')+':'+('+'.join(sorted(tags)) or '-')
        cat[k]+=1; catt[k]+=ex
print("in-combat intervals",nall,"gaps",n,round(n/nall,3))
for k,v in catt.most_common(16): print(cat[k], round(v/tg,3), k)
e=sum(v for k,v in catt.items() if k.startswith('energy'))
print("energy share of excess gap time", round(e/tg,3))
