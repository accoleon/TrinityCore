import sqlite3,json,sys,collections as C
db=sys.argv[1]; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute("select guid,name from bot")); R=int(sys.argv[2]) if len(sys.argv)>2 else c.execute("select max(run_id) from event").fetchone()[0]
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    if json.loads(p)['result']=='running' and g in n: K.setdefault(n[g][-2:],t)
for s,k in sorted(K.items()):
    if s[0]!='k': continue
    ids={g for g,x in n.items() if x.endswith(s)}; q=','.join(map(str,ids)); U={}; dead={}; t0=None; dm=C.Counter(); D=[]; cap=None; tk=C.Counter()
    for t,g,f,y,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and t between ? and ? and feature in('damage','death','pull') order by t",(R,k,k+175000)):
        d=json.loads(p); x=(t-k)/1000
        if f=='pull' and y=='capacity' and cap is None: cap={a:d.get(a) for a in('candidates','chosen','gather_max','reason')}
        if f=='death' and y=='died': D.append((n[g][:-2],round(x)))
        if f=='damage' and y=='taken' and d.get('source_entry',0)>2e5:
            t0=t0 or t; 
            if n[g].startswith('Kedrel') and t-t0<60000: tk[d.get('spell') or 0]+=d['damage']
        if f=='damage' and y=='done' and d.get('target_entry',0)>2e5:
            U.setdefault(d['target_guid'],t); 
            if t0 and t-t0<60000: dm[n[g][:-2]]+=d['amount']
            if d.get('killed'): dead.setdefault(d['target_guid'],t)
    print(s,'first hit',round((t0-k)/1000) if t0 else None,'alive at 10/20/30/40/60',[sum(1 for u,a in U.items() if a<=t0+z*1000 and dead.get(u,9e18)>t0+z*1000) for z in(10,20,30,40,60)] if t0 else '','damage60 M',{a:round(b/1e6) for a,b in dm.items()},'deaths',D,cap); print('   tank took M',[(a,round(b/1e6,1)) for a,b in tk.most_common(5)])
