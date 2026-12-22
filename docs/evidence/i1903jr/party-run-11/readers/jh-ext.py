"""ext.py OUT DB:RUN..: slim pickle of the first LIMIT s of each party (all non-bulky rows, positions of every row)."""
import sqlite3,pickle,json,sys,collections as C
LIMIT=int(__import__('os').environ.get('LIMIT','1100'))
SK={'heal.projection','timeline.entry','heal.learn_cast','facing.melee_side_facing','damage.stagger_cleared','rotation.cast_unverified','facing.cone','perf.window'}
out={}
for spec in sys.argv[2:]:
    db,R=spec.rsplit(':',1); R=int(R); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
    sfx=sorted({x[-2:] for x in n.values() if x.startswith(('Viadok','Kukokarn'))})
    for s in sfx:
        M={g:x for g,x in n.items() if x[-2:]==s}; q=','.join(map(str,M))
        r=c.execute(f"select min(t) from event where run_id=? and guid in ({q}) and feature='pull' and type='chain'",(R,)).fetchone()[0]
        if r is None: continue
        ev=[];pos=C.defaultdict(list)
        for t,g,f,y,x,yy,z,p in c.execute(f"select t,guid,feature,type,x,y,z,payload from event where run_id=? and guid in ({q}) and t<=? order by t,id",(R,r+LIMIT*1000)):
            k=f+'.'+y
            if x is not None: pos[g].append((t,x,yy,z))
            if k in SK: continue
            ev.append((t,g,k,p,x,yy))
        out[R,s]=dict(M=M,T0=r,ev=ev,pos=dict(pos)); print(R,s,len(ev),flush=True)
pickle.dump(out,open(sys.argv[1],'wb'))
