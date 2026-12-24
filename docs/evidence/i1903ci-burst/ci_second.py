#!/usr/bin/env python3
"""Every Spirit of Hunger that joins a fight after the second gather's own one, per key: second of the key, spawn, the members nearest to it as
it is woken and their walk.   usage: ci_second.py LABEL=DB:RUN ... [--until S]"""
import json, math, sqlite3, sys
SPAWNS = {11000593: (4248.94, -5165.72), 11000625: (4119.86, -5124.18), 11000518: (4253.9, -5072.6)}
WALK = [(4166.99, -5071.39), (4162.1, -5090.8), (4161.4, -5116.5), (4167.6, -5133.2), (4194.3, -5151.5)]    # 11000565, path 24585501
SPIRIT = "(select id from unit where name='Spirit of Hunger')"
def seg(p, a, b):
    d = (b[0] - a[0], b[1] - a[1]); u = max(0, min(1, ((p[0] - a[0]) * d[0] + (p[1] - a[1]) * d[1]) / (d[0] ** 2 + d[1] ** 2)))
    return math.dist(p, (a[0] + u * d[0], a[1] + u * d[1]))
def spawn(p):
    for s, at in SPAWNS.items():
        if math.dist(p, at) < 4: return str(s)
    return "11000565 (patrol)" if min(seg(p, a, b) for a, b in zip(WALK, WALK[1:])) < 5 else "other"
until = 420; args = sys.argv[1:]
if "--until" in args: i = args.index("--until"); until = int(args[i + 1]); del args[i:i + 2]
for arg in args:
    lab, rest = arg.split("=", 1); db, run = rest.rsplit(":", 1); run = int(run); print("==", lab)
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); q = lambda s, *x: c.execute(s, x).fetchall(); nm = dict(q("select guid,name from bot"))
    for inst, s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party", run):
        key = nm[q("select guid from member_sample where run_id=? and instance_id=? limit 1", run, inst)[0][0]][-2:]
        cb = q(f"select begin_ms,begin_x,begin_y,end_ms from creature_combat where run_id=? and instance_id=? and unit in {SPIRIT} and begin_ms between ? and ? order by 1", run, inst, s0, s0 + until * 1000)
        own = [r for r in cb if spawn(r[1:3]) == "11000625"]
        print("  ", key, "own Spirit " + (f"{(own[0][0] - s0) / 1000:.0f}-{(own[0][3] - s0) / 1000:.0f}" if own and own[0][3] else "alive or none"), end=" ")
        for b, x, y, e in cb:
            if spawn((x, y)) == "11000625": continue
            near = sorted((round(math.dist((px, py), (x, y)), 1), nm[g]) for g, px, py in q("select guid,x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and t between ? and ? group by guid", run, inst, b - 1500, b - 1))
            fights = bool(own and own[0][0] <= b and (not own[0][3] or b <= own[0][3]))
            print(f"| {(b - s0) / 1000:.0f}s {spawn((x, y))}{' DURING the own one' if fights else ''} nearest {near[:2]}", end=" ")
        print()
