import pickle,sqlite3,collections as C
W=150
R=pickle.load(open('refs.pkl','rb'))
print('LOGS: M damage to each entry in the first 150 s of the boss')
for r in R:
    if r['run'] not in(26968381,24953478,23351536,24460440,23320902): continue
    bu=[u for u in r['U'].values() if u['entry']==241812]; b=[x for x in r['bosses'] if x[0]==241812][0]
    T=min(t for u in bu for t,*_ in u['ev'] if b[1]-5<=t)
    g=C.defaultdict(lambda:[0,0,0,[]])
    for k,u in r['U'].items():
        ev=[e for e in u['ev'] if T<=e[0]<=T+W]
        if not ev: continue
        x=g[(u['name'],u['entry'])]; x[0]+=1; x[1]+=sum(e[1] for e in ev); f=u['ev'][0][0]-T; x[3].append(round(f)); x[2]+= f<0
    print(f"\n{r['run']} +{r['lv']} boss first blow {T:.0f}, killed {b[2]-T:.0f} s later; others {sum(v[1] for k,v in g.items() if k[1]!=241812)/W/1e3:.0f} k/s")
    for k,v in sorted(g.items(),key=lambda kv:-kv[1][1]): 
        if v[1]>1e6: print(f"   {k[0][:26]:26s}{k[1]} n{v[0]} alive-before {v[2]} {v[1]/1e6:.0f}M first {sorted(v[3])[:12]}")
for s in('mb','nd'):
    d=sqlite3.connect(s+'.db'); 
    for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=3 order by route,instance_id").fetchall():
        if route.endswith('27677950'): continue
        T=d.execute("select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry=241812",(inst,)).fetchone()[0]
        if not T: continue
        rows=d.execute("select u.name,u.entry,count(distinct d.target),sum(d.amount) from damage_done d join unit u on u.id=d.target where d.instance_id=? and d.t between ? and ? group by 2 order by 4 desc",(inst,T,T+W*1000)).fetchall()
        print(s,route,inst,f"boss {(T-st)/1000:.0f}, others {sum(x[3] for x in rows if x[1]!=241812)/W/1e3:.0f} k/s |",', '.join(f"{n[:14]}x{c} {a/1e6:.0f}M" for n,e,c,a in rows if a>1e6))
