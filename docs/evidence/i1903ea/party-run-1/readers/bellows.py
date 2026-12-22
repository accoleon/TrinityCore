#!/usr/bin/env python3
"""bellows.py FULLDB RUN: each Hoardmonger pull: the plan's weight for driver 1234681 at the first plan row and at 40 s, the pool it is held against, what the four non-tanks
took from Ravenous Bellow 1234681 in the 14 s from the first and from the second bellow (landed; and before damage_mult and absorbs, `original`), median of the living."""
import sqlite3, sys, json, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot")); K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running": K.setdefault(d["instance_id"], (n[g][-2:], d["level"], t))
print("party level result | weight first plan (reason) | weight about 40 s | fresh | bellow 1 landed / original k | bellow 2 | maximum health k")
for inst, o, z, r in c.execute("select instance_id,opened_ms,ended_ms,result from encounter where run_id=? and name like '%Hoard%' order by instance_id,opened_ms", (R,)).fetchall():
    if inst not in K: continue
    s, lv, t0 = K[inst]; G = [g for g, x in n.items() if x[-2:] == s and x[:4] in ("Kuko", "Tufl", "Tret", "Saed")]
    pl = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event where run_id=? and type='cooldown_plan' and json_extract(payload,'$.instance')=? and t between ? and ?", (R, inst, o - 5000, z))]
    w = [(t - o, d["weight"], d["reason"], d["what"]) for t, d in pl if d["driver"] == 1234681]
    out = []; mx = 0
    for a in (0, 40000):
        L = []; O = []
        for g in G:
            x = [json.loads(p) for p, in c.execute("select payload from event where guid=? and feature='damage' and type='taken' and t between ? and ? and json_extract(payload,'$.spell')=1234681", (g, o + a, o + a + 24000))]
            if x: L.append(sum(float(d["health_removed"]) + float(d["absorbed"]) for d in x)); O.append(sum(float(d["original"]) for d in x)); mx = max(mx, float(x[0]["max_hp"]))
        out.append(f"{st.median(L) / 1e3:.0f} / {st.median(O) / 1e3:.0f}" if L else "-")
    f = w[0] if w else None; m = next((x for x in w if x[0] > 30000), None)
    print(s, lv, r, "|", f"{f[1] / 1e3:.0f} ({f[2]} {f[3]} {f[0] / 1000:.0f} s)" if f else "-", "|", f"{m[1] / 1e3:.0f}" if m else "-", "|", sum(1 for x in w if x[3] == "fresh"), "|", out[0], "|", out[1], "|", f"{mx / 1e3:.0f}")
