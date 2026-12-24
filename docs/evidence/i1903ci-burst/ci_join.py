#!/usr/bin/env python3
"""What went on in the 12 s before a Spirit of Hunger that is no part of the second gather joined: members passing it at the narrower berth, errands,
who it hit first.   usage: ci_join.py LABEL=DB:RUN ..."""
import json, math, sqlite3, sys
for arg in sys.argv[1:]:
    lab, rest = arg.split("=", 1); db, run = rest.rsplit(":", 1); run = int(run); print("==", lab)
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); q = lambda s, *x: c.execute(s, x).fetchall(); nm = dict(q("select guid,name from bot"))
    for inst, s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party", run):
        for b, x, y in q("select begin_ms,begin_x,begin_y from creature_combat where run_id=? and instance_id=? and unit in (select id from unit where name='Spirit of Hunger') and begin_ms between ? and ? order by 1", run, inst, s0 + 100000, s0 + 420000):
            if math.dist((x, y), (4119.86, -5124.18)) < 4: continue
            is593 = math.dist((x, y), (4248.94, -5165.72)) < 4
            nar = sorted({nm[g][:4] for g, p in q("select guid,payload from event where run_id=? and instance_id=? and type='round' and t between ? and ?", run, inst, b - 12000, b) if '"result":"narrow"' in p and ('11000593' in p) == is593})
            err = sorted({nm[g][:4] + ":" + str(json.loads(p).get("use_entry")) for g, p in q("select guid,payload from event where run_id=? and instance_id=? and feature='gate' and type in('use','errand') and t between ? and ?", run, inst, b - 12000, b) if g in nm})
            hit = q("select guid,min(t) from damage_done where run_id=? and instance_id=? and t between ? and ? and target in (select id from unit where name='Spirit of Hunger') group by guid order by 2 limit 1", run, inst, b - 400, b + 400)
            ch = q("select payload from event where run_id=? and instance_id=? and type='chain' and payload like '%\"result\":\"target\"%' and t<=? order by t desc limit 1", run, inst, b)
            tgt = json.loads(ch[0][0]) if ch else {}
            print("  ", nm[q("select guid from member_sample where run_id=? and instance_id=? limit 1", run, inst)[0][0]][-2:], f"{(b - s0) / 1000:.0f}s", "593" if is593 else f"({x:.0f},{y:.0f})", "narrow", nar or "-", "gate", err or "-", "hit within 0.4 s by", nm[hit[0][0]][:4] if hit else "-", "last draw target", tgt.get("spawn_id"), tgt.get("name"))
