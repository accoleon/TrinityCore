#!/usr/bin/env python3
"""Per +24 party from the first stand (the tank's `pull chain` stand): Spiritwalker's Grace 79206 casts (s from the stand,
the healer's health then), the healer alive at +32/+60 s, the members alive at +15/+30/+60 s
(route pulls: i1903co/route.py).
Usage: ours_stand.py DB RUN SUFFIX..."""
import json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2])
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
BASES = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
tot = {"h32": 0, "h60": 0, "m15": 0, "m30": 0, "m60": 0, "n": 0}
for suf in sys.argv[3:]:
    g = {b: inv.get(b[:12 - len(suf)] + suf) for b in BASES}
    st = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'", (run, g["Viadok"])).fetchone()[0]
    if not st:
        print(f"  {suf}: no stand"); continue
    death = {b: db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, x, st)).fetchone()[0] for b, x in g.items()}
    alive = lambda b, s: death[b] is None or death[b] > st + s * 1000
    swg = []
    for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='rotation' AND type='cast_verified' AND json_extract(payload,'$.spell')=79206 AND t>=? AND t<=?", (run, g["Kukokarn"], st - 5000, st + 60000)):
        swg.append(f"{(t - st) / 1000:+.1f}")
    m = {s: sum(alive(b, s) for b in BASES) for s in (15, 30, 60)}
    tot["n"] += 1; tot["h32"] += alive("Kukokarn", 32); tot["h60"] += alive("Kukokarn", 60)
    for s in (15, 30, 60):
        tot[f"m{s}"] += m[s]
    print(f"  {suf}: healer alive +32 {alive('Kukokarn', 32)} +60 {alive('Kukokarn', 60)}; members alive +15/+30/+60 {m[15]}/{m[30]}/{m[60]}; Spiritwalker's Grace {' '.join(swg) or '-'}")
n = tot["n"]
print(f"pooled {n} parties: healer alive +32 {tot['h32']}/{n}, +60 {tot['h60']}/{n}; members alive mean +15 {tot['m15'] / n:.1f}, +30 {tot['m30'] / n:.1f}, +60 {tot['m60'] / n:.1f} of 5")
