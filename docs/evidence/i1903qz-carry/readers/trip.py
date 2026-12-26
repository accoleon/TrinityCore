"""Every Stormbound Mystic of our archives in the corridor gathers: tank distance 0..30 s after it engages, who pulls it in, interrupts.
usage: trip.py SET|ARCHIVE ..."""
import sys; from tr import *
n=C.Counter(); rows=[]
for s in sys.argv[1:] or('pu','pg','qp','qm','qf','qa'):
    d=db(s); rn,=d.execute('select max(run_id) from keystone_run').fetchone()
    U={u:(e,lo) for u,e,lo in d.execute('select id,entry,low from unit')}
    for k,I,st,route in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall():
        tk,=d.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
        T=[(t,x/100,y/100) for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t>=? order by t',(rn,tk,st))]
        cs=C.defaultdict(list)
        for t,u,x,y,hp in d.execute('select t,unit,x,y,hp from creature_sample where run_id=? and instance_id=? and t>=? order by t',(rn,I,st)):
            if U[u][0]==245139 and hp>0: cs[u].append((t,x/100,y/100))
        eng={}
        for t,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='engaged' and t>=? order by t",(rn,I,st)):
            j=json.loads(pl)
            if j['entry']==245139: eng.setdefault((j['spawn_id'],j['guid'][-10:]),(t,j['x'],j['y']))
        for (sp,gu),(t,x,y) in eng.items():
            u=next((u for u in cs if U[u][1]==int(gu.split('-')[-1],16)),None)
            if u is None: continue
            def at(v,tt):
                i=bisect.bisect_right(v,(tt+600,))-1; return v[i] if i>=0 and abs(v[i][0]-tt)<2500 else None
            ser=[]
            for o in range(0,32,3):
                a=at(cs[u],t+o*1000); b=at(T,t+o*1000); ser.append(round(math.hypot(a[1]-b[1],a[2]-b[2])) if a and b else None)
            rows.append((route,sp,s,I,round((t-st)/1000),ser))
rows.sort()
for r in rows: print(*r)
