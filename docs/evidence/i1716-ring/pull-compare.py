#!/usr/bin/env python3
"""One Nek'zali pull's ranged and healer summary from a slice's bot event log: stand walks by trigger, casts the stand
moves stopped, mean active time, Latent Cultist (1288554) and every ground hazard's damage taken, and the Latent
Cultists' circle radii (the Essence Rend end notes: the Cultist rises where the bearer stood).
Usage: pull-compare.py SQLITE ROW [ROW ...]"""
import json, re, sqlite3, statistics, sys
from collections import Counter

HAZARDS = {1288554: "Latent Cultist", 1294933: "Slithering Flame", 1289855: "Hungering Pyre", 1307939: "Corpse Blight",
           1294729: "Corpse Blight (Amani)", 1290390: "Soulcoil Well", 1292899: "Latent Cultist burst"}
RANGED_SPECS = {253, 254, 62, 63, 64, 102, 1467, 1473, 258, 262, 265, 266, 267, 1480}

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for eid in map(int, sys.argv[2:]):
    opened, ended, name, result = db.execute("select opened_ms, ended_ms, name, result from encounter where id=?", (eid,)).fetchone()
    kind = {}
    active = {"ranged": [], "healer": []}
    for g, spec, role, act, pres in db.execute("select guid, spec, role, active_ms, present_ms from encounter_player where encounter=?", (eid,)):
        k = "healer" if role == "healer" else "ranged" if spec in RANGED_SPECS else None
        if k:
            kind[g] = k
            active[k].append(act / pres if pres else 0.0)
    walks = {"ranged": Counter(), "healer": Counter()}
    stopped = Counter()
    for g, typ, payload in db.execute("select guid, type, payload from event where t between ? and ? and subsystem='Combat'"
                                      " and type in ('stand_walk','move_interrupt')", (opened, ended)):
        if g not in kind:
            continue
        p = json.loads(payload or "{}")
        if typ == "stand_walk":
            walks[kind[g]][p.get("trigger")] += 1
        elif p.get("why") in ("ranged_stand", "healer_stand"):
            stopped[kind[g]] += 1
    dmg = {"ranged": Counter(), "healer": Counter()}
    for g, spell, amount, absorbed in db.execute("select guid, spell, amount, absorbed from encounter_spell where encounter=? and kind='taken'", (eid,)):
        if g in kind and spell in HAZARDS:
            dmg[kind[g]][HAZARDS[spell]] += amount + absorbed
    radii = []
    for (text,) in db.execute("select text from encounter_note where encounter=? and key='essence_rend' order by t_ms", (eid,)):
        m = re.search(r"([\d.]+) yd from the well", text)
        if m:
            radii.append(float(m.group(1)))
    print(f"== row {eid}: {name} {result}, {(ended - opened) / 1000:.1f} s")
    for k in ("ranged", "healer"):
        w = walks[k]
        print(f"  {k}: n {len(active[k])}, walks {sum(w.values())} (hazard {w['hazard'] + w['hazard_slot']}) {dict(w)}; casts stopped {stopped[k]}; "
              f"active mean {100 * statistics.mean(active[k]) if active[k] else 0:.1f}%; Latent Cultist dmg {dmg[k]['Latent Cultist'] / 1e6:.2f}M, "
              f"burst {dmg[k]['Latent Cultist burst'] / 1e6:.2f}M, all hazards {sum(dmg[k].values()) / 1e6:.2f}M")
    print(f"  Latent Cultist circles (Essence Rend end, yd from the well): n {len(radii)}, min {min(radii, default=0):.1f}, "
          f"median {statistics.median(radii) if radii else 0:.1f}, max {max(radii, default=0):.1f}, under 34 yd {sum(r < 34 for r in radii)}  {radii}")
