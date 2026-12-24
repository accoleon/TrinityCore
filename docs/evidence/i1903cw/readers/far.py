#!/usr/bin/env python3
"""Members over YD yards from their living tank for SECONDS or longer while creatures fight the party.

usage: far.py ARCHIVE UNTIL_S [YD] [SECONDS]
"""
import sqlite3, sys

db, until = sys.argv[1], int(sys.argv[2])
far_yd = float(sys.argv[3]) if len(sys.argv) > 3 else 40.0
least = float(sys.argv[4]) if len(sys.argv) > 4 else 10.0
SPEC = {250: "tank", 65: "Holy", 71: "Arms", 262: "Ele", 261: "Sub"}
q = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
run = q.execute("select max(run_id) from member_sample").fetchone()[0]
total = 0
for kid, inst, start in q.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id", (run,)).fetchall():
    members = dict(q.execute("select guid,spec from keystone_member where keystone_run=?", (kid,)))
    fights = [((b - start) / 1000, ((e or start + until * 1000) - start) / 1000) for b, e in q.execute(
        "select begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?", (run, inst, start + until * 1000))]
    seconds = {}
    for t, guid, x, y, hp in q.execute("select t,guid,x,y,hp from member_sample where run_id=? and instance_id=? and t between ? and ?",
                                       (run, inst, start, start + until * 1000)):
        if guid in members:
            seconds.setdefault(round((t - start) / 1000), {})[members[guid]] = (x / 100, y / 100, hp)
    out = []
    for spec in SPEC:
        if spec == 250:
            continue
        since, last, most, where = None, None, 0, None
        for sec in sorted(seconds) + [10**9]:
            s = seconds.get(sec, {})
            here, tank = s.get(spec), s.get(250)
            yd = ((here[0] - tank[0]) ** 2 + (here[1] - tank[1]) ** 2) ** 0.5 if here and tank and here[2] > 0 and tank[2] > 0 else 0
            if yd > far_yd and any(b <= sec <= e for b, e in fights):
                if since is None:
                    since, most, where = sec, 0, (here[:2], tank[:2])
                most, last = max(most, yd), sec
            elif since is not None:
                if last - since >= least:
                    out.append((since, last, SPEC[spec], round(most), [round(v) for p in where for v in p]))
                since = None
    total += len(out)
    print("key", kid, "none" if not out else "")
    for since, last, spec, most, where in sorted(out):
        print(f"   {since:4d}-{last:4d} s {spec:5s} up to {most:3d} yd  member {where[0]},{where[1]} tank {where[2]},{where[3]}")
print("spans", total)
