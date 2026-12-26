"""Hearty Bellow's blows that carried a member far: the member's places every half second after the blow, its height, and its owner of movement. throw.py ARCHIVE RUN YD"""
import sqlite3,sys,math
c=sqlite3.connect(sys.argv[1]); run=int(sys.argv[2]); far=float(sys.argv[3]); n=0; allb=0
nm=dict(c.execute('select guid,name from bot')); seen={}
for t,g,i,x,y,z in c.execute('select t,guid,instance_id,x/100.0,y/100.0,z/100.0 from damage_taken where run_id=? and spell=1235125 order by t',(run,)):
    if t-seen.get(g,-9e9)<3000: continue
    seen[g]=t; p=c.execute('select t,x/100.0,y/100.0,z/100.0,flags from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,t-600,t+4000)).fetchall()
    if len(p)<4: continue
    o=min(p,key=lambda q:abs(q[0]-t)); d=[(math.hypot(q[1]-o[1],q[2]-o[2]),q) for q in p if t<=q[0]<=t+3000]
    if not d: continue
    allb+=1; m=max(d)[0]
    if m<=far: continue
    n+=1; t0=c.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(run,i)).fetchone()[0]
    own=[(round((q[0]-t)/1000,1),q[1],(q[2] or '')[:22]) for q in c.execute("select t,feature||'.'||type,coalesce(json_extract(payload,'$.caller'),json_extract(payload,'$.owner')) from event_row where run_id=? and guid=? and t between ? and ? and ((feature='owner' and type='claim') or type in ('leg','jump','move_ability')) order by t",(run,g,t,t+3000))][:5]
    print(f"{nm[g]} {(t-t0)/1e3:.1f}s from ({o[1]:.0f},{o[2]:.0f},{o[3]:.0f}) {m:.1f} yd:",' '.join(f"{(q[0]-t)/1000:.1f}:{a:.0f}/z{q[3]-o[3]:+.0f}" for a,q in d[::max(1,len(d)//8)]),own)
print(n,'of',allb)
