"""bosswake.py ARCHIVE...: the second each party's boss (Sentinel of Winter 244100, Loa Speaker Nanea) was in combat, and the seconds from the party's own order on it: a `pull.pull` row whose picker chose him (`engaged`
only books a fight that began) or the opening of a countdown (`pull.prepull` result pull). `UNORDERED`: neither in the 60 s before. Then how he was woken (`creature_woken`) and by whom, and the first blow on him."""
from common import *
unit = {i: n for i, n in c.execute("select id,name from unit")}
for k, v in KEYS.items():
    boss = "Loa Speaker Nanea" if v[0][-1] <= "g" else "Sentinel of Winter"
    r = c.execute("select b.id,b.begin_ms,u.id from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.name=? and b.begin_ms>=? order by b.begin_ms", (v[1], v[2], boss, v[3])).fetchone()
    if not r: print(v[0], boss, "not begun"); continue
    i, b, u = r
    o = [(t, q.get("picker")) for t, g, q in rows(k, "pull", "pull", b - 60000, b + 20) if q.get("name") == boss and q.get("result") == "pulling" and q.get("picker") != "engaged"]
    o += [(t, "countdown") for t, g, q in rows(k, "pull", "prepull", b - 60000, b + 20) if q.get("name") == boss and q.get("result") == "pull"]
    w = c.execute("select how,enemy,owner,enemy_yd,notice_yd from creature_woken where combat=?", (i,)).fetchone()
    h = c.execute(f"select t,guid,spell from damage_done where target=? and run_id=? and t between ? and ? order by t limit 1", (u, v[1], b - 3000, b + 8000)).fetchone()
    who = lambda g: MEMBERS[g][1] if g in MEMBERS else unit.get(g, g)
    print(v[0], v[5], boss, f"{sec(k, b):.1f} s", f"ordered {(b - max(o)[0]) / 1000:.1f} s before by {max(o)[1]}" if o else "UNORDERED",
        "| woken", (w[0], who(w[1]), who(w[2]) if w[2] else "", w[3], w[4]) if w else "-", "| first blow", (round((h[0] - b) / 1000, 2), who(h[1]), h[2]) if h else "-")
