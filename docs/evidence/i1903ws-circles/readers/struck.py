"""struck.py FILE SPELL[,SPELL]: every hit of a point strike beside the announced centre nearest to it, from the bots' own rows."""
import sqlite3,sys,json,math,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); c.execute('pragma temp_store=memory')
nm=dict(c.execute('select guid,name from bot')); st={i:(s,r) for i,s,r in c.execute('select instance_id,started_ms,run_id from keystone_run')}
for sp in sys.argv[2].split(','):
    H=[(t,g,x,y,json.loads(p)) for t,g,x,y,p in c.execute("select t,guid,x,y,payload from event_row where feature='avoid' and type='hazard' and json_extract(payload,'$.spell_id')=? and json_extract(payload,'$.hazard_x') is not null",(int(sp),))]
    inst={g:i for g,i in c.execute('select distinct guid,instance_id from damage_taken')}
    for t,g,i,x,y,d,o,m in c.execute('select t,guid,instance_id,x/100.0,y/100.0,damage,overkill,max_hp from damage_taken where spell=? order by t',(int(sp),)):
        near=[(math.hypot(h[4]['hazard_x']-x,h[4]['hazard_y']-y),h) for h in H if t-4000<h[0]<t+600 and inst.get(h[1])==i]
        n=min(near,key=lambda v:v[0]) if near else None
        own=[h for h in H if h[1]==g and t-4000<h[0]<=t]
        s=st.get(i,(0,0))[0]
        print(sp,nm.get(g),round((t-s)/1000,1),f'hit {100*d/m:.0f}% of max',f'{n[0]:.2f} yd from flagged centre, radius {n[1][4]["radius"]}' if n else 'never flagged', 'own rows',[(round((h[0]-t)/1000,2),h[4]['what'],h[4].get('chosen'),h[4].get('own_why'),h[4].get('late')) for h in own])
