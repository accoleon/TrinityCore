"""pack.py ARCHIVE: per play the pack of the Grizzled Warbringers' mounts 245146: joined and dead (key seconds), who struck each first, whom its melee and its rider's strikes hit (tank, others), how its rider 245148 came into combat."""
from common import *
import collections
unit = {i: (g, n, e) for i, g, n, e in c.execute("select id,guid,name,entry from unit")}
tot = collections.Counter()
for k, (l, run, inst, s, e, route, _) in KEYS.items():
    f = c.execute("select f.unit,u.entry,f.begin_ms,f.end_ms,f.end_by,w.how,w.enemy from creature_combat f join unit u on u.id=f.unit left join creature_woken w on w.combat=f.id where f.run_id=? and f.instance_id=? and u.entry in (245146,245148) and f.begin_ms>=? order by f.begin_ms", (run, inst, s)).fetchall()
    line = []
    for u, ent, b, en, by, how, enemy in f:
        g = unit.get(enemy, ("", "?", 0)); m = MEMBERS.get(int(g[0].split("-")[-1], 16)) if g[0].startswith("Player") else None; r = m[3] if m else g[1]
        tot[ent, how, "tank" if r == "tank" else "member" if m else "pet"] += 1; line.append(f"{ent}:{sec(k, b):.1f}{'-%.1f' % sec(k, en) if en else ''} {how} {r}")
    h = collections.Counter()
    for sp, g, ent in c.execute(f"select d.spell,d.guid,u.entry from damage_taken d join unit u on u.id=d.source where d.run_id=? and d.t between ? and ? and u.entry in (245146,245148) and d.guid in ({','.join(map(str, guids(k)))})", (run, s, e)):
        if (ent == 245146 and not sp) or sp == 1311572: h[ent, "tank" if MEMBERS[g][3] == "tank" else "member"] += 1; tot["blow", ent, "tank" if MEMBERS[g][3] == "tank" else "member"] += 1
    print(l, route, "; ".join(line), dict(h))
print(dict(tot))
