import sqlite3,json,pickle,sys
D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
for db in ('qz','qr','qf'):
    con=sqlite3.connect('file:%s%s.sqlite?mode=ro&immutable=1'%(D,db),uri=True); out=[]
    enc=con.execute("select id,instance_id,encounter_id,opened_ms,ended_ms,result from encounter where run_id=2 and map=2825 and encounter_id in (3207,3208,3209) order by opened_ms").fetchall()
    for i,inst,e,a,b,res in enc:
        pl={g:(s,r) for g,s,r in con.execute("select guid,spec,role from encounter_player where encounter=?",(i,))}
        t=[(x,g,json.loads(p),X,Y) for x,g,p,X,Y in con.execute("select t,guid,payload,x,y from event where run_id=2 and feature='damage' and type='taken' and guid in (%s) and t between ? and ?"%','.join(map(str,pl)),(a,b))]
        c=[(x,json.loads(p)) for x,p in con.execute("select t,payload from event where run_id=2 and subsystem='Combat' and feature='timeline' and type='enemy_cast_begin' and t between ? and ?",(a,b))]
        out.append(dict(inst=inst,enc=e,a=a,b=b,res=res,pl=pl,taken=t,casts=[x for x in c if x[1].get('instance_id')==inst]))
        print(db,i,inst,e,round((b-a)/1000,1),res,len(t),len(out[-1]['casts']))
    pickle.dump(out,open('/tmp/rj/%s.pkl'%db,'wb'))
