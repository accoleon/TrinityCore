"""pair.py ARCHIVE: per play of the pack with two Stormbound Mystics (WINDOW=1; parties q, x, y): length of the fight (first join of the pack to the last death of its Grizzled Warbringers' mounts), of the Mystics, deaths, Arc Lightning and Lightning Bolt by their end within it; the median and the worst."""
from common import *
import collections, statistics
ARC, BOLT = 1297778, 1246687; T = []; M = []; D = 0; tot = collections.Counter(); byroute = collections.defaultdict(list)
for k, (l, run, inst, s, e, route, lvl) in KEYS.items():
    if l[0] not in "qxy": continue
    f = c.execute("select u.low,u.entry,b.begin_ms,b.end_ms,b.end_by from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.entry in (245139,245146) and b.begin_ms between ? and ? order by 3", (run, inst, s, e)).fetchall()
    my = [x for x in f if x[1] == 245139]; w = [x for x in f if x[1] == 245146]
    d = len(rows(k, "death", "died", hi=e)); D += d; n = collections.Counter()
    for sp, by in ((ARC, "Arc"), (BOLT, "Bolt")):
        q = lambda ty: {(p["cast_id"], p["caster_guid"]) for t, p in ((t, json.loads(p)) for t, p in c.execute("select t,payload from event_row where run_id=? and type=? and t between ? and ?", (run, ty, s, e))) if p.get("instance_id") == inst and p.get("caster_entry") == 245139 and p.get("spell") == sp}
        b, z = q("enemy_cast_begin"), q("enemy_cast"); n[by] = len(b); n[by + " done"] = len(b & z)
    tot.update(n)
    ok = w and all(x[4] == "killed" for x in w)
    if ok: T.append((e - min(x[2] for x in f)) / 1000); byroute[route].append(T[-1])
    if my and all(x[3] for x in my): M.append((max(x[3] for x in my) - min(x[2] for x in my)) / 1000)
    print(l, "run", run, route, f"fight {T[-1]:.1f} s" if ok else "fight not ended", "Mystics", [(x[0], sec(k, x[2]), sec(k, x[3]) if x[3] else None, x[4]) for x in my], "deaths", d, dict(n))
print("plays", len(KEYS), "ended", len(T), "deaths", D, dict(tot))
for a, v in (("fight", T), ("Mystics", M), *byroute.items()):
    if v: print(f"{a}: n {len(v)} median {statistics.median(v):.1f} worst {max(v):.1f}")
