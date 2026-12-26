"""Every member that stayed near a caster the puller left behind, and what the caster's grave cast became. usage: stayers.py ARCHIVE"""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
d=opendb(sys.argv[1]); rn,=d.execute('select max(run_id) from keystone_run').fetchone()
sp=dict(d.execute('select guid,spec from keystone_member'))
S={i:(st,r) for i,st,r in d.execute('select instance_id,started_ms,route from keystone_run where run_id=?',(rn,))}
ev=[(t,i,g,ty,json.loads(pl)) for t,i,g,ty,pl in d.execute("select t,instance_id,guid,type,payload from event_row where run_id=? and type in('enemy_cast_begin','enemy_cast','interrupt_outcome','chain') order by t",(rn,))]
for t,i,g,ty,j in ev:
    if ty!='chain' or j.get('result')!='member_to_caster': continue
    st,r=S[i]; out='no grave cast in 12 s'
    b=next((x for x in ev if x[3]=='enemy_cast_begin' and x[4]['spell']==1297778 and x[4]['caster_guid']==j['caster_guid'] and t-4000<=x[0]<=t+12000),None)
    if b:
        c=b[4]['cast_id']; k=next((x for x in ev if x[3]=='interrupt_outcome' and x[4].get('cast')==c and x[4].get('result')=='interrupted'),None); e=any(x[3]=='enemy_cast' and x[4]['cast_id']==c for x in ev)
        out=f"begun {(b[0]-t)/1000:+.1f} s, "+(f"interrupted by {sp.get(k[2],'pet')}" if k else 'COMPLETED' if e else 'ended otherwise')
    print(f"{r} {i} {(t-st)/1000:.1f} s spec {sp.get(g)} due {j['due_ms']} ms, {j['creature_yd']:.0f} yd off, walks {j['walk_yd']:.0f}, puller {j['puller_yd']:.0f}, healer {j['healer_yd']:.0f}: {out}")
