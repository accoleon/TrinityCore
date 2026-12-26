"""volley.py DB: every Poison Spear Volley of an archive: each member's distance to the nearest circle's edge (the radius the hazard row names, 4 or 6 yd, and its own reach) as it strikes, and how it got there."""
from common import *
from bisect import bisect
REACH, WARN = 1.5, 3000
low, struck, casts, stopped = [], 0, 0, 0
for k, v in KEYS.items():
    run, inst, st = v[1:4]
    begins, yd = {}, {}
    for t, g, p in rows(k, "avoid", "hazard"):
        if p.get("spell_id") == 1247030 and p.get("cast_left_ms", 0) > 100 and p.get("what") == "ground":
            b = t + p["cast_left_ms"] - WARN
            key = next((x for x in begins if abs(x - b) < 700), None)
            key = key if key is not None else b; begins.setdefault(key, set()).add((round(p["hazard_x"], 1), round(p["hazard_y"], 1))); yd[key] = p["radius"]
    pos = {g: c.execute("select t,x/100.0,y/100.0,hp from member_sample where run_id=? and guid=? order by t", (run, g)).fetchall() for g in guids(k)} if begins else {}
    def at(g, t):
        r = pos[g]; i = bisect(r, (t,))
        if not 0 < i < len(r): return None
        a, b = r[i - 1], r[i]; s = (t - a[0]) / max(b[0] - a[0], 1)
        return a[1] + (b[1] - a[1]) * s, a[2] + (b[2] - a[2]) * s, a[3]
    for b, spots in sorted(begins.items()):
        # A Warbringer that dies before its spears leave (2.5 s) throws none.
        who_casts = {u for u, in c.execute("select distinct s.unit from creature_sample s join unit u on u.id=s.unit where s.run_id=? and s.instance_id=? and u.entry=245146 and s.spell=1246986 and s.t between ? and ?", (run, inst, b - 200, b + 2200))}
        ends = [e for u in who_casts for e, in c.execute("select end_ms from creature_combat where run_id=? and instance_id=? and unit=? and end_ms between ? and ?", (run, inst, u, b, b + 2500))]
        if who_casts and len(ends) >= len(who_casts): stopped += 1; continue
        casts += 1
        for g in pos:
            p = at(g, b)
            if p and p[2] and not any(math.hypot(p[0] - x, p[1] - y) < 1.5 for x, y in spots): spots.add((p[0], p[1]))
        for g in pos:
            p = at(g, b + WARN)
            if not p or not p[2]: continue
            edge = min(math.hypot(p[0] - x, p[1] - y) for x, y in spots) - yd[b] - REACH
            low.append((edge, v[0], sec(k, b + WARN), who(g)))
        struck += c.execute(f"select count(*) from damage_taken where run_id={run} and spell=1247030 and guid in ({','.join(map(str, pos))}) and t between {b} and {b + 5000}").fetchone()[0]
low.sort()
print(f"casts {casts} (and {stopped} whose caster died first), member strikes {struck}, members read {len(low)}; edge yards at the strike: p1 {low[len(low)//100][0]:.1f} p10 {low[len(low)//10][0]:.1f} median {low[len(low)//2][0]:.1f}")
roles = {}
for e, _, _, w in low: roles.setdefault(w, []).append(e)
for w, e in roles.items(): print(f"  {w}: {len(e)} read, inside {sum(x < 0 for x in e)}, within 1 yd {sum(0 <= x < 1 for x in e)}, least {e[0]:.1f}, median {e[len(e)//2]:.1f}")
print("nearest:", "; ".join(f"{n} {s:.1f} s {w} {e:.1f}" for e, n, s, w in low[:14]))
