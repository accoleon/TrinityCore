#!/usr/bin/env python3
"""Rotten Ground 1297701 (the Thornclaw Gatherers' area, 4 yd, 1 s periodic) per member in the first stand window (the
tank's chain 12 'stand' row -5 s to +30 s) and over each bot's whole run: periodic ticks, damage (original, before
absorbs), the melee ground turns (`ground_turn` posture rows) and the deaths in the stand window. Reference
Rq8vjW6TXLaMwYPA#1, window 26-61 s: Arms 0, Feral 16k/s; Rotten Supplies 1297699 hits every member.
Usage: ground.py DB RUN:SUF,SUF ..."""
import json, sqlite3, sys
from collections import Counter

ROLE = (("Viadok", "Brewmaster"), ("Kukokarn", "Restoration"), ("Tuflashor", "Feral"), ("Tretrar", "Arms"), ("Saedrag", "Outlaw"))
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
names = {g: n for g, n in con.execute("select guid,name from bot")}


def role(name):
    for b, r in ROLE:
        if name.startswith(b):
            return r
    return name


st_ticks = Counter(); st_dmg = Counter(); run_ticks = Counter(); run_dmg = Counter(); turns = Counter(); deaths = Counter()
supplies = Counter(); n = 0
for spec in sys.argv[2:]:
    run, sufs = spec.split(":"); run = int(run)
    for suf in sufs.split(","):
        party = {g: nm for g, nm in names.items() if nm.endswith(suf) and nm.startswith(tuple(b for b, _ in ROLE))}
        tank = [g for g, nm in party.items() if nm.startswith("Viadok")]
        if not tank:
            continue
        st = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, tank[0])):
            d = json.loads(p)
            if d.get("chain") == 12 and d.get("result") == "stand":
                st = t; break
        line = []
        for g, nm in party.items():
            r = role(nm)
            for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and json_extract(payload,'$.spell') in (1297701,1297699)", (run, g)):
                d = json.loads(p)
                inside = st is not None and st - 5000 <= t <= st + 30000
                if d["spell"] == 1297699:
                    if inside and d.get("kind") != "periodic":
                        supplies[r] += 1
                    continue
                if d.get("kind") != "periodic":
                    continue
                run_ticks[r] += 1; run_dmg[r] += d.get("original", 0)
                if inside:
                    st_ticks[r] += 1; st_dmg[r] += d.get("original", 0)
            if st is not None:
                turns[r] += con.execute("select count(*) from event where run_id=? and guid=? and type='posture' and json_extract(payload,'$.what')='ground_turn' and t between ? and ?", (run, g, st - 5000, st + 30000)).fetchone()[0]
                deaths[r] += con.execute("select count(*) from event where run_id=? and guid=? and feature='death' and type='died' and t between ? and ?", (run, g, st - 5000, st + 30000)).fetchone()[0]
        if st is None:
            print(f"{run}:{suf} no stand (whole-run ticks counted)")
        else:
            n += 1
print(f"{n} parties with a stand; per member, stand window (-5..+30 s) and whole run:")
for _, r in ROLE:
    print(f"  {r:12s} stand: Rotten Ground ticks {st_ticks[r]:3d} ({st_dmg[r] / 1e6:5.1f}M, {st_dmg[r] / max(1, n) / 35 / 1e3:6.1f}k/s per party), "
          f"Rotten Supplies hits {supplies[r]:3d}, ground turns {turns[r]:3d}, deaths {deaths[r]}; whole run ticks {run_ticks[r]:3d} ({run_dmg[r] / 1e6:5.1f}M)")
