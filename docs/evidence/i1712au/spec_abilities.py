import sqlite3,sys,collections
f,spec=sys.argv[1],int(sys.argv[2]); sides=[(s.split('=')[0],[int(x) for x in s.split('=')[1].split(',')]) for s in sys.argv[3:]]
db=sqlite3.connect(f'file:{f}?immutable=1',uri=True)
res={}
for name,encs in sides:
    agg=collections.defaultdict(lambda:[0,0,0,0]); ptime=0; npl=0
    for e in encs:
        dur=db.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?',(e,)).fetchone()[0]
        for (g,) in db.execute('select guid from encounter_player where encounter=? and spec=?',(e,spec)):
            npl+=1; ptime+=dur
            for sp,kind,amt,hits,crits in db.execute("select spell,kind,amount,hits,crits from encounter_spell where encounter=? and guid=? and kind in ('damage','cast')",(e,g)):
                a=agg[(sp,kind)]; a[0]+=amt; a[1]+=hits; a[2]+=crits
    res[name]=(agg,ptime,npl)
keys=set()
for agg,_,_ in res.values(): keys|=set(agg)
rows=[]
for k in keys:
    if k[1]!='damage': continue
    rows.append(k)
print(f"spec {spec}; per player: k/s, hits/min, per hit, crit%, casts/min")
hdr='spell     '+''.join(f'| {n:^40}' for n,_ in sides); print(hdr)
tot={n:0 for n,_ in sides}
for k in sorted(rows,key=lambda k:-max(res[n][0][k][0]/max(res[n][1],1) for n,_ in sides)):
    line=f'{k[0]:>8}  '
    for n,_ in sides:
        agg,pt,np_=res[n]; a=agg.get(k,[0,0,0,0]); c=agg.get((k[0],'cast'),[0,0,0,0])
        tot[n]+=a[0]/max(pt,1)
        line+=f'| {a[0]/max(pt,1)/1000:6.1f} {a[1]*60/max(pt,1):6.1f} {a[0]/max(a[1],1)/1000:7.1f}k {100*a[2]/max(a[1],1):5.1f} {c[1]*60/max(pt,1):5.1f} '
    if any(res[n][0].get(k,[0])[0]/max(res[n][1],1)>500 for n,_ in sides): print(line)
print('total k/s', {n:round(v/1000,1) for n,v in tot.items()}, 'players', {n:res[n][2] for n,_ in sides})
