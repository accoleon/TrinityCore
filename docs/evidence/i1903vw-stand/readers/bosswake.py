"""bosswake.py ARCHIVE...: the second each party's boss (Sentinel of Winter 244100, Loa Speaker Nanea) was in combat, and the seconds from the party's own `pull.pull` order on it; `UNORDERED`: no such order in the 60 s before."""
from common import *
for k, v in KEYS.items():
    boss = "Loa Speaker Nanea" if v[0][-1] <= "g" else "Sentinel of Winter"
    b = c.execute("select min(b.begin_ms) from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.name=? and b.begin_ms>=?", (v[1], v[2], boss, v[3])).fetchone()[0]
    if not b: print(v[0], boss, "not begun"); continue
    p = [t for t, g, q in rows(k, "pull", "pull", b - 60000, b + 100) if q.get("name") == boss and q.get("result") == "pulling"]
    d = c.execute(f"select count(*) from event_row where run_id=? and feature='death' and type='died' and t between ? and ? and guid in ({','.join(map(str, guids(k)))})", (v[1], v[3], b)).fetchone()[0]
    print(v[0], v[5], boss, f"{sec(k, b):.0f} s", f"ordered {(b - p[-1]) / 1000:.1f} s before" if p else "UNORDERED", f"deaths before {d}")
