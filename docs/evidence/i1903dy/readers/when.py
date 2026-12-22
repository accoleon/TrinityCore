import sqlite3,json,collections,pickle,bisect
rows=pickle.load(open('ours_feast.pkl','rb')); F=collections.defaultdict(set)
for r in rows: F[(r['set'],r['run'],r['party'])].add(r['t0'])
for d in ('dn','df'):
    c=sqlite3.connect(d+'.sqlite'); bots={g:n for g,n in c.execute("select guid,name from bot")}
    H=collections.defaultdict(collections.Counter); D=collections.defaultdict(list)
    for r,t,g,p in c.execute("select run_id,t,guid,payload from event where feature='rotation' and type='cast_verified'"):
        p=json.loads(p)
        if p['spell'] in(118038,22812,61336,108271,1966,31224,5277,23920): D[(p['spell'])].append((r,t,g))
    for s,L in D.items():
        for r,t,g in L:
            ts=sorted(F.get((d,r,bots[g][-2:]),[])); i=bisect.bisect_left(ts,t-4500); dt=(t-ts[i])/1000 if i<len(ts) else -99
            H[s]['before' if -5<=dt<=-.0 else 'during' if 0<dt<=4.5 else 'elsewhere']+=1
    print(d,{s:dict(v) for s,v in H.items()})
    if d=='dn':
        for r,t,g in D[118038][:40]:
            e=c.execute("select type,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature in('timeline','cooldown') and payload like '%118038%'",(g,t-300,t+300)).fetchall()
            ln=c.execute("select payload from event where guid=? and t between ? and ? and feature='rotation' and type in('cast') and payload like '%118038%'",(g,t-600,t+300)).fetchall()
            ts=sorted(F.get((d,r,bots[g][-2:]),[])); i=bisect.bisect_left(ts,t-4500)
            h=c.execute("select payload from event where guid=? and t between ? and ? and feature='damage' and type='taken'",(g,t-3000,t+5000)).fetchall()
            dm=collections.Counter()
            for q, in h: q=json.loads(q); dm[(q['source'],q['spell'])]+=q['health_removed']
            print(bots[g][-2:],round((t-ts[i])/1000,1) if i<len(ts) else None,[ (x[0],json.loads(x[1]).get('line'),json.loads(x[1]).get('drivers')) for x in e][:3],dm.most_common(2))
