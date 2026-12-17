import sqlite3, sys, json
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
eid = int(sys.argv[2])
o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
guids = [g for g, in con.execute("select guid from encounter_player where encounter=?", (eid,))]
for g in guids:
    r = con.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by t desc limit 1", (g, o+166000, o+168400)).fetchone()
    if not r or r[0] < 680: continue
    p0 = con.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by t desc limit 1", (g, o+160000, o+164900)).fetchone()
    print(f"guid {g}: at 164.9 ({p0[0]:.1f},{p0[1]:.1f}) -> at 168.3 ({r[0]:.1f},{r[1]:.1f})")
    for rt, f, ty, x, y, p in con.execute("select t, feature, type, x, y, payload from event where guid=? and t between ? and ? and (feature in ('avoid','encounter','spacing')) order by t", (g, o+164900, o+168400)):
        pj = json.loads(p)
        keep = {k: (round(v,1) if isinstance(v,float) else v) for k, v in pj.items() if k in ('what','kind','why','source','spell','chosen','x','y','to_x','to_y','toward','shapes','rejected_liquid','candidates','safe','spot_x','spot_y')}
        print(f"   {(rt-o)/1000:.1f} {f}.{ty} ({x:.1f},{y:.1f}) {keep}")
