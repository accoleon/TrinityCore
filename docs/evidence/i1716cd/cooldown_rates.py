#!/usr/bin/env python3
"""Cooldown casts per minute per bot over each encounter window of a slice's events DB, beside the reference kill's
per-player rate; and each Power Infusion's recipient with its damage per second inside the 15 s buff against the
30 s before it.

usage: cooldown_rates.py <bots-events.sqlite> <reference.json> <encounter id>...
"""
import json, sqlite3, sys
from collections import defaultdict

SPELLS = {10060: "Power Infusion", 472433: "Evangelism", 871: "Shield Wall", 187827: "Metamorphosis",
          204021: "Fiery Brand", 203720: "Demon Spikes", 19574: "Bestial Wrath", 321530: "Bloodshed",
          359844: "Call of the Wild", 370553: "Tip the Scales", 359816: "Dream Flight", 363534: "Rewind",
          108280: "Healing Tide Totem", 114052: "Ascendance", 378081: "Nature's Swiftness", 98008: "Spirit Link Totem",
          33206: "Pain Suppression", 62618: "Power Word: Barrier", 107574: "Avatar", 12975: "Last Stand",
          740: "Tranquility", 391528: "Convoke the Spirits", 132158: "Nature's Swiftness", 22812: "Barkskin",
          204066: "Lunar Beam", 102558: "Incarnation: Guardian of Ursoc"}
SPEC = {256: "Priest-Discipline", 73: "Warrior-Protection", 581: "DemonHunter-Vengeance", 253: "Hunter-BeastMastery",
        1468: "Evoker-Preservation", 264: "Shaman-Restoration", 104: "Druid-Guardian", 105: "Druid-Restoration"}
PI_MS = 15000

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
ref = json.load(open(sys.argv[2]))
ref_s = ref["duration_s"]
refrate = defaultdict(lambda: defaultdict(list))
for p in ref["players"]:
    for sid, c in (p.get("cooldown_casts") or {}).items():
        refrate[p["spec"]][int(sid)].append(c["n"] * 60 / ref_s)
nref = defaultdict(int)
for p in ref["players"]:
    nref[p["spec"]] += 1

for eid in map(int, sys.argv[3:]):
    e = db.execute("SELECT * FROM encounter WHERE id = ?", (eid,)).fetchone()
    cols = [d[0] for d in db.execute("SELECT * FROM encounter LIMIT 0").description]
    e = dict(zip(cols, e))
    t0, t1 = e["opened_ms"], e["ended_ms"]
    mins = (t1 - t0) / 60000
    print(f"encounter {eid}: {e.get('name', '')} {e.get('result', '')} {mins * 60:.0f} s")
    players = db.execute("SELECT guid, name, spec FROM encounter_player WHERE encounter = ?", (eid,)).fetchall()
    for guid, name, spec in sorted(players, key=lambda r: (r[2], r[1])):
        if spec not in SPEC:
            continue
        rows = db.execute("SELECT json_extract(payload, '$.spell'), count(*) FROM event WHERE guid = ? AND subsystem = 'Combat' "
                          "AND feature = 'rotation' AND type = 'cast_verified' AND t BETWEEN ? AND ? GROUP BY 1",
                          (guid, t0, t1)).fetchall()
        got = {s: n for s, n in rows if s in SPELLS}
        sp = SPEC[spec]
        ids = sorted(set(got) | set(refrate[sp]))
        parts = []
        for s in ids:
            r = refrate[sp].get(s)
            rtxt = f"{sum(r) / nref[sp]:.2f}" if r else "-"
            parts.append(f"{SPELLS.get(s, s)} {got.get(s, 0)} = {got.get(s, 0) / mins:.2f}/min (ref {rtxt}/min/player)")
        print(f"  {name:14s} {sp:22s} " + ("; ".join(parts) if parts else "none"))
    # Power Infusion recipients and their damage inside vs before the buff
    pis = db.execute("SELECT e.guid, e.t, json_extract(e.payload, '$.target') FROM event e WHERE e.subsystem = 'Combat' "
                     "AND e.feature = 'rotation' AND e.type = 'cast_verified' AND json_extract(e.payload, '$.spell') = 10060 "
                     "AND e.t BETWEEN ? AND ? ORDER BY e.t", (t0, t1)).fetchall()
    names = {g: n for g, n, _ in players}
    byname = {n: g for g, n, _ in players}
    for caster, t, target in pis:
        tg = byname.get(target)
        def dps(a, b):
            if tg is None:
                return float("nan")
            amt = db.execute("SELECT coalesce(sum(json_extract(payload, '$.amount')), 0) FROM event WHERE guid = ? AND "
                             "subsystem = 'Combat' AND feature = 'damage' AND type = 'done' AND t >= ? AND t < ?",
                             (tg, a, b)).fetchone()[0]
            return amt / ((b - a) / 1000)
        inside, before = dps(t, min(t + PI_MS, t1)), dps(max(t - 30000, t0), t)
        others = sorted(((db.execute("SELECT coalesce(sum(json_extract(payload, '$.amount')), 0) FROM event WHERE guid = ? AND "
                                     "subsystem = 'Combat' AND feature = 'damage' AND type = 'done' AND t >= ? AND t < ?",
                                     (g, max(t - 30000, t0), t)).fetchone()[0], n) for g, n, s in players), reverse=True)[:3]
        print(f"  PI {names.get(caster)} -> {target} at {(t - t0) / 1000:.0f} s: target dps {before:,.0f} in the 30 s before, "
              f"{inside:,.0f} inside the 15 s buff ({inside / before if before else float('nan'):.2f}x); top 3 damage in the "
              f"30 s before: " + ", ".join(f"{n} {a / 30:,.0f}" for a, n in others))
