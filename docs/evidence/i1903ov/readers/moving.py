# the choices of the value rule split by whether the member and its attackers were moving: predicted against arrived
import sqlite3,json,sys,collections as C,statistics as S
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); rn=int(sys.argv[2])
print([r[1] for r in d.execute('pragma table_info(member_sample)')])
now=d.execute('select max(t) from damage_taken where run_id=?',(rn,)).fetchone()[0]
A=C.defaultdict(list)
for g,t,p in d.execute("select guid,t,payload from event_row where run_id=? and type='defensive_worth' and t<?",(rn,now-9000)):
    p=json.loads(p); s=d.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,t-1500,t+1500)).fetchall()
    if len(s)<2: k='no samples'
    else:
        v=((s[-1][1]-s[0][1])**2+(s[-1][2]-s[0][2])**2)**.5/((s[-1][0]-s[0][0])/1000 or 1); k='moving' if v>3 else 'standing'
    a=d.execute('select coalesce(sum(health_removed+absorbed),0),max(max_hp) from damage_taken where run_id=? and guid=? and t>=? and t<?',(rn,g,t,t+8000)).fetchone()
    A['tank' if p['tank'] else 'other','deadly' if p['deadly'] else 'worth',k].append((p['ahead_pct'],100*a[0]/(a[1] or 1)))
for k,v in sorted(A.items()): print(k,len(v),'predicted %.0f arrived %.0f (medians)'%tuple(S.median(x[i] for x in v) for i in(0,1)),'under a quarter of it: %.0f%%'%(100*sum(x[1]<x[0]*.25 for x in v)/len(v)))
