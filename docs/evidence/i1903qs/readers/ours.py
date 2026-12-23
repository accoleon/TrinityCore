# pickle our boss pulls: every boss taken row and enemy_cast_begin
import refs_lib as R, sys, sqlite3, json, pickle
from collections import defaultdict
mc,wc=R.mc,R.wc
D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
import sys
for db,run in (('qf',2),('po',2),('no',3)):
    import shutil,os
    con=sqlite3.connect('file:%s%s.sqlite?mode=ro&immutable=1'%(D,db),uri=True)
    enc=con.execute("select id,instance_id,encounter_id,opened_ms,ended_ms,result from encounter where run_id=? and map=2825 and encounter_id in (3207,3208,3209) order by opened_ms",(run,)).fetchall()
    out=[]
    for i,inst,e,a,b,res in enc:
        pl={g:(s,r) for g,s,r in con.execute("select guid,spec,role from encounter_player where encounter=?",(i,))}
        t=[(x,g,ty,json.loads(p)) for x,g,ty,p in con.execute("select t,guid,type,payload from event where run_id=? and feature='damage' and type='taken' and guid in (%s) and t between ? and ?"%','.join(map(str,pl)),(run,a,b))]
        c=[(x,json.loads(p)) for x,p in con.execute("select t,payload from event where run_id=? and subsystem='Combat' and feature='timeline' and type='enemy_cast_begin' and t between ? and ?",(run,a,b))]
        out.append(dict(inst=inst,enc=e,a=a,b=b,res=res,pl=pl,taken=t,casts=[x for x in c if x[1].get('instance_id')==inst]))
        print(db,inst,e,round((b-a)/1000,1),res,len(t),len(out[-1]['casts']),set(pl.values()) if i==enc[0][0] else '')
    pickle.dump(out,open(db+'.pkl','wb'))
