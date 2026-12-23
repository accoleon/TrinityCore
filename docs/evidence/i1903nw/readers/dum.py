# casts a minute, damage a second and critical share of a dummies window: dum.py <db> <t0 ms> [seconds]
import sqlite3,sys,json,collections as C
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); N=dict(db.execute("select 1,1")); 
import pickle; NN=pickle.load(open('/tmp/nw/no.pkl','rb'))['names']; nm=lambda i:NN.get(i) or str(i)
run=db.execute('select max(run_id) from event').fetchone()[0] if len(sys.argv)<3 else int(sys.argv[2])
for g,n in db.execute("select guid,name from bot where name in('Gelvein','Gouglor','Tethou')").fetchall():
    st=[t for t, in db.execute("select t from event where run_id=? and guid=? and type='dummies' order by t",(run,g))]
    for t0 in st:
        d=C.defaultdict(lambda:[0,0,0]);T=C.Counter();last=t0
        for t,ty,p in db.execute("select t,feature||'.'||type,payload from event where run_id=? and guid=? and t between ? and ?+240000 and subsystem='Combat' and feature='damage' and type='done'",(run,g,t0,t0)):
            j=json.loads(p); a=d[j.get('spell_id') or j.get('spell')]; a[0]+=1;a[1]+=j.get('amount') or 0;a[2]+=bool(j.get('crit')); last=max(last,t)
        dur=(last-t0)/1000
        if dur<20: continue
        c=C.Counter(s for s, in db.execute("select json_extract(payload,'$.spell') from event where run_id=? and guid=? and t between ? and ? and type='cast_verified'",(run,g,t0,last)))
        tot=sum(a[1] for a in d.values())
        print('==',n,'%.0f s'%dur,'k/s %.0f'%(tot/dur/1000)); print('  casts/min',{nm(k):round(v*60/dur,1) for k,v in c.most_common(12)})
        for k,a in sorted(d.items(),key=lambda x:-x[1][1])[:14]: print(f'   {nm(k)[:34]:34} {k:8} k/s {a[1]/dur/1000:7.1f} hits/min {a[0]*60/dur:7.1f} hit {a[1]/a[0]/1000:7.1f}k crit {100*a[2]/a[0]:.0f}')
