#!/usr/bin/env python3
"""Holy Paladin healing against the YrXcwT3CxzbGtPQg#1 reference players, per pull (run from this directory).

Reads <side>-enc<N>-ref-players.json (telemetry encounter N --ref --players --json) and prints, per pull, the kill
time, each Holy Paladin's healing, overheal and damage per second against its reference player, the raid's damage
done, healing done and damage taken against the reference, and the Holy Power spender casts.
"""
import glob
import json
import re

REF = {"Getelsith": ("Paladin-Holy 2", 38.7, 2.7), "Vlishougels": ("Paladin-Holy 1", 21.4, 17.7)}
REF_RAID = {"dps": 2042.5, "hps": 419.8, "dtps": 421.1}
SPENDERS = {85222: "LoD", 156322: "EF", 85673: "WoG", 415091: "SotR", 20473: "HS"}
BAND = (156.1, 195.2)


def side_key(path):
    m = re.match(r"(\w+?)-enc(\d+)-", path)
    return (m.group(1), int(m.group(2)))


rows = []
for path in sorted(glob.glob("*-enc*-ref-players.json"), key=side_key):
    side, enc = side_key(path)
    d = json.load(open(path))
    dur = d["encounter"]["duration_s"]
    size = d["encounter"]["group_size"]
    raid_dps = sum(r["amount"] for r in d["damage"]) / dur / 1000
    raid_hps = sum(r["amount"] for r in d["healing"]) / dur / 1000
    raid_dtps = sum(r["amount"] + (r.get("absorbed") or 0) for r in d["taken"]) / dur / 1000
    targets = len(d["targets"])
    band = "in band" if BAND[0] <= dur <= BAND[1] else "OUT of band"
    print(f"== {side} encounter {enc}: {dur:.1f} s ({band}), {size} players, {targets} targets, deaths {len(d['deaths'])}")
    print(f"   raid dps {raid_dps:.1f} ({raid_dps / REF_RAID['dps']:.2f})  hps {raid_hps:.1f} ({raid_hps / REF_RAID['hps']:.2f})"
          f"  dtps {raid_dtps:.1f} ({raid_dtps / REF_RAID['dtps']:.2f})")
    for base, (label, ref_hps, ref_dps) in REF.items():
        heal = next((r for r in d["healing"] if r["player"].startswith(base)), None)
        dmg = next((r for r in d["damage"] if r["player"].startswith(base)), None)
        if not heal:
            continue
        hps = heal["hps"] / 1000
        dps = (dmg["dps"] / 1000) if dmg else 0.0
        casts = {}
        for s in d["spells"]:
            if s["player"] == heal["player"] and s["spell"] in SPENDERS and s.get("casts"):
                casts[SPENDERS[s["spell"]]] = casts.get(SPENDERS[s["spell"]], 0) + s["casts"]
        hs_heal = sum(s["hits"] for s in d["spells"] if s["player"] == heal["player"] and s["spell"] == 25914)
        hs_dmg = sum(s["hits"] for s in d["spells"] if s["player"] == heal["player"] and s["spell"] == 25912)
        cast_text = " ".join(f"{k} {v}" for k, v in sorted(casts.items()))
        print(f"   {heal['player']:<13} vs {label}: heal {hps:5.1f} / {ref_hps} k/s = {hps / ref_hps:.2f}"
              f"  overheal {heal['overheal'] or 0:.1f}%  dps {dps:5.1f} / {ref_dps}"
              f"  | casts {cast_text}  Holy Shock heal/damage hits {hs_heal}/{hs_dmg}")
        rows.append((side, enc, base, hps / ref_hps, band))
