"""rows.py DB: what the changed rules did: held orders by reason, lateness of the fired ones, orders another defensive left open and what became of them, the health returns"""
import sqlite3,sys,json,collections
for a in sys.argv[1:]:
    c=sqlite3.connect(f'file:{a}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; print('==',a)
    T0=dict(c.execute('select instance_id,started_ms from keystone_run where run_id=?',(R,)))
    held=collections.Counter(); late=[]; opened=[]; ret=collections.Counter(); fired={}; W=[]
    st={}
    for t,i,p in c.execute("select t,instance_id,payload from event_row where run_id=? and type='order' and payload like '%\"kind\":\"defensive\"%' order by t",(R,)):
        p=json.loads(p); st.setdefault((i,p['order_id']),[]).append((t,p['state'],p['reason'],p['spell']))
    for t,i,p in c.execute("select t,instance_id,payload from event_row where run_id=? and type='defensive_order' order by t",(R,)):
        p=json.loads(p); w=p.get('what')
        if w=='held': held[p['why'],p.get('result')]+=1
        elif w=='stays_open': opened.append((t,i,p))
        elif w is None: late.append((p.get('late_ms',0),p['land_in_ms'],p['spell']))
    print('held',held.most_common()); n=len(late)
    if n: print('fired',n,'late over 120 ms',sum(x[0]>120 for x in late),'over 500',sum(x[0]>500 for x in late),'under 300 ms before the hit',sum(x[1]<300 for x in late))
    print('left open by another defensive',len(opened))
    for t,i,p in opened:
        e=st.get((i,p['order_id']),[]); print(f"  i{i} {(t-T0.get(i,t))/1e3:.1f} ordered {p['spell']} cast {p['cast']} worth {p['worth_pct']:.0f} share {p['share']:.2f} projected {p['projected_pct']:.0f} hp {p['hp_pct']:.0f} ->",e[-1][1:] if e else None,f'{(e[-1][0]-t)/1e3:.2f}' if e else '')
    for t,i,p in c.execute("select t,instance_id,payload from event_row where run_id=? and type='health_return' order by t",(R,)):
        p=json.loads(p); ret[p['what'],p.get('why')]+=1
    print('health returns',ret.most_common())
