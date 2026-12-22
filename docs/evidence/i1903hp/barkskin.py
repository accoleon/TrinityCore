"""barkskin.py DB RUNS: every Barkskin 22812 and Frenzied Regeneration 22842 of the Feral from 175 s to the sixth bellow: second, health, rotation line or order, hits taken in the 3 s before."""
import json, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")])
for k, t, m, o, run in pulls:
    g = next(x for x, s in m.items() if s == "Feral"); out = []
    for x, p in c.execute("select t,payload from event where run_id=? and guid=? and type='cast_verified' and t between ? and ? and (payload like '{\"spell\":22812,%' or payload like '{\"spell\":22842,%')", (run, g, o + 175000, o + 216000)):
        d = json.loads(p); near = [json.loads(q) for q, in c.execute("select payload from event where run_id=? and guid=? and t between ? and ? and payload like ?", (run, g, x - 1500, x + 300, f'%{d["spell"]}%'))]
        why = {f"{n[f]}" for n in near for f in ("line", "reason", "kind", "drivers") if n.get(f)}
        hits = [f"{h['spell']}:{h['original'] // 1000}" for h in (json.loads(q) for q, in c.execute("select payload from event where run_id=? and guid=? and type='taken' and t between ? and ?", (run, g, x - 3000, x)))]
        hp = c.execute("select json_extract(payload,'$.hp')*100/json_extract(payload,'$.max_hp') from event where run_id=? and guid=? and type='taken' and t<=? order by t desc limit 1", (run, g, x)).fetchone()
        out.append(f"{(x - o) / 1e3:.0f} {'Bark' if d['spell'] == 22812 else 'Frenz'} at {hp[0]:.0f}% {sorted(why)} hits {hits}")
    print(run, k, *out, sep="\n   ")
