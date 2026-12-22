# every +24 pull of The Hoardmonger that reached bellow 6 with four members alive: raid cooldown at it, deaths within 9 s
import sqlite3,sys,json,collections as C
SV={97462:'Rally',98008:'SLT',108280:'HTT'}
tot=C.Counter()
for a in sys.argv[1:]:
    db,runs=a.split(':'); c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); names=dict(c.execute('select guid,name from bot'))
    lv={}
    for r in runs.split(','):
        for p, in c.execute("select payload from event where run_id=? and feature='run' and type='keystone'",(r,)):
            d=json.loads(p); lv[(r,d['instance_id'])]=d.get('level')
        for i,inst,o,z,res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and name like '%Hoard%' order by opened_ms",(r,)):
            if lv.get((r,inst)) not in (24,): continue
            gs=[g for g, in c.execute("select guid from encounter_player where encounter=?",(i,))]; q=','.join(map(str,gs))
            ev=[((t-o)/1000,g,f,y,json.loads(p)) for t,g,f,y,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and ((feature='damage' and type='taken' and payload like '%\"kind\":\"spell\"%' and (payload like '%1235125%' or payload like '%1234681%')) or type='died' or (feature='cooldown' and type='cast') or (type='cast_unverified' and payload like '%98008%'))",(r,o-15000,z+2000))]
            b=[]
            for t,g,f,y,d in sorted(ev,key=lambda e:e[0]):
                if y=='taken' and (not b or t-b[-1]>15): b.append(t)
            n6=[x for x in b if 200<=x<=222]
            raid=[(t,SV[d['spell']]) for t,g,f,y,d in ev if y in('cast','cast_unverified') and d.get('spell') in SV]
            died=[t for t,g,f,y,d in ev if y=='died']
            if not n6: continue
            x=n6[0]
            if sum(t<x-1 for t in died)>1: continue
            cov='/'.join(n for t,n in raid if x-9<=t<=x+3)
            dd=sum(x-1<=t<=x+9 for t in died)
            tot[(bool(cov),'n')]+=1; tot[(bool(cov),'with death')]+=dd>0; tot[(bool(cov),'3+ dead')]+=dd>=3; tot[(bool(cov),'kill')]+=res=='kill'
            print(a.split('/')[-1][:14],r,i,names[gs[0]][-2:],res,round((z-o)/1000),'| bellow 6 at',round(x,1),'cover',cov or '-','dead in 9 s',dd,'| Rally at',[round(t) for t,n in raid if n=='Rally'])
print(dict(tot))
