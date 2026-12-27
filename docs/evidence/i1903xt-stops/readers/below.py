"""below.py ARCHIVE [LETTERS]: the healer below the floor the pack is fought on: its height (posture `geometry`, `leg` start and end) against its target's, spans with 4 yd or more between them, casts refused for line of sight in the play, deaths."""
from common import *
let = sys.argv[2] if len(sys.argv) > 2 else None; n = plays = 0; tot = 0
for k, (l, run, inst, s, e, route, lvl) in KEYS.items():
    if let and l[0] not in let: continue
    plays += 1; h = guids(k, 'healer')[0]; pts = []; ref = 0
    for t, ty, p in ((t, ty, json.loads(p)) for t, ty, p in c.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and type in ('leg','cast_refused') order by t,id", (run, h, s, e))):
        if ty == 'cast_refused': ref += 'LINE_OF_SIGHT' in str(p.get('result')); continue
        if p.get('leg_z') is not None: pts.append((sec(k, t), p['leg_z']))
    low = [t for t, z in pts if -63 < z < -59 and t > 60]; sp = [x for x in spans(low, 12)]
    d = [f"{MEMBERS[g][1]} {sec(k, t):.1f}" for t, g, p in rows(k, 'death', 'died')]
    if low: n += 1; tot += sum(b - a for a, b in sp)
    print(l, 'legs to the lower floor', len(low), 'spans', [(round(a, 1), round(b, 1)) for a, b in sp], 'refused for sight', ref, 'deaths', d)
print('plays', plays, 'with the healer below', n)
