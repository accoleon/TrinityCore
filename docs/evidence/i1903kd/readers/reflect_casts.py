import sqlite3,json,time,collections as C
c=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/evidence/i1903kd/work/js/kd2.sqlite?mode=ro',uri=True)
out=C.Counter()
for run,db in((7,'kd'),(8,'kd2')):
    c=sqlite3.connect(f'file:/home/accoleon/wowmidnight-runtime/evidence/i1903kd/work/js/{db}.sqlite?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot'))
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and type='kick_left_to_reflect' and payload like '%1246687%' order by t",(run,)).fetchall():
        d=json.loads(p); s=N[g][-2:]; M=[k for k,v in N.items() if v.endswith(s)]; q=','.join(map(str,M)); w=next(k for k in M if N[k].startswith('Tret'))
        r=[]
        for tt,gg,ty,pp in c.execute(f"select t,guid,type,payload from event where run_id=? and guid in ({q}) and t between ? and ? and type in('taken','interrupt_outcome','cast_verified','enemy_cast','died') order by t",(run,t-3000,t+5000)):
            e=json.loads(pp)
            if ty=='taken' and e['spell']==1246687 : r.append((round((tt-t)/1000,1),N[gg][:4],e['outcome'],round(e['damage']/1e3)))
            elif ty=='interrupt_outcome' and e.get('cast')==d['cast_id']: r.append((round((tt-t)/1000,1),N[gg][:4],e['result']))
            elif ty=='cast_verified' and gg==w and int(e['spell'])==23920: r.append((round((tt-t)/1000,1),'PRESS reflect'))
            elif ty=='died': r.append((round((tt-t)/1000,1),N[gg][:4],'DIED'))
        print(s,time.strftime('%H:%M:%S',time.localtime(t/1000)),'end in',d['end_in_ms'],r)
