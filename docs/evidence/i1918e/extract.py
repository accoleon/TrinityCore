"""Copies the death, recovery and pull rows of named archives into one small database.

usage: extract.py OUT ARCHIVE:RUN[,RUN] ...   (ARCHIVE is an evidence set name, e.g. i1903dd)"""
import json, os, sqlite3, sys
from pathlib import Path
sys.path.insert(0, os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight") + "/tools/lib")
import zstcache
ROOT = Path.home() / "wowmidnight-runtime"
KINDS = {("Group", "recovery"), ("Combat", "death"), ("Group", "wipe"), ("Group", "pull"), ("Group", "run"), ("Group", "stuck"),
         ("Group", "gate"), ("Group", "lead")}
TYPES = {("Combat", "rotation", "resurrect"), ("Group", "controller", "battle_res_hold"), ("Combat", "spec", "spec_set")}
SKIP = {("Group", "pull", "candidate")}
out = sqlite3.connect(sys.argv[1])
out.executescript("drop table if exists event; create table event(src text, run integer, t integer, guid integer, name text, sub text, feature text, type text, x real, y real, z real, payload text);")
for spec in sys.argv[2:]:
    src, runs = spec.split(":")
    db = zstcache.materialize(ROOT / "evidence" / src / "bots-events-final.sqlite.zst", ROOT)
    c = sqlite3.connect(f"file:{db}?mode=ro&immutable=1", uri=True)
    names = dict(c.execute("select guid, name from bot"))
    kinds = c.execute("select distinct subsystem, feature, type from event").fetchall() if False else None
    q = " or ".join([f"(subsystem='{a}' and feature='{b}')" for a, b in KINDS] + [f"(subsystem='{a}' and feature='{b}' and type='{d}')" for a, b, d in TYPES])
    n = 0
    for run, t, g, a, b, d, x, y, z, p in c.execute(f"select run_id, t, guid, subsystem, feature, type, x, y, z, payload from event where run_id in ({runs}) and ({q})"):
        if (a, b, d) in SKIP: continue
        out.execute("insert into event values(?,?,?,?,?,?,?,?,?,?,?,?)", (src, run, t, g, names.get(g), a, b, d, x, y, z, p)); n += 1
    out.commit(); print(src, runs, n)
out.execute("create index e on event(src, run, t)"); out.commit()
