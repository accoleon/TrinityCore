#!/usr/bin/env python3
"""Per-pull table and spec damage-gap ranking from `telemetry <slice> encounter <id> --wcl --top 0 --json` files.

usage: pulls.py attemptN-encounter-M.json [...]
Prints, per pull: kill time, raid DPS vs the sum of each player's same-spec reference DPS, each spec's vs_ref,
healer HPS vs_ref, deaths with the killing ability. Then the damage gap per spec over every pull given:
(ref_dps - dps) summed over the spec's damage-dealing seats (dps and tank roles), mean per pull, and for the
top 5 specs the spells whose share falls short of the reference share or that the reference casts and we never do.
"""
import json
import sys
from collections import defaultdict


def load(path):
    with open(path) as f:
        return json.load(f)


def main(paths):
    gap = defaultdict(lambda: {"gap": 0.0, "seats": 0, "pulls": set(), "dps": [], "ref": []})
    spells_by_spec = defaultdict(lambda: defaultdict(lambda: {"amount": 0, "casts": 0}))
    total_by_spec = defaultdict(int)
    ref_spells = {}
    for path in paths:
        d = load(path)
        e = d["encounter"]
        print(f"== {path}: encounter {e['id']} {e['name']} ({e['encounter_id']}) {e['result']} {e['duration_s']:.1f} s")
        dmg = d["damage"]
        raid = sum(r["dps"] for r in dmg)
        ref = sum(r["ref_dps"] or 0 for r in dmg)
        print(f"   raid dps {raid:,.0f} vs same-spec reference sum {ref:,.0f} = {raid / ref:.2f}")
        specs = defaultdict(list)
        for r in dmg:
            specs[(r["spec"], r["role"])].append(r)
        print("   spec                     role    seats  dps_each            ref_dps  vs_ref")
        for (spec, role), rows in sorted(specs.items(), key=lambda kv: -sum(x["vs_ref"] or 0 for x in kv[1]) / len(kv[1])):
            print(f"   {spec:24s} {role:6s} {len(rows):5d}  {','.join(str(x['dps']) for x in rows):18s} {rows[0]['ref_dps'] or 0:8.0f}  "
                  + ",".join(f"{x['vs_ref']:.2f}" if x["vs_ref"] is not None else "-" for x in rows))
            if role == "healer":
                continue
            g = gap[spec]
            for x in rows:
                if x["ref_dps"]:
                    g["gap"] += x["ref_dps"] - x["dps"]
                    g["seats"] += 1
                    g["dps"].append(x["dps"])
                    g["ref"].append(x["ref_dps"])
                    total_by_spec[spec] += x["amount"]
            g["pulls"].add(e["id"])
        print("   healers: " + "; ".join(f"{h['player']} {h['spec']} {h['hps']:,.0f} hps vs_ref {h['vs_ref']:.2f}"
                                       for h in d["healing"] if h["role"] == "healer"))
        print("   deaths: " + ("; ".join(f"{x['t']} {x['player']} {x['ability']} ({x['spell']}) by {x['killer']}" for x in d["deaths"]) or "none"))
        names = {(r["player"]): r["spec"] for r in dmg}
        for s in d["spells"]:
            if s["kind"] != "damage" or s["player"] not in names:
                continue
            spec = names[s["player"]]
            cell = spells_by_spec[spec][(s["spell"], s["name"])]
            cell["amount"] += s["amount"]
            cell["casts"] += s["casts"] or 0
            cell.setdefault("ref_share", s.get("ref_share"))
            cell.setdefault("ref_used", s.get("ref_used"))
        for spec, r in d["reference"]["damage"].items():
            ref_spells.setdefault(spec, {}).update(r.get("spells", {}))
    pulls = len(paths)
    print(f"\n== damage gap per spec over {pulls} pulls: sum over seat-pulls of (ref_dps - dps); per_pull = that / pulls")
    ranked = sorted(gap.items(), key=lambda kv: -kv[1]["gap"])
    print("   rank spec                     seat_pulls  our_dps_med  ref_dps_med  gap_per_pull")
    for i, (spec, g) in enumerate(ranked, 1):
        med = sorted(g["dps"])[len(g["dps"]) // 2]
        rmed = sorted(g["ref"])[len(g["ref"]) // 2]
        print(f"   {i:4d} {spec:24s} {g['seats']:10d}  {med:11,d}  {rmed:11,.0f}  {g['gap'] / pulls:12,.0f}")
    for spec, g in ranked[:5]:
        print(f"\n-- {spec}: our spell share (all pulls) vs reference share / used")
        ours = spells_by_spec[spec]
        tot = total_by_spec[spec] or 1
        seen = set()
        rows = []
        for (sid, name), c in ours.items():
            seen.add(str(sid))
            rs = ref_spells.get(spec, {}).get(str(sid), {})
            rows.append((sid, name, 100.0 * c["amount"] / tot, c["casts"], 100.0 * rs.get("share", 0.0), 100.0 * rs.get("used", 0.0)))
        for sid, rs in ref_spells.get(spec, {}).items():
            if sid not in seen and rs.get("used", 0) >= 0.5:
                rows.append((int(sid), "(never cast)", 0.0, 0, 100.0 * rs.get("share", 0.0), 100.0 * rs.get("used", 0.0)))
        rows.sort(key=lambda r: -max(r[2], r[4]))
        print("   spell     name                               ours%   casts  ref_share%  ref_used%")
        for sid, name, share, casts, rshare, rused in rows[:18]:
            print(f"   {sid:8d}  {name[:34]:34s} {share:6.1f} {casts:7d} {rshare:10.1f} {rused:9.0f}")


if __name__ == "__main__":
    main(sys.argv[1:])
