"""dl.py FILE.sqlite [INSTANCE...]: each death: second, member, killer, hits and health of its last 6 s, distance to healer and tank, what the last forecasts expected, which own defensive was held and why, and the externals' refusals."""
import sqlite3,sys,json,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); want={int(x) for x in sys.argv[2:]}
s0=dict(c.execute('select instance_id,started_ms from keystone_run')); mem={}
for i,g,sp,r in c.execute('select r.instance_id,m.guid,m.spec,m.role from keystone_member m join keystone_run r on r.id=m.keystone_run'): mem[g]=(i,sp,r)
nm={250:'Blood',65:'Holy',71:'Arms',262:'Elemental',261:'Subtlety'}
def at(g,t): return c.execute('select x,y,hp,max_hp from member_sample where guid=? and t<=? order by t desc limit 1',(g,t)).fetchone()
for t,g,i,sp,ent in c.execute('select d.t,d.guid,d.instance_id,d.spell,u.entry from damage_taken d left join unit u on u.id=d.source where killed=1 order by d.instance_id,d.t').fetchall():
    if i not in s0 or t<s0[i] or (want and i not in want): continue
    p=at(g,t); D={}
    for o,(j,_,r) in mem.items():
        if j==i and r in('healer','tank') and o!=g:
            q=at(o,t); D[r]=(round(((p[0]-q[0])**2+(p[1]-q[1])**2)**.5),round(100*q[2]/q[3]))
    hits=[f"{(x-t)/1000:.1f}:{s}:{round(z or 0)}>{round(h or 0)}" for x,s,z,h in c.execute('select t,spell,100.0*(health_removed+absorbed+blocked)/max_hp,100.0*hp/max_hp from damage_taken where guid=? and t between ? and ? order by t',(g,t-6000,t)) if (z or 0)>4]
    fc=[f"{(x-t)/1000:.0f}s {j['ahead_3s_pct']:.0f}/{j['ahead_pct']:.0f}" for x,j in ((x,json.loads(y)) for x,y in c.execute("select t,payload from event_row where type='defensive_forecast' and guid=? and t between ? and ? order by t",(g,t-9000,t)))]
    hold=[f"{(x-t)/1000:.1f} {j['held'].replace(' ','+')} {j['why']}" for x,j in ((x,json.loads(y)) for x,y in c.execute("select t,payload from event_row where type='defensive_hold' and guid=? and t between ? and ? order by t",(g,t-9000,t))) if j['held']]
    dh=[json.loads(y) for y, in c.execute("select payload from event_row where type='defensive_hit' and guid=? and t between ? and ? order by t desc limit 1",(g,t-3000,t+1500))]
    ex=[f"{(x-t)/1000:.1f} {j['why']}" for x,j in ((x,json.loads(y)) for x,y in c.execute("select t,payload from event_row where type='external_wait' and instance_id=? and t between ? and ? order by t",(i,t-6000,t)))]
    rd=dh[0]['ready'] if dh else {}
    print(f"{i} {round((t-s0[i])/1000)} {nm.get(mem[g][1])} by {sp}/{ent} | {' '.join(hits)[-300:]} | {D} | expected {fc[-3:]} | held {hold[-3:]} | own ready {[o[0] for o in rd.get('own',[]) if o[1]==0]} ext {[o[1] for o in rd.get('externals',[]) if o[2]==0]} | ext waits {ex[-4:]}")
