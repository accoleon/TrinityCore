#!/usr/bin/env python3
"""Route pull 10 (guide chain 21) stand of staged parties, side by side with ref_stand.py: the tank's melee swings taken
from the stand (`collapse_begin`, else the chain begin) to its death or 45 s on, by outcome and by the swing's side
(`front` = attacker in the tank's front half, `cast_no_defense` = a cast or channel took the defense away), avoided
share overall and of front swings, landed hits by source, swings per second (busiest second, seconds with 4+ swings,
the most landed damage in one second), the tank's health at the stand start and at the chain begin.
The gather line: chain begin to its first stop, collapse_begin, gathered, timeout or regroup row (or the tank's death),
its melee swings by side. Usage: stand_dir.py DB RUN_ID SUFFIX..."""
import collections, json, sqlite3, sys
db, run_id, sufs = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
pool = collections.Counter()
for suf in sufs:
    tank = f"Viadok{suf}"
    rows = con.execute("select e.t,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name=? order by e.t", (run_id, tank)).fetchall()
    J = lambda p: json.loads(p) if p and p.startswith("{") else {}
    c0 = coll = death = gend = None; gwhy = ""
    for t, f, ty, p in rows:
        if f == "pull" and ty == "chain":
            d = J(p)
            if d.get("chain") == 21 and d.get("result") == "begin" and c0 is None: c0 = t
            if d.get("chain") == 21 and str(d.get("result", "")).startswith("collapse_begin") and coll is None: coll = t
            if c0 and d.get("chain") == 21 and gend is None and d.get("result") in ("stop", "collapse_begin", "gathered", "timeout", "regroup"):
                gend = t; gwhy = d.get("why") or d.get("result")
        if c0 and f == "death" and ty == "died" and death is None and t > c0: death = t
    if c0 is None: print(f"== {suf}: no chain 21"); continue
    hp_at = lambda T: next((J(p).get("hp", 0) * 100 // max(1, J(p).get("max_hp", 1)) for t, f, ty, p in rows if t >= T and f == "damage" and ty == "taken"), None)
    if death and death > c0 and (gend is None or death < gend): gend = death; gwhy = "tank died"
    gend = gend or c0
    gs = collections.Counter()
    for t, f, ty, p in rows:
        if c0 <= t < gend and f == "damage" and ty == "taken" and J(p).get("spell") == 0:
            d = J(p); av = d.get("outcome") in ("dodge", "parry", "miss")
            gs[("front" if d.get("front", True) else "behind", "avoided" if av else "landed")] += 1
    gn = sum(gs.values())
    print(f"== {suf}: gather (chain begin to its end: {gwhy}) {(gend - c0) / 1000:.1f} s, tank hp at its end {hp_at(gend)}; swings {gn}, "
          f"front {gs[('front', 'avoided')] + gs[('front', 'landed')]} (avoided {gs[('front', 'avoided')]}), behind {gs[('behind', 'avoided')] + gs[('behind', 'landed')]} (landed {gs[('behind', 'landed')]})")
    for k, v in gs.items(): pool[("gather",) + k] += v
    a = coll or c0; b = min(death or a + 45000, a + 45000)
    hp_at2 = lambda T: next((J(p).get("hp", 0) * 100 // max(1, J(p).get("max_hp", 1)) for t, f, ty, p in rows if t >= T and f == "damage" and ty == "taken"), None)
    out = collections.Counter(); per = collections.defaultdict(lambda: [0, 0, 0]); src = collections.Counter(); srcall = collections.Counter()
    for t, f, ty, p in rows:
        if not (a <= t <= b and f == "damage" and ty == "taken"): continue
        d = J(p)
        if d.get("spell") != 0: continue
        av = d.get("outcome") in ("dodge", "parry", "miss")
        side = "cast" if d.get("cast_no_defense") else ("front" if d.get("front", True) else "behind")
        out[(side, "avoided" if av else "landed")] += 1
        s = int((t - a) / 1000); per[s][0] += 1
        srcall[d.get("source", "?")] += 1
        if not av: per[s][1] += 1; per[s][2] += d.get("original", 0); src[d.get("source", "?")] += 1
    n = sum(out.values()); avd = sum(v for k, v in out.items() if k[1] == "avoided")
    fr = out[("front", "avoided")] + out[("front", "landed")]
    sw = [v[0] for v in per.values()]
    tl = sum(src.values())
    print(f"== {suf}: stand {'collapse' if coll else 'chain begin'} {(b - a) / 1000:.1f} s{' (tank died)' if death and death <= b else ''}; "
          f"tank hp at chain begin {hp_at(c0)}%, at the stand {hp_at(a)}%")
    print(f"   swings {n}, avoided {avd} ({avd * 100 / max(1, n):.0f}%); front {fr} avoided {out[('front', 'avoided')]} ({out[('front', 'avoided')] * 100 / max(1, fr):.0f}%); "
          f"behind {out[('behind', 'avoided')] + out[('behind', 'landed')]} (landed {out[('behind', 'landed')]}); during a cast without defense {out[('cast', 'avoided')] + out[('cast', 'landed')]} (landed {out[('cast', 'landed')]})")
    print(f"   busiest second {max(sw) if sw else 0} swings; seconds with 4+ swings {sum(1 for x in sw if x >= 4)} of {int((b - a) / 1000) + 1}; "
          f"max landed in one second {max((v[2] for v in per.values()), default=0) / 1e6:.2f}M (before armor)")
    print("   landed share by source: " + ", ".join(f"{k} {v}/{tl} {v * 100 / max(1, tl):.0f}% (of {srcall[k]} swings)" for k, v in src.most_common()))
    for k, v in out.items(): pool[k] += v
    pool["n"] += n
n = pool["n"]; avd = sum(v for k, v in pool.items() if k != "n" and k[1] == "avoided"); fr = pool[("front", "avoided")] + pool[("front", "landed")]
g = {k[1:]: v for k, v in pool.items() if k[0] == "gather"}
print(f"== pooled gather: swings {sum(g.values())}, front {g.get(('front', 'avoided'), 0) + g.get(('front', 'landed'), 0)} (avoided {g.get(('front', 'avoided'), 0)}), behind {g.get(('behind', 'avoided'), 0) + g.get(('behind', 'landed'), 0)} (landed {g.get(('behind', 'landed'), 0)})")
print(f"== pooled stand: swings {n}, avoided {avd} ({avd * 100 / max(1, n):.0f}%), front avoided {pool[('front', 'avoided')]}/{fr}, "
      f"behind {pool[('behind', 'avoided')] + pool[('behind', 'landed')]}, cast without defense {pool[('cast', 'avoided')] + pool[('cast', 'landed')]}")
