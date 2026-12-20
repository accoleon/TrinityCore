#!/usr/bin/env python3
"""Warding Incense 1271545 per party: keystone start, the first stand, the Burn Incense use (who, when, at the stand or
not), the aura's first apply on each member and its uptime from the key start to the party's last event.

Usage: boon_check.py DB RUN SUFFIX [SUFFIX ...]   (reference: Feral burns at 27.0-31.0 s, uptime 66.2 % on all five)
"""
import json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2])
names = {g: n for g, n in db.execute("SELECT guid, name FROM bot")}
inv = {n: g for g, n in names.items()}
J = lambda p: json.loads(p) if p and p.startswith("{") else {}
ROSTER = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
print("party | key start | stand s | burn s (who, at) | aura first s | uptime % per member")
for suf in sys.argv[3:]:
    guids = [inv.get((r + suf)[:12]) for r in ROSTER]
    guids = [g for g in guids if g]
    q = ",".join(str(g) for g in guids)
    rows = db.execute(f"SELECT t, guid, subsystem, feature, type, payload FROM event WHERE run_id=? AND guid IN ({q}) ORDER BY t", (run,)).fetchall()
    start = next((t for t, g, s, f, ty, p in rows if ty == "keystone" and '"running"' in p), None)
    if start is None:
        print(f"{suf} | no keystone start"); continue
    end = rows[-1][0]
    stand = next((t for t, g, s, f, ty, p in rows if f == "pull" and ty == "chain" and J(p).get("result") == "stand" and t >= start), None)
    burn = next(((t, names[g], J(p).get("at", "route")) for t, g, s, f, ty, p in rows if f == "boon" and ty == "use" and J(p).get("result") == "used"), None)
    first = None
    up = {}
    for g in guids:
        on, total = None, 0
        for t, gg, s, f, ty, p in rows:
            if gg != g or f != "metrics" or ty != "aura":
                continue
            d = J(p)
            if d.get("spell") != 1271545:
                continue
            if d.get("what") == "apply" and on is None:
                on = max(t, start)
                first = min(first, t) if first else t
            elif d.get("what") == "remove" and on is not None:
                total += t - on; on = None
        if on is not None:
            total += end - on
        up[names[g]] = 100.0 * total / max(1, end - start)
    rel = lambda t: f"{(t - start) / 1000:.1f}" if t else "-"
    print(f"{suf} | {start} | {rel(stand)} | " + (f"{rel(burn[0])} ({burn[1]}, {burn[2]})" if burn else "none")
          + f" | {rel(first)} | " + " ".join(f"{n} {v:.0f}" for n, v in up.items()) + f" | run {(end - start) / 1000:.0f} s")
