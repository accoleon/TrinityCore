# the snow field of each key beside its own log: seconds from its first blow to the ridge's first, to its last creature's death, and the deaths before that death, within 330 s of the key's start.
# usage: snow.py DB RUN [LIMIT_S]
import sys,sqlite3,pickle,statistics as S,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); lim=float(sys.argv[3]) if len(sys.argv)>3 else 330
R=C.defaultdict(list); tot=0
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st); f=lambda t:(t-st)/1000
    if not x or x['b'][2] is None: print(route,inst,'snow field not begun'); continue
    a=x['b'][2]; sp={s for i in PL['snow field']['pulls'][route] for s in PULLS[route][i]}
    G={}
    for p, in d.execute("select payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged'",(run,inst)):
        j=json.loads(p)
        if j['spawn_id'] in sp: G[j['spawn_id']]=j['guid']
    ends={s:d.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.guid=? and end_hp<=0",(run,inst,g)).fetchone()[0] for s,g in G.items()}
    left=len(sp)-sum(e is not None for e in ends.values()); last=max((f(e) for e in ends.values() if e),default=None)
    z=x['b'][3]; end=min(lim,last if not left and last else lim)
    dead=[(round(f(t)),n) for t,n in d.execute("select t.t,b.name from damage_taken t join bot b on b.guid=t.guid where t.run_id=? and t.instance_id=? and killed=1 order by t.t",(run,inst)) if a<=f(t)<=end+.5]
    lg=log(route,refs)['b']; L=lg[3]-lg[2]
    if z: R[route].append((z-a)/L)
    tot+=len(dead); print(f"{route:13s} {inst:2d} begin {a:4.0f} to the ridge {('%4.0f s'%(z-a)) if z else '   -  '} log {L:4.0f} s  creatures left {left} last dead {('%4.0f'%last) if last else '-'} deaths {dead}")
print('deaths',tot,'| seconds beside the log, median by route', {r:round(S.median(v),2) for r,v in R.items()},'keys',{r:len(v) for r,v in R.items()})
