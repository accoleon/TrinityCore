import sqlite3,json,sys,collections
F=sys.argv[1]
db=sqlite3.connect(f"file:{F}?mode=ro",uri=True)
encs={r[0]:(r[1],r[2]) for r in db.execute("select id,start_ms,end_ms from encounter")} if 0 else None
cols=[r[1] for r in db.execute("pragma table_info(encounter)")]
rows=[dict(zip(cols,r)) for r in db.execute("select * from encounter")]
ranged=db.execute("select encounter,guid,name,spec from encounter_player where role='dps' and class in (8,9,5,7,11,13) and spec not in (263,103,577,581)").fetchall()
cat=collections.Counter(); n=collections.Counter(); sub=collections.defaultdict(collections.Counter)
for r in rows:
    eid=r[cols[0]]; ks=[k for k in r if isinstance(r[k],int) and r[k]>10**12]; a,b=r[ks[0]],r[ks[1]]
    for enc,g,nm,spec in ranged:
        if enc!=eid: continue
        for (p,) in db.execute("select payload from event where guid=? and type='idle_gap' and t between ? and ?",(g,a,b)):
            p=json.loads(p); s=p['gap_ms']/1000
            ev=db.execute("select type,payload from event where guid=? and t between ? and ? and type in ('stand_walk','soak','arena_walk_in','walk_out','hazard_escape') order by t",(g,p['from_t']-1500,p['to_t'])).fetchall()
            k=None
            for ty,pl in ev:
                pl=json.loads(pl); k=('walk:'+pl['trigger']+(':echo' if 'Echo' in pl.get('target','') else '')) if ty=='stand_walk' else ty; break
            if not k:
                gates=collections.Counter(); tg=collections.Counter(); mv=0
                for (pl,) in db.execute("select payload from event where guid=? and t between ? and ? and type='cast'",(g,p['from_t'],p['to_t'])):
                    pl=json.loads(pl)
                    if pl.get('what')!='not_cast': continue
                    if pl.get('gate')=='out_of_range' and (pl.get('max_range') or 0)<=8: continue
                    gates[pl.get('gate')]+=1; tg[pl.get('target')]+=1; mv+=bool(pl.get('moving'))
                k='still:'+(gates.most_common(1)[0][0] if gates else 'none')
                if gates: sub[k][(tg.most_common(1)[0][0], 'moving' if mv else 'still')]+=s
            cat[k]+=s; n[k]+=1
tot=sum(cat.values())
for k,v in cat.most_common(): print(f"{k:35s} {v:7.1f}s {100*v/tot:4.1f}% n={n[k]}")
for k,c in sub.items(): print(k, [(a,round(b)) for a,b in c.most_common(6)])
