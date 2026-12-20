#!/usr/bin/env python3
"""Den of Nalorakk (map 2825) retail reconstruction from pooled Warcraft Logs Mythic+ runs.

  recon.py fetch [--live] [--debuffs]   per run: fights/masterData, enemy casts (with resources), enemy damage done,
                                       interrupts (the spawn-recon query text, so its cache serves them) and, with
                                       --debuffs, applydebuff events on enemies with resources (enemy positions)
  recon.py dump OUT.json                one compact document of every run's enemy units for the analysis

Positions: Warcraft Logs x/y are hundredths of a yard with world_x = y/100, world_y = -x/100.
Raw responses stay in the Warcraft Logs cache ($RUNTIME_ROOT/cache/warcraftlogs); nothing raw goes in the tree.
"""
import json
import os
import sys
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl as wcllib  # noqa: E402

CACHE = Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs"
HERE = Path(__file__).resolve().parent

# key -> code#fight: the task's per-key logged runs, the two stored references.
TASK_RUNS = """2 d1NM4LWtKX8nfkAP#15
3 BKmLRjCTyhGfntd3#1
4 QN2hGZJcCbpRAjDr#2
5 cnCZBPXW96R3bQ4z#7
6 LAxQXFj92fdaTkz7#2
7 1cDn3VtAzHCmgJGw#4
8 7NHaVnmXq3DzyP4t#3
9 DrWQRX8f2Hktv76Y#23
10 2G3CADVbzPkTR1YM#22
11 VjyrDAmF1vga4ptR#5
12 qhzQHtCr2mpga7fT#1
13 JbjgCnQzK3Bdmw27#4
14 mA2MzHGwb9pFTZKC#1
15 F9KGH1hPvJgz4TDq#2
16 7bgyV9AHT4dYB2vm#6
17 PfMdhJbxkW6TZc79#3
18 WQF7rcwfZVyp1YnP#17
19 dM7pHWa8mqxTt3YF#6
20 h3NJMkq9LdvpRKfw#1
21 VqtQ1w4mBkYLD68A#29
22 KdxzMVGT7PgJZ4LW#4
23 8AfJQyt2FxjqMhZD#1
24 Rq8vjW6TXLaMwYPA#1
25 g1yVTahJpmx7ndZk#33"""


def runs():
    out = [(int(k), *v.split("#")) for k, v in (l.split() for l in TASK_RUNS.splitlines())]
    logs = json.loads((ROOT / "build/spawn-recon/den-of-nalorakk/logs-mythic+.json").read_text())
    have = {c for _, c, _ in out}
    out += [(r["keystone"], r["code"], str(r["fights"][0])) for r in logs["meta"]["reports"] if r["code"] not in have]
    return [(k, c, int(f)) for k, c, f in out]


def events(w, code, fight, data_type, hostility, resources=False, extra=""):
    out, start = [], None
    while True:
        q = ("{ reportData { report(code: \"%s\") { events(fightIDs: [%s], dataType: %s, hostilityType: %s%s%s%s, "
             "limit: 10000) { nextPageTimestamp data } } } }"
             % (code, fight, data_type, hostility, ", includeResources: true" if resources else "", extra,
                ", startTime: %s" % start if start is not None else ""))
        ev = w.query(q)["reportData"]["report"]["events"]
        out += ev["data"]
        if not ev.get("nextPageTimestamp"):
            return out
        start = ev["nextPageTimestamp"]


def meta(w, code, fight):
    return w.query("{ reportData { report(code: \"%s\") { fights(fightIDs: [%s]) { id encounterID difficulty "
                   "keystoneLevel startTime endTime kill gameZone { id } } masterData { actors(type: \"NPC\") "
                   "{ id gameID name petOwner } } } } }" % (code, fight))["reportData"]["report"]


DEBUFF_FILTER = ', filterExpression: "type = \\"applydebuff\\""'


def load(w, code, fight, debuffs):
    rep = {"code": code, "fight": fight, "meta": meta(w, code, fight),
           "casts": events(w, code, fight, "Casts", "Enemies", resources=True),
           "damage": events(w, code, fight, "DamageDone", "Enemies"),
           "interrupts": events(w, code, fight, "Interrupts", "Friendlies")}
    if debuffs:
        rep["debuffs"] = events(w, code, fight, "Debuffs", "Enemies", resources=True, extra=DEBUFF_FILTER)
    return rep


def pos(e):
    return round(e["y"] / 100.0, 1), round(-e["x"] / 100.0, 1)


def units(rep):
    """Per enemy unit (actor, instance): gameID, first combat ts, first position and the positions of its first 3 s,
    death-ish last ts, casts [(t, spell, type, target, hp)]."""
    actors = {a["id"]: a for a in rep["meta"]["masterData"]["actors"]}
    f = rep["meta"]["fights"][0]
    out = {}

    def unit(aid, inst):
        a = actors.get(aid)
        if not a or not a.get("gameID") or a.get("petOwner"):
            return None
        k = "%d.%d" % (aid, inst or 1)
        return out.setdefault(k, {"id": a["gameID"], "name": a["name"], "first": None, "last": None, "pts": [],
                                  "casts": []})

    def seen(u, ts):
        u["first"] = ts if u["first"] is None else min(u["first"], ts)
        u["last"] = ts if u["last"] is None else max(u["last"], ts)

    for e in rep["damage"]:
        u = unit(e.get("sourceID"), e.get("sourceInstance"))
        if u:
            seen(u, e["timestamp"])
    for e in rep["casts"]:
        u = unit(e.get("sourceID"), e.get("sourceInstance"))
        if not u:
            continue
        seen(u, e["timestamp"])
        if "x" in e and e.get("resourceActor", 1) == 1:
            u["pts"].append((e["timestamp"], *pos(e)))
        hp = round(100.0 * e["hitPoints"] / e["maxHitPoints"], 1) if e.get("maxHitPoints") and e.get(
            "resourceActor", 1) == 1 else None
        u["casts"].append((e["timestamp"], e.get("abilityGameID"), e.get("type"), e.get("targetID"), hp))
    for e in rep.get("debuffs", []):
        u = unit(e.get("targetID"), e.get("targetInstance"))
        if not u:
            continue
        seen(u, e["timestamp"])
        if "x" in e and e.get("resourceActor") == 2:
            u["pts"].append((e["timestamp"], *pos(e)))
    for u in out.values():
        u["pts"].sort()
        u["casts"].sort()
        p0 = u["pts"][0] if u["pts"] else None
        u["pos"] = [p0[1], p0[2]] if p0 else None
        u["pos_dt"] = round((p0[0] - u["first"]) / 1000.0, 1) if p0 else None
        u["early"] = [[round((t - u["first"]) / 1000.0, 1), x, y] for t, x, y in u["pts"][:12]]
        u["first"] = round((u["first"] - f["startTime"]) / 1000.0, 2)
        u["last"] = round((u["last"] - f["startTime"]) / 1000.0, 2)
        u["casts"] = [[round((t - f["startTime"]) / 1000.0, 2), s, ty, tg, hp] for t, s, ty, tg, hp in u["casts"]]
        del u["pts"]
    return out


def main(argv):
    cmd = argv[0]
    live = "--live" in argv
    debuffs = "--debuffs" in argv
    only = [a.split("=", 1)[1] for a in argv if a.startswith("--only=")]
    w = wcllib.GuardedWcl(CACHE, offline=not live, reserve=60, wait="--wait" in argv,
                          log=lambda m: print(m, file=sys.stderr))
    if cmd == "fetch":
        for k, code, fight in runs():
            if only and code not in only:
                continue
            try:
                rep = load(w, code, fight, debuffs)
                print("ok", k, code, fight, len(rep["casts"]), len(rep["damage"]), len(rep.get("debuffs", [])),
                      flush=True)
            except wcllib.WclError as ex:
                print("miss", k, code, fight, str(ex)[:120], flush=True)
                if isinstance(ex, wcllib.BudgetExhausted):
                    break
        if live:
            print(w.points_line())
    elif cmd == "dump":
        doc = []
        for k, code, fight in runs():
            for want_debuffs in (True, False):
                try:
                    rep = load(w, code, fight, want_debuffs)
                    break
                except wcllib.WclError:
                    rep = None
            if rep is None:
                continue
            f = rep["meta"]["fights"][0]
            doc.append({"key": k, "code": code, "fight": fight, "debuffs": "debuffs" in rep,
                        "duration": round((f["endTime"] - f["startTime"]) / 1000.0, 1), "units": units(rep)})
            print(k, code, len(doc[-1]["units"]), "debuffs" if doc[-1]["debuffs"] else "", file=sys.stderr)
        Path(argv[1]).write_text(json.dumps(doc))


if __name__ == "__main__":
    main(sys.argv[1:])
