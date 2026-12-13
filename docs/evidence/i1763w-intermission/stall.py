"""Melee posture samples (every ~10 s) on an Echo of Jawae: out of melee reach and not moved since the previous sample."""
import sqlite3, json, sys, collections, math
db = sys.argv[1]
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
for enc, o, e in c.execute('select id, opened_ms, ended_ms from encounter where encounter_id=3470').fetchall():
    prev = {}
    out = collections.defaultdict(list)
    n = 0
    for t, g, name, p in c.execute("select t, e.guid, b.name, payload from event e join bot b on b.guid=e.guid where t between ? and ? and feature='spacing' and type='posture' and payload like '%\"what\":\"melee\"%' and payload like '%Echo of Jawae%' and e.guid in (select guid from encounter_player where encounter=?) order by t", (o, e, enc)):
        p = json.loads(p)
        n += 1
        pos = (round(p.get('distance', 0), 1),)
        if p['distance'] > p['melee_reach'] + 2 and prev.get(g) == pos:
            out[name].append(round((t - o) / 1000))
        prev[g] = pos
    tot = sum(len(v) for v in out.values())
    print(f"enc {enc}: {n} melee samples on an Echo; {tot} out of reach and unmoved since the last sample (~10 s each)")
    for k, v in sorted(out.items()):
        print('   ', k, v)
