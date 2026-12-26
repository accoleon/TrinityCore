"""ev.py DB KEYSTONE T0 T1 SPEC [skip,...]: every event row of one member. usage: python3 ev.py a.sqlite 1 45 57 Arcan posture,aura"""
import sqlite3,sys,json
p,k,a,b,w=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),sys.argv[5]; skip=(sys.argv[6] if len(sys.argv)>6 else '').split(',')
SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl',104:'Guard',71:'Arms',263:'Enhan'}
d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
i,st,rn=d.execute('select instance_id,started_ms,run_id from keystone_run where id=?',(k,)).fetchone()
g=[g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)) if SP.get(s)==w][0]
DROP={'site','order_id','party','bot','attempt','replaces','instance_id','spell_name','driver_spell'}
for t,f,ty,x,y,pl in d.execute("select t,feature,type,x,y,payload from event_row where run_id=? and guid=? and t between ? and ? order by t",(rn,g,st+a*1000,st+b*1000)):
    if ty in skip or f in skip: continue
    j=json.loads(pl); print(f"{(t-st)/1000:.1f} {f}.{ty} ({x:.0f},{y:.0f})" if x else f"{(t-st)/1000:.1f} {f}.{ty}",json.dumps({q:(round(v,2) if isinstance(v,float) else v) for q,v in j.items() if q not in DROP and v not in('',0,False,None)})[:330])
