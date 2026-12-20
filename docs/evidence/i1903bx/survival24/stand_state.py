#!/usr/bin/env python3
"""The tank's state at the first gather's stand and over the stand: health % and the Stagger pool (last Stagger tick x 20),
per 2 s, reference (stand at 31 s) vs ours (each party's chain 12 stand row).
Usage: stand_state.py DB RUN:SUFFIXES ..."""
import json, sqlite3, sys, statistics
import wcl
REF_STAND = 31.0
dt, _ = wcl.events("DamageTaken", "Friendlies", (wcl.FIGHT_START + 10000, wcl.FIGHT_START + 75000))
heal, _ = wcl.events("Healing", "Friendlies", (wcl.FIGHT_START + 10000, wcl.FIGHT_START + 75000))
hp = sorted((wcl.fight_s(e["timestamp"]), e["hitPoints"] / e["maxHitPoints"]) for e in dt + heal if e.get("targetID") == 1 and e.get("resourceActor") == 2 and e.get("maxHitPoints"))
tk = sorted((wcl.fight_s(e["timestamp"]), (e.get("amount", 0) + e.get("absorbed", 0)) * 20) for e in dt if e["targetID"] == 1 and e["abilityGameID"] == 124255)
def at(series, t, default=None):
    v = default
    for x, y in series:
        if x > t: break
        v = y
    return v
print("seconds from stand:      " + " ".join(f"{s:>5}" for s in range(-6, 30, 2)))
print("reference hp %:          " + " ".join(f"{(at(hp, REF_STAND + s) or 0) * 100:5.0f}" for s in range(-6, 30, 2)))
print("reference pool / max hp: " + " ".join(f"{(at(tk, REF_STAND + s, 0)) / 1465134:5.2f}" for s in range(-6, 30, 2)))
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
H = {s: [] for s in range(-6, 30, 2)}; Pp = {s: [] for s in range(-6, 30, 2)}
for spec in sys.argv[2:]:
    run, sufs = spec.split(":")
    for suf in (sufs.split(",") if "," in sufs else sufs):
        tank = con.execute("select guid from bot where name=?", ("Viadok" + suf,)).fetchone()[0]
        st = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, tank)):
            d = json.loads(p)
            if d.get("chain") == 12 and d.get("result") == "stand":
                st = t; break
        if not st: continue
        death = con.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>=?", (run, tank, st - 6000)).fetchone()[0] or 1e18
        h, pl = [], []
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? order by t", (run, tank, st - 30000, st + 30000)):
            d = json.loads(p)
            s = (t - st) / 1000
            if d.get("max_hp"): h.append((s, d["hp"] / d["max_hp"]))
            if d["spell"] == 124255 and not d.get("source_entry"): pl.append((s, d["original"] * 20 / d["max_hp"]))
        for s in H:
            if st + s * 1000 < death:
                H[s].append(at(h, s, 1.0)); Pp[s].append(at(pl, s, 0.0))
print("ours median hp %:        " + " ".join(f"{statistics.median(H[s]) * 100:5.0f}" if H[s] else "    -" for s in H))
print("ours median pool/max hp: " + " ".join(f"{statistics.median(Pp[s]):5.2f}" if Pp[s] else "    -" for s in Pp))
print("ours tanks alive:        " + " ".join(f"{len(H[s]):5d}" for s in H))
