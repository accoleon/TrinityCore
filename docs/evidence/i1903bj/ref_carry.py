#!/usr/bin/env python3
"""The Hoardmonger's carried packs in the stored Den of Nalorakk runs: per creature of route pull 13 (Earthwhisper Tender,
Thornclaw Gatherer) and 14 (Territorial Matriarch, Curious Yearling) that the party hits from 150 s before the boss pull to
its end, its first hit and death relative to the boss pull, and the party's first hit of the boss. Reads the stored runs
(tools/mplus-ref) and tools/lib/wcl.py (cached $RUNTIME_ROOT/cache/warcraftlogs).

Usage: ref_carry.py [RUN_ID ...]   (default: every stored den-of-nalorakk run, key order)"""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl  # noqa: E402

NAMES = ("Earthwhisper Tender", "Thornclaw Gatherer", "Territorial Matriarch", "Curious Yearling", "The Hoardmonger")
w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
runs = []
for f in sorted((ROOT / "docs/reference/mplus/den-of-nalorakk").glob("*.json")):
    d = json.load(open(f))
    if sys.argv[1:] and str(d["run_id"]) not in sys.argv[1:]:
        continue
    if d.get("wcl", {}).get("status") == "matched":
        runs.append(d)
runs.sort(key=lambda d: d["mythic_level"])


def events(code, fid, dtype, a, b, extra=""):
    out, start = [], a
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) '
             '{ data nextPageTimestamp } } } }' % (code, dtype, fid, start, b, extra))
        e = w.query(q)["reportData"]["report"]["events"]
        out += e["data"]
        start = e.get("nextPageTimestamp")
        if not start:
            return out


for d in runs:
    show = subprocess.run([str(ROOT / "tools/mplus-ref/mplus-ref"), "show", str(d["run_id"])], capture_output=True, text=True).stdout
    m = re.search(r"pull The Hoardmonger: fight ([\d.]+)-([\d.]+) s", show)
    if not m:
        print(f"##### run {d['run_id']} +{d['mythic_level']}: no Hoardmonger pull")
        continue
    bs, be = float(m.group(1)), float(m.group(2))
    code, fid = d["wcl"]["report"], d["wcl"]["fight"]
    rep = w.query('{ reportData { report(code: "%s") { fights { id startTime endTime } masterData { actors { id name type gameID } } } } }' % code)["reportData"]["report"]
    t0 = next(f for f in rep["fights"] if f["id"] == fid)["startTime"]
    actors = {x["id"]: x for x in rep["masterData"]["actors"]}
    a, b = t0 + int((bs - 150) * 1000), t0 + int((be + 2) * 1000)
    dmg = [x for x in events(code, fid, "DamageDone", a, b, ", hostilityType: Friendlies") if x.get("type") == "damage"]
    deaths = [x for x in events(code, fid, "Deaths", a, b, ", hostilityType: Enemies")]
    first, last, died = {}, {}, {}
    for x in dmg:
        t = actors.get(x.get("targetID"))
        if not t or t["name"] not in NAMES:
            continue
        k = (t["name"], x["targetID"], x.get("targetInstance", 0))
        s = (x["timestamp"] - t0) / 1000
        first.setdefault(k, s)
        last[k] = s
    for x in deaths:
        t = actors.get(x.get("targetID"))
        if t and t["name"] in NAMES:
            died[(t["name"], x["targetID"], x.get("targetInstance", 0))] = (x["timestamp"] - t0) / 1000
    boss = min((v for k, v in first.items() if k[0] == "The Hoardmonger"), default=bs)
    print(f"##### run {d['run_id']} +{d['mythic_level']} boss pull {boss:.1f} s (stored fight {bs:.1f}-{be:.1f})")
    print(f"  {'creature':24} {'first hit':>9} {'death':>8}   (s from the boss's first hit)")
    for k in sorted(first, key=lambda k: first[k]):
        if k[0] == "The Hoardmonger":
            continue
        dt = died.get(k)
        if dt is None and last[k] < boss - 60:
            dt = last[k]
        print(f"  {k[0] + ' #' + str(k[2]):24} {first[k] - boss:9.1f} {('%8.1f' % (dt - boss)) if dt is not None else '       -'}")
