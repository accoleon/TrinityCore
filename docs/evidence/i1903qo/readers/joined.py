"""Creatures other than the Sentinel and its summons that hit members during a +24 Sentinel pull, by 30 s: hits, damage, and the damage the
party did to them.  joined.py TMPDIR"""
import json, sqlite3, sys, collections
T = sys.argv[1]
for f, run in (("qf", 2), ("po", 2), ("no", 3)):
    db = sqlite3.connect(f"file:{T}/{f}.sqlite?mode=ro", uri=True)
    for eid, inst, op, end in db.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3208 and instance_id>4 order by opened_ms", (run,)).fetchall():
        gs = [g for g, in db.execute("select guid from encounter_player where encounter=?", (eid,))]
        q = "select t,type,payload from event where run_id=? and t between ? and ? and guid in (%s) and subsystem='Combat' and feature='damage'" % ",".join(map(str, gs))
        inn, out = collections.Counter(), collections.Counter()
        for t, ty, p in db.execute(q, (run, op, end)):
            d = json.loads(p); b = int((t - op) / 30000) * 30
            if ty == "taken": inn[(d["source_entry"], d["source"], b)] += d["damage"] + d["absorbed"]
            elif d.get("target_entry"): out[(d["target_entry"], d.get("target"), b)] += d.get("amount", 0)
        print(f"#### {f} enc {eid} inst {inst} {(end - op) / 1000:.0f} s")
        for lab, c in (("taken from", inn), ("done to", out)):
            for k in sorted({x[:2] for x in c}, key=str):
                if k[0]: print(f"  {lab} {k[0]} {k[1]}: " + " ".join(f"{b}:{v / 1e6:.1f}M" for (e, n, b), v in sorted(c.items(), key=lambda z: z[0][2]) if (e, n) == k))
