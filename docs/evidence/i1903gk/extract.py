#!/usr/bin/env python3
"""extract.py DB RUN: per party the telemetry from its key's start to its first pull of The Hoardmonger, as /tmp/gk/<party>.pkl:
t0, hoard (s), names {guid: Viad..}, ev [(s, guid, "feature/type", x, y, payload)], and the server-wide rows of its instance."""
import sqlite3, sys, json, pickle, collections
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2])
names = dict(c.execute("select guid,name from bot")); K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running": K.setdefault(names[g][-2:], (t, d["instance_id"], d["group"]))
for s, (t0, inst, grp) in sorted(K.items()):
    mem = {g: n[:4] for g, n in names.items() if n[-2:] == s and n[:4] in ("Viad", "Kuko", "Tufl", "Tret", "Saed")}
    h = c.execute("select min(opened_ms) from encounter where run_id=? and instance_id=? and opened_ms>=? and name like '%Hoardmonger%'", (R, inst, t0)).fetchone()[0]
    end = h or c.execute("select max(t) from event where run_id=? and guid=?", (R, min(mem))).fetchone()[0]
    ev = [((t - t0) / 1000, g, f"{f}/{y}", x, yy, json.loads(p)) for t, g, f, y, x, yy, p in c.execute(
        f"select t,guid,feature,type,x,y,payload from event where run_id=? and guid in ({','.join(map(str, mem))}) and t between ? and ? order by t,id", (R, t0 - 30000, end + 3000))]
    for t, f, y, p in c.execute("select t,feature,type,payload from event where run_id=? and guid is null and t between ? and ? order by t,id", (R, t0 - 30000, end + 3000)):
        d = json.loads(p)
        if d.get("instance_id", d.get("instance")) == inst or (d.get("member") or d.get("bot") or d.get("healer") or "??")[-2:] == s or s in str(d.get("why", "")): ev.append(((t - t0) / 1000, None, f"{f}/{y}", None, None, d))
    ev.sort(key=lambda e: e[0]); pickle.dump(dict(s=s, t0=t0, inst=inst, hoard=(end - t0) / 1000, names=mem, ev=ev), open(f"/tmp/gk/{s}.pkl", "wb")); print(s, inst, len(ev), (end - t0) / 1000, flush=True)
