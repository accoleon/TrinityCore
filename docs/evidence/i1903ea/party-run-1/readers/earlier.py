#!/usr/bin/env python3
"""earlier.py LEVEL DB[:RUN,...] ...: one line per archive run: parties of the level, and over them the seconds from the key start to The
Hoardmonger's first pull, deaths and wipes before it, its kills, the later bosses, forces at the end of the recording. DB may be .zst."""
import sys, sqlite3, json, collections, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib"); import zstcache
RT = Path("/home/accoleon/wowmidnight-runtime"); LV = int(sys.argv[1])
m = lambda v: "-" if not v else "%.0f (%.0f-%.0f)" % (st.median(v), min(v), max(v))
print("| archive:run | build | parties | recorded s | Hoardmonger pulled: parties, s | deaths before / party | parties wiped before | first death s | Hoardmonger killed | Sentinel pulled/killed | Nalorakk pulled/killed | forces |\n|" + "---|" * 12)
for a in sys.argv[2:]:
    p, _, runs = a.partition(":"); q = Path(p); q = zstcache.materialize(q, RT) if p.endswith(".zst") else q
    c = sqlite3.connect(f"file:{q}?mode=ro", uri=True); build = dict(c.execute("select run_id,build from run"))
    ks = collections.defaultdict(dict)
    for r, t, g, pl in c.execute("select run_id,t,guid,payload from event where feature='run' and type='keystone' and json_extract(payload,'$.result')='running'"):
        d = json.loads(pl)
        if d["level"] == LV: ks[r].setdefault((d["group"], d.get("instance_id")), t)
    names = dict(c.execute("select guid,name from bot"))
    for r in sorted(ks):
        if runs and str(r) not in runs.split(","): continue
        end = c.execute("select max(t) from event where run_id=?", (r,)).fetchone()[0]; H, De, Wi, Fd, F, Dur = [], [], 0, [], [], []; k = collections.Counter()
        ds = [(t, json.loads(p).get("map"), names.get(g, "")[-2:]) for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='death' and type='died'", (r,))]
        gs = {}
        for g, pl in c.execute("select guid,payload from event where run_id=? and feature='run' and type='keystone' and json_extract(payload,'$.result')='running'", (r,)):
            d = json.loads(pl); gs[(d["group"], d.get("instance_id"))] = names[g][-2:]
        wi = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event where run_id=? and feature='wipe' and type='wipe'", (r,))]
        for (grp, inst), t0 in ks[r].items():
            en = c.execute("select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (r, inst, t0)).fetchall()
            h = next((e[1] for e in en if "Hoardmonger" in e[0]), None); stop = h or end; s = gs[(grp, inst)]; Dur.append((end - t0) / 1000)
            if h: H.append((h - t0) / 1000)
            mine = sorted(t for t, mp, x in ds if x == s and t0 <= t <= stop); De.append(len(mine)); Fd += [(mine[0] - t0) / 1000] if mine else []
            Wi += any(t0 <= t <= stop and d.get("group") == grp and d.get("result") == "detected" for t, d in wi)
            for nm in ("Hoardmonger", "Sentinel", "Nalorakk"):
                k[nm] += any(nm in e[0] for e in en); k[nm + "k"] += any(nm in e[0] and e[3] == "kill" for e in en)
            f = [json.loads(p)["forces"] for p, in c.execute("select payload from event where run_id=? and feature='run' and type='keystone_forces' and json_extract(payload,'$.instance_id')=?", (r, inst))]; F += f[-1:]
        n = len(ks[r]); print(f"| {q.parent.name if 'cache' not in str(q) else Path(p).parent.name}:{r} | {(build.get(r) or '')[:11]} | {n} | {m(Dur)} | {len(H)}, {m(H)} | {st.mean(De):.1f} | {Wi} | {m(Fd)} | {k['Hoardmongerk']} | {k['Sentinel']}/{k['Sentinelk']} | {k['Nalorakk']}/{k['Nalorakkk']} | {m(F)} |")
