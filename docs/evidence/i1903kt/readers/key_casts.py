"""key.py DB RUN|- SECS PREFIXES : per party from the key start for SECS (or to the first of the pair's deaths' end), pooled casts a minute alive in
combat, damage and healing a second, deaths and the tank's stamina-made health, for the tank and the healer."""
import sqlite3,json,sys,collections as C,statistics as st
db,run,secs=sys.argv[1],sys.argv[2],int(sys.argv[3]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute("select guid,name from bot"))
R=int(run) if run!='-' else c.execute("select max(run_id) from event").fetchone()[0]
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    if json.loads(p)['result']=='running' and g in n: K[n[g][-2:]]=t
W={'Kedrel':[49998,50842,206930,433895,43265,195292,195182,55233,49028,48707,49039,48743,48792],'Braev':[415091,275773,1241413,20473,85673,85222,19750,82326,31884,432459,432472,498,642,633,4987]}
for pre,sp in W.items():
    tot=C.Counter(); act=0; dm=hl=0; deaths=[]; names=C.Counter()
    for s,t0 in K.items():
        if len(sys.argv)>4 and s[0] not in sys.argv[4]: continue
        g=next((k for k,v in n.items() if v==pre+s),None)
        if g is None: continue
        ev=[(t,f,y,json.loads(p)) for t,f,y,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? and feature in('rotation','damage','heal','death') order by t",(R,g,t0,t0+secs*1000))]
        bins=set()
        for t,f,y,d in ev:
            if f=='damage' and y=='done': dm+=d['amount']; bins|={int(t//1000)+k for k in range(-2,3)}
            if f=='heal' and y=='done': hl+=d['amount']; bins|={int(t//1000)} 
            if f=='rotation' and y in('cast_verified','cast_unverified') and not d.get('why','').startswith('SPELL_FAILED'): tot[d.get('spell')]+=1
            if f=='death' and y=='died': deaths.append(round((t-t0)/1000))
        act+=len(bins); names[s]+=1
    print(pre,'parties',len(names),'active s',act,'dps %.1fk hps %.1fk'%(dm/act/1e3,hl/act/1e3),'deaths at',deaths); print('   casts/min',{s:round(tot[s]*60/act,2) for s in sp})
