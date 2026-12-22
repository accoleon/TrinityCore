"""wb2.py DB SFX,..: ordinary map: pulls (pull.commit/decide rows) and forces by second, deaths."""
import sqlite3,json,sys,collections
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
run=c.execute('select max(run_id) from run').fetchone()[0]
for s in sys.argv[2].split(','):
    B={g:n for g,n in c.execute("select guid,name from bot where name like ?",('%'+s,))}
    q=','.join(map(str,B)); T0=c.execute(f"select min(t) from event where run_id=? and guid in ({q}) and feature='run' and type='keystone'",(run,)).fetchone()[0]
    F=[];D=[];R=[]
    for t,f,k,p,g in c.execute(f"select t,feature,type,payload,guid from event where run_id=? and guid in ({q}) and ((feature='run' and type like 'keystone%') or (feature='death' and type='died') or (feature='chain' or type='chain')) order by t",(run,)):
        d=json.loads(p); x=round((t-T0)/1000)
        if k=='died': D.append((x,B[g][:-2]))
        elif k=='keystone_forces': F.append((x,d.get('forces') or d.get('pct') or d.get('count') or p[:140]))
        elif d.get('result') in('collapse_begin','legs','stand_plan'): R.append((x,d['result'][:5],d.get('fighting') or d.get('legs')))
    print(s,'t0',T0,'deaths',D[:14]); print('  forces',F[::max(1,len(F)//12)][:14]); print('  gathers',R[:12])
