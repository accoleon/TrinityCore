# the gathers and fights after The Hoardmonger's death: chain begin/stand/end, creatures fought, seconds, damage/s, by route pulls; the logs' first blows beside. usage: gathers.py DB RUN
import sys,json,sqlite3,pickle
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x: continue
    b=x['b']; print(f"\n## {route} {inst} boss dead {b[0]:.0f} valley {b[1]} snow {b[2]} ridge {b[3]} end {b[4]} dead {[round(t) for t in x['dead']]}")
    inv={s:i for i,sp in PULLS[route].items() for s in sp}
    for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and t>=? and feature='pull' and (type='pull' or (type='chain')) order by t",(run,inst,st+b[0]*1000)):
        j=json.loads(p); s=(t-st)/1000
        if ty=='pull':
            print(f"  {s:.0f} {j['result']} n{j.get('pull_n')} {j.get('picker','')} {j.get('name','')} rp {sorted({inv.get(int(q),'-') for q in (j.get('pack_spawns') or '').split(',') if q},key=str)} kills {j.get('kills')} mana {round(j.get('healer_mana_min') or 0)}")
        elif j['result'] in('begin','stand','gathered','collapsed','stop','timeout','way_pull','joined','skip','shelter','refused','cut'):
            print(f"      {s:.1f} {j['result']} "+' '.join(f"{k}={round(v,2) if isinstance(v,float) else v}" for k,v in j.items() if k in('why','spawns','living','pack','added','name','spawn_id','fighting','near','seconds','dropped','skipped','alive','chance','kind') )+(f" rp{inv.get(j.get('spawn_id'))}" if j.get('spawn_id') else ''))
