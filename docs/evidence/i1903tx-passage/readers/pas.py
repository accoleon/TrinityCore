"""pas.py ARCHIVE...: every Shroud passage: party, second, result, step, time, awake; per woken one, the member first uncovered, how long after the cast and by what."""
import sqlite3,json,sys,collections as C
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); tot=C.Counter()
    for rn,k,i,s in c.execute('select run_id,id,instance_id,started_ms from keystone_run order by id').fetchall():
        g=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)).fetchall()); q=','.join(map(str,g)); tag=next(iter(g.values()))[-3:]; cast=None
        for t,y,p in c.execute(f"select t,type,payload from event_row where run_id=? and guid in ({q}) and feature='passage' and type in('cast','result','means') and t>=? order by t,id",(rn,s)).fetchall():
            d=json.loads(p)
            if y=='means': means=d
            if y=='cast' and d['result']==0: cast=t
            if y!='result' or d.get('means')=='walk': continue
            tot[d['before_pull'],d['result']]+=1
            if d['result']=='passed': continue
            print(f.split('/')[-2],tag,round((t-s)/1000,1),{a:d.get(a) for a in('passage','before_pull','result','step','ms','awake','pull')},means['offers'])
            if d['result']=='woken' and cast:
                for t2,x,sp,wh in c.execute(f"select t,guid,spell,what from member_aura where run_id=? and guid in ({q}) and ((spell=115834 and what=2) or (spell=1292299 and what=0)) and t between ? and ? order by t limit 4",(rn,cast,t+20)): print('    ',round((t2-cast)/1000,2),g[x][:4],sp,wh)
    print(f,dict(tot))
