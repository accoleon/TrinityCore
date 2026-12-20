#!/usr/bin/env python3
"""The reference route of Den of Nalorakk (raider.io 26582959 / Warcraft Logs Rq8vjW6TXLaMwYPA#1) on our spawns.

Inputs: ref-units.jsonl (wcl_positions.py: per enemy unit its entry, first damage taken with the unit's own position,
death time) and spawns-2825.tsv (world.creature of map 2825). Warcraft Logs x,y are game (y, x) with x negated:
game_x = wcl_y / 100, game_y = -wcl_x / 100.

1. Pulls: units in first-hit order; a pull ends when every unit of it is dead before the next first hit.
2. Pairing: each reference unit to the nearest unpaired spawn of its entry (any spawn difficulty holding 8/23), within
   MAX_YD, globally nearest pairs first. The Berry Bush Keen-Eyed Striker (245752) stands in for 241816.
Output (--json): pulls [{n, start_s, end_s, units:[{entry,name,first_s,death_s,x,y,spawn,yd}]}] and the spawns the
reference never hit; text: one line per pull."""
import csv, json, math, sys
from pathlib import Path

MAX_YD = 60.0
ALIAS = {241816: (241816, 245752)}
BOSSES = {241812: "The Hoardmonger", 244100: "Sentinel of Winter", 246404: "Nalorakk"}


def load(units_path, spawns_path):
    units = [json.loads(l) for l in open(units_path)]
    spawns = [s for s in csv.DictReader(open(spawns_path), delimiter="\t")
              if set(s["spawnDifficulties"].split(",")) & {"8", "23"}]
    return units, spawns


def game_xy(u):
    if not u["pos"]:
        return None
    _, wx, wy = u["pos"][0]
    return wy, -wx


def pulls_of(units, paired):
    """Pulls of the spawned units (paired to a spawn, or a boss): a pull ends when every unit of it died before the next
    first hit. A summoned unit (unpaired) joins the pull it was hit in and never extends it."""
    out, cur, end = [], [], -1.0
    for u in sorted(units, key=lambda u: u["first_s"]):
        own = id(u) in paired or u["entry"] in BOSSES
        if cur and own and u["first_s"] > end:
            out.append(cur)
            cur, end = [], -1.0
        cur.append(u)
        if own:
            end = max(end, u.get("death_s") or u["first_s"])
    if cur:
        out.append(cur)
    return out


def pair(units, spawns):
    cands = []
    for i, u in enumerate(units):
        p = game_xy(u)
        if not p:
            continue
        ents = ALIAS.get(u["entry"], (u["entry"],))
        for j, s in enumerate(spawns):
            if int(s["id"]) in ents:
                d = math.hypot(float(s["x"]) - p[0], float(s["y"]) - p[1])
                if d <= MAX_YD:
                    cands.append((d, i, j))
    cands.sort()
    ui, sj = {}, set()
    for d, i, j in cands:
        if i in ui or j in sj:
            continue
        ui[i] = (j, d)
        sj.add(j)
    return ui, sj


def main():
    units, spawns = load(sys.argv[1], sys.argv[2])
    as_json = "--json" in sys.argv
    ui, sj = pair(units, spawns)
    idx = {id(u): i for i, u in enumerate(units)}
    doc = dict(pulls=[], unpaired_units=[], unhit_spawns=[])
    paired = {id(units[i]) for i in ui}
    for n, pull in enumerate(pulls_of(units, paired), 1):
        rows = []
        for u in pull:
            i = idx[id(u)]
            p = game_xy(u)
            r = dict(entry=u["entry"], name=u["name"], first_s=u["first_s"], death_s=u.get("death_s"),
                     x=round(p[0], 1) if p else None, y=round(p[1], 1) if p else None)
            if i in ui:
                j, d = ui[i]
                r.update(spawn=int(spawns[j]["guid"]), yd=round(d, 1))
            else:
                doc["unpaired_units"].append(r)
            rows.append(r)
        doc["pulls"].append(dict(n=n, start_s=pull[0]["first_s"], end_s=max((u.get("death_s") or 0) for u in pull), units=rows))
    for j, s in enumerate(spawns):
        if j not in sj:
            doc["unhit_spawns"].append(dict(spawn=int(s["guid"]), entry=int(s["id"]), name=s["name"], x=float(s["x"]), y=float(s["y"]), grp=int(s["grp"])))
    if as_json:
        print(json.dumps(doc, indent=1))
        return
    for p in doc["pulls"]:
        names = {}
        for r in p["units"]:
            names[r["name"]] = names.get(r["name"], 0) + 1
        sp = [r["spawn"] for r in p["units"] if "spawn" in r]
        print(f'pull {p["n"]:>2} {p["start_s"]:7.1f}-{p["end_s"]:7.1f}s  {len(p["units"]):>2} units {len(sp):>2} paired  '
              + ", ".join(f"{k} x{v}" for k, v in sorted(names.items())))
    print("unpaired reference units:", len(doc["unpaired_units"]))
    for r in doc["unpaired_units"]:
        print("  ", r)
    print("spawns never hit:", len(doc["unhit_spawns"]))


if __name__ == "__main__":
    main()
