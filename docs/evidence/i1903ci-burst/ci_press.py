#!/usr/bin/env python3
"""Seconds from h0 (the Spirit of Hunger's first hit) at which the burst abilities are pressed, first press at or after h0-5 and the last before it,
and Ascendance's wait counted from when its 120 s cooldown was over.   usage: ci_press.py LABEL=DB:RUN ..."""
import json, sqlite3, statistics as st, sys
AB = {"Teth": {121471: "Blades", 185313: "Dance", 280719: "Technique"}, "Goug": {191634: "Stormkeeper", 114050: "Ascendance"}}
for arg in sys.argv[1:]:
    lab, rest = arg.split("=", 1); db, run = rest.rsplit(":", 1); run = int(run); print("==", lab); S = {}
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); q = lambda s, *x: c.execute(s, x).fetchall(); nm = dict(q("select guid,name from bot"))
    for inst, s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party", run):
        h = q("select min(t) from damage_done where run_id=? and instance_id=? and t>? and target in (select id from unit where name='Spirit of Hunger')", run, inst, s0 + 100000)[0][0]
        if not h: continue
        row = []
        for g, in q("select distinct guid from member_sample where run_id=? and instance_id=?", run, inst):
            for spell, name in AB.get(nm[g][:4], {}).items():
                t = [(a - h) / 1000 for a, p in q("select t,payload from event where run_id=? and guid=? and type in('cast_verified','cast_unverified') order by t", run, g) if json.loads(p)["spell"] == spell]
                after = [x for x in t if x >= -5]; before = [x for x in t if x < -5]
                if after: S.setdefault(name, []).append(after[0])
                row.append((name, f"{after[0]:+.0f}" if after else "none", f"{before[-1]:.0f}" if before else "-"))
                if name == "Ascendance" and after: S.setdefault("Asc. after ready", []).append(after[0] - max(before[-1] + 120 if before else -5, -5))
        print("  ", nm[g][-2:], " ".join(f"{n} {a} (before {b})" for n, a, b in sorted(row)))
    print("   median", " ".join(f"{n} {st.median(v):+.1f} n{len(v)}" for n, v in S.items()))
