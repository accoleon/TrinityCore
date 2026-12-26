"""woken.py ARCHIVE...: creatures nobody had pulled whose fight a member began while it held a gate or boon errand, with its yards to the puller; and deaths within 6 s after a server stall"""
import sys,os,json,sqlite3
CRIT={'Snake','Timid Treehopper'}
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); c.row_factory=sqlite3.Row; n=0
    keys={r['instance_id']:r for r in c.execute("select * from keystone_run")}
    err={}
    for r in c.execute("select t,guid,payload from event_row where feature='controller' and type='order' and payload like '%\"kind\":\"gate\"%' order by t"):
        p=json.loads(r['payload'])
        if p.get('step')!='use': continue
        o=err.setdefault((r['guid'],p['order_id']),[r['t'],None])
        if p['state'] in('cancelled','expired','landed','fired','missed','failed') and not o[1]: o[1]=r['t']
    sp=dict((r['guid'],(r['spec'],r['name'])) for r in c.execute("select guid,spec,name from keystone_member"))
    U={r['id']:r for r in c.execute("select * from unit")}
    seen={}
    for r in c.execute("select min(t) t,guid,target u,'struck' how,instance_id i from damage_done where target is not null group by instance_id,target"): seen[r['i'],r['u']]=(r['t'],r['guid'],'struck')
    for r in c.execute("select min(t) t,guid,source u,instance_id i from damage_taken where source is not null group by instance_id,source"):
        k=(r['i'],r['u'])
        if k not in seen or r['t']<seen[k][0]: seen[k]=(r['t'],r['guid'],'strikes')
    for (i,u),(t,g,how) in sorted(seen.items(),key=lambda x:x[1][0]):
        k=keys.get(i)
        if not k or g not in sp or sp[g][0]==250 or not U.get(u) or U[u]['name'] in CRIT or U[u]['name'] in {x[1] for x in sp.values()}: continue
        if any(a<=t<=(b or a+60000) for (h,_),(a,b) in err.items() if h==g):
            tank=[x for x,(s,nm) in sp.items() if s==250 and nm[-2:]==sp[g][1][-2:]][0]
            P=[c.execute("select x/100.0 x,y/100.0 y from member_sample where guid=? and t between ? and ? limit 1",(w,t-700,t+700)).fetchone() for w in(g,tank)]
            d=((P[0]['x']-P[1]['x'])**2+(P[0]['y']-P[1]['y'])**2)**.5 if all(P) else -1
            by=[r['guid'] for r in c.execute("select guid from damage_done where instance_id=? and target=? and t between ? and ? limit 40",(i,u,t,t+4000))]
            print(f[:2],sp[g][1][-2:],round((t-k['started_ms'])/1000),sp[g][0],U[u]['name'],how,'tank yd',round(d),'tank strikes it within 4 s',tank in by); n+=1
    st=[]
    for i,k in keys.items():
        T=[t for (t,) in c.execute("select distinct t from member_sample where instance_id=? and t between ? and ? order by t",(i,k['started_ms'],k['started_ms']+620000))]
        st+=[(i,round((x-k['started_ms'])/1000),round((y-x)/1000,1)) for x,y in zip(T,T[1:]) if y-x>=1000]
    print(f,n,'first touches on an errand; gaps of 1 s or more:',st)
