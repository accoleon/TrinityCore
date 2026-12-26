"""Damage a second of combat of each spec, by route, one stretch of every key: from its FROMth route pull to `until` seconds of clock after it (route
from the entrance: from second 0). usage: damage.py ROUTE FROM_PULL SECONDS DB..."""
import sqlite3,json,sys,collections as C,statistics as S
route,pull,secs=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); tab=C.defaultdict(dict)
for p in sys.argv[4:]:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]; nm=p.split('/')[-1].split('.')[0]; per=C.defaultdict(list); hp=[]
    for k,i,st,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall():
        if not rt.endswith(route): continue
        a=st
        if pull:
            a=next((t for t,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='route_pull' order by t",(rn,i)) if json.loads(pl)['route_pull']>=pull),None)
            if a is None: continue
        b=a+secs*1000; M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)))
        end=d.execute('select max(t) from member_sample where run_id=? and instance_id=?',(rn,i)).fetchone()[0]
        if end<b-3000: print(nm,k,'shorter than the stretch, left out'); continue
        sec=len({t//1000 for t,f in d.execute('select t,flags from member_sample where run_id=? and instance_id=? and t between ? and ?',(rn,i,a,b)) if f&4})
        for g,x in d.execute('select guid,sum(amount) from damage_done where run_id=? and instance_id=? and t between ? and ? group by guid',(rn,i,a,b)):
            if g in M: per[M[g]].append((x/1e6,x/1e3/max(1,sec)))
        hp.append(sec)
    for g,v in per.items(): tab[g][nm]=(S.mean(x[0] for x in v),S.mean(x[1] for x in v),S.median(x[1] for x in v),len(v))
    tab['combat seconds'][nm]=(S.mean(hp) if hp else 0,)
for g,r in tab.items(): print(g,'; '.join(f'{n}: '+(' '.join(f'{x:.0f}' for x in v)) for n,v in r.items()))
print('columns: damage M mean, thousand a combat second mean, median, keys')
