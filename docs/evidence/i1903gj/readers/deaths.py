import sys; sys.path.insert(0,'.')
from db import *
S=sys.argv[1].split(',')
for s in S:
    q=",".join(map(str,mem(s))); t0=K[s][0]
    for t,g,p in c.execute(f"select t,guid,payload from event where run_id=50 and feature='death' and type='died' and guid in ({q}) and t>? order by t",(HK[s],)).fetchall():
        d=json.loads(p)
        if SP[s] and t>SP[s]: continue
        print(f"\n{s} {(t-t0)/1000:.0f} {names[g][:4]} < {d['killer_name']} maxhp {d['bot_max_hp']/1e3:.0f}k ({d['x']:.0f},{d['y']:.0f})")
        rows=c.execute("select t,payload from event where run_id=50 and guid=? and t between ? and ? and feature='damage' and type='taken' order by t",(g,t-4000,t+50)).fetchall()
        for u,pp in rows[-9:]:
            e=json.loads(pp)
            print(f"   {(u-t)/1000:6.2f} {e['source'][:22]:22} sp{e['spell']} {e['kind']} orig {e['original']/1e3:.0f}k rem {e['health_removed']/1e3:.0f}k abs {e['absorbed']/1e3:.0f}k hp {e['hp']/e['max_hp']*100:.0f}% {'KILL' if e['killed'] else ''}")
