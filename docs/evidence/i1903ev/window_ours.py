#!/usr/bin/env python3
"""One member's last seconds: damage, heals (effective, by spell and healer), its casts and the healer's casts.
usage: window_ours.py DB:RUN PULL SPEC FROM TO (seconds of the pull)"""
import json, sys
import hoardlib as h
con, runs = h.connect(sys.argv[1]); pid, spec, a, b = int(sys.argv[2]), sys.argv[3], float(sys.argv[4]), float(sys.argv[5])
p = next(q for q in h.pulls(con, runs) if q["id"] == pid)
g = next(x for x, s in p["members"].items() if s == spec); healer = next(x for x, s in p["members"].items() if s == "Resto")
lo, hi = p["start"] + a * 1000, p["start"] + b * 1000
ev = []
for t, x, y, _, d in h.rows(con, g, lo, hi, ["Combat.damage.taken"]):
    if d["original"]: ev.append((t, f"HIT {h.ability(d['spell'])} {d['original']/1e3:.0f}k -> {d['health_removed']/1e3:.0f}k abs {d['absorbed']/1e3:.0f}k hp {d['hp']/d['max_hp']:.0%} at ({x:.0f},{y:.0f})"))
tg = f"Player-1-{g:08X}"
for t, src, pl in con.execute("select t, guid, payload from event where t between ? and ? and subsystem='Combat' and feature='heal' and type='done' and json_extract(payload,'$.target_guid')=? and json_extract(payload,'$.effective')>0", (int(lo), int(hi), tg)):
    d = json.loads(pl)
    if d["effective"] > 15000: ev.append((t, f"   heal {d['spell']} by {p['members'].get(src)} +{d['effective']/1e3:.0f}k hp {d['target_hp_pct']:.0f}%"))
for who, tag in ((g, "own"), (healer, "healer")):
    for t, x, y, _, d in h.rows(con, who, lo, hi, ["Combat.rotation.cast_verified", "Combat.cooldown.cast", "Items.consumable.used", "Combat.timeline.defensive"]):
        ev.append((t, f"      {tag} {_.split('.')[-1]} {d.get('spell')} {d.get('spell_name','')} {d.get('target','')}"))
for t, s in sorted(ev, key=lambda r: r[0]): print(f"{(t - p['start'])/1000:7.2f} {s}")
