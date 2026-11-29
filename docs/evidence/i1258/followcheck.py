#!/usr/bin/env python3
"""Item 1258: follow-stop leg runs, reach refusals, cut teleports and pick cost per party.

usage: followcheck.py <bots-events.sqlite> <run_id> [t_from_ms] [t_to_ms]

A leg run is consecutive Travel.steer.leg rows of one bot with the same caller (follow_stop or follow_stop_anchor) and
dst within 1 yd of the run's first dst; any other leg row of the bot ends the run.
"""
import json, math, sqlite3, statistics, sys
from collections import defaultdict

db, run = sys.argv[1], int(sys.argv[2])
lo = int(sys.argv[3]) if len(sys.argv) > 3 else 0
hi = int(sys.argv[4]) if len(sys.argv) > 4 else 1 << 62
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = con.execute("SELECT t, guid, feature, type, x, y, z, payload FROM event WHERE run_id=? AND t>=? AND t<=? AND map=33 "
                   "AND ((subsystem='Travel' AND feature='steer' AND type='leg') OR (subsystem='Group' AND feature='follow' "
                   "AND type IN ('stop','unstick'))) ORDER BY guid, t", (run, lo, hi)).fetchall()
t0 = con.execute("SELECT MIN(t) FROM event WHERE run_id=?", (run,)).fetchone()[0]
names = {}
party_of = {}
members_of = defaultdict(set)
runs = defaultdict(list)          # party -> [(guid, len, caller, dst, t_first, party)]
cur = {}
reach = defaultdict(int)          # party -> none rows carrying reach:N
reach_n = defaultdict(int)        # party -> sum of reach:N
tele = defaultdict(list)
tested = defaultdict(list)
paths = defaultdict(list)
none_paths = defaultdict(list)
for t, guid, feat, typ, x, y, z, payload in rows:
    p = json.loads(payload)
    if "group" in p:
        party_of[guid] = p["group"]
        members_of[p["group"]].add(guid)
    if feat == "steer":
        c = p.get("caller")
        d = (p.get("dst_x"), p.get("dst_y"), p.get("dst_z"))
        r = cur.get(guid)
        if r and r[4] != party_of.get(guid, "?"):
            runs[r[4]].append((guid,) + tuple(r))
            r = cur[guid] = None
        if c in ("follow_stop", "follow_stop_anchor") and r and r[1] == c and math.hypot(d[0] - r[2][0], d[1] - r[2][1]) <= 1.0 \
                and abs(d[2] - r[2][2]) <= 1.0:
            r[0] += 1
            continue
        if r:
            runs[r[4]].append((guid,) + tuple(r))
        cur[guid] = [1, c, d, t, party_of.get(guid, "?")] if c in ("follow_stop", "follow_stop_anchor") else None
        continue
    party = p.get("group", party_of.get(guid, "?"))
    if typ == "stop" and p.get("phase") == "none":
        f = dict(kv.split(":") for kv in p.get("fails", "").split(",") if ":" in kv)
        if "reach" in f:
            reach[party] += 1
            reach_n[party] += int(f["reach"])
        if "paths" in p:
            none_paths[party].append(p["paths"])
    elif typ == "stop" and p.get("phase") == "arrived":
        tested[party].append(p.get("tested", 0))
        if "paths" in p:
            paths[party].append(p["paths"])
    elif typ == "unstick" and p.get("mode") == "teleport":
        tele[party].append((guid, (t - t0) / 1000.0, p.get("from_z"), p.get("anchor_z"), p.get("anchor_path_type"),
                            p.get("anchor_path_end_z"), p.get("teleported")))
for guid, r in cur.items():
    if r:
        runs[r[4]].append((guid,) + tuple(r))

parties = sorted(set(members_of))
worst_all = 0
for party in parties:
    bots = members_of[party]
    worst = max((r[1] for r in runs[party]), default=0)
    worst_all = max(worst_all, worst)
    over = [(r[0], r[1], r[2], round(r[3][0], 1), round(r[3][1], 1), round(r[3][2], 1), round((r[4] - t0) / 1000.0, 1))
            for r in runs[party] if r[1] > 20]
    tl, pl = tested[party], paths[party]
    print(f"{party}: bots {sorted(bots)} | longest follow_stop/_anchor leg run {worst} | runs >20: {len(over)} {over}")
    print(f"  none rows with reach: {reach[party]} (reach refusals summed {reach_n[party]}) | mode=teleport rows: {len(tele[party])}")
    for g, ts, fz, az, pt, ez, ok in tele[party]:
        print(f"    teleport guid {g} at +{ts:.1f}s from_z {fz:.1f} -> anchor_z {az:.1f} (dz {az - fz:+.1f}); anchor path type {pt} end_z {ez:.1f}; teleported {ok}")
    if tl:
        print(f"  arrived picks {len(tl)}: tested median {statistics.median(tl)} max {max(tl)}; paths median "
              f"{statistics.median(pl) if pl else '-'} max {max(pl) if pl else '-'} mean {statistics.mean(pl) if pl else 0:.2f}")
    if none_paths[party]:
        print(f"  none rows {len(none_paths[party])}: paths median {statistics.median(none_paths[party])} max {max(none_paths[party])}")
print(f"ALL: longest run {worst_all}; {'PASS' if worst_all <= 20 else 'FAIL'} (no run > 20 legs)")
