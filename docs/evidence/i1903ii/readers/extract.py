"""extract.py: every closed capacity decision of party run 1 (+20, +24) and of the six archives of ../i1903fi, any key level, as one fight in /home/accoleon/wowmidnight-runtime/evidence/i1903ii/work/scratch/g_<set>.pkl. Seconds from the decision's first
creature fighting. d / o the decide and outcome rows; level; role {name: t|h|d}; taken [(s, name, creature, entry, spell, health lost with the overkill, absorbed, health after, max, killed, before absorbs)];
heals [(s, healer, target, effective)]; life {creature: [first s, last s, entry, damage taken, killed]}; deaths [(s, name)]; rows {entry: (tank, others)} the learned damage a second in force."""
import json, pickle, sqlite3, sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "i1903eu"))
SETS = {"p4": ("p4.sqlite",(3,)), "p5": ("p5.sqlite",(2,)), "hs": ("hs.sqlite",(3,)), "hr3": ("hr3.sqlite",(9,)), "hn": ("hn.sqlite",(3,5)), "hl": ("hl.sqlite",(6,)), "hc": ("hc.sqlite",(3,4,5)), "hu": ("hu.sqlite",(4,5)), "hx": ("hx.sqlite",(6,8)), "ib": ("ib.sqlite",(3,4)), "ie": ("ie.sqlite",(3,)), "ia": ("ia.sqlite",(3,)), "ii": ("ii.sqlite",(5,))}


def one(key):
    path, runs = SETS[key]
    c = sqlite3.connect(f"file:/home/accoleon/wowmidnight-runtime/evidence/i1903ii/work/arc/{path}?mode=ro", uri=True)
    out = []; P = {}; learned = {}
    for r in runs:
        for t, p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and ((feature='pull' and type='capacity') or (feature='run' and type='keystone')) order by id", (r,)):
            p = json.loads(p); g = p.get("group")
            if not g: continue
            x = P.setdefault((key, r, g), dict(start=None, level=None, rows=[]))
            if p.get("result") == "running" and x["start"] is None: x["start"], x["level"] = t, p.get("level")
            if p.get("result") == "incoming": learned[r, p["key_level"], p["entry"]] = (p["row_tank_dps"], p["row_other_dps"], p.get("row_other_spike"), p.get("row_other_drop"), p.get("row_spike_fights"), p.get("other_drop"))
            if p.get("result") == "decide": p["_rows"] = {e: v for (a, k, e), v in learned.items() if a == r and k == p["key_level"]}
            x["rows"].append((t, p))
    byrun = {}
    for r in runs:
        byrun[r] = {n: int(g.rsplit("-", 1)[1], 16) for n, g in c.execute("select distinct json_extract(payload,'$.target'),json_extract(payload,'$.target_guid') from event where run_id=? and subsystem='Combat' and feature='heal' and type='done' and json_extract(payload,'$.target_guid') like 'Player%'", (r,))}
    for k, v in P.items():
        if not v["start"]: continue
        dec = {}
        for t, p in v["rows"]:
            if p.get("result") == "decide": dec[p["seq"]] = p
            if p.get("result") != "outcome" or p["seq"] not in dec: continue
            t0 = t - int(p["fight_s"] * 1000); d = dec[p["seq"]]; role = {m.split(":")[0]: m.split(":")[1] for m in d["members"].split()}
            f = dict(key=k, level=v["level"], tkey=(t0 - v["start"]) / 1000, d=d, o=p, rows=d["_rows"], role=role, taken=[], heals=[], deaths=[], life={}, done=[], hp=[])
            def seen(u, s, e, amount=0, dead=False):
                a = f["life"].setdefault(u, [s, s, e, 0, False]); a[0] = min(a[0], s); a[1] = max(a[1], s); a[3] += amount; a[4] |= dead
            for n in role:
                g = byrun[k[1]].get(n)
                if g is None: continue
                for tt, ty, fe, pl in c.execute("select t,type,feature,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature in ('damage','heal') and type in ('taken','done')", (g, t0 - 12000, t + 1500)):
                    s = (tt - t0) / 1000; q = json.loads(pl)
                    if fe == "heal" and q.get("target") in role and q.get("target_max_hp"): f["hp"].append((s, q["target"], q["target_hp"], q["target_max_hp"]))
                    if fe == "heal": 
                        if q["target"] in role and q["effective"]: f["heals"].append((s, n, q["target"], q["effective"]))
                    elif ty == "taken":
                        u = q.get("source_guid") or ""
                        f["taken"].append((s, n, u, q["source_entry"], q["spell"], q["health_removed"] + q.get("overkill", 0), q.get("absorbed", 0), q["hp"], q["max_hp"], bool(q.get("killed")), q["damage"]))
                        if q.get("killed"): f["deaths"].append((s, n))
                        if u.startswith(("Creature", "Vehicle")): seen(u, s, q["source_entry"])
                    elif (q.get("target_guid") or "").startswith(("Creature", "Vehicle")): seen(q["target_guid"], s, q["target_entry"], q.get("amount", 0), bool(q.get("killed"))); f["done"].append((s, n, q["target_guid"], q["target_entry"], q.get("amount", 0)))
            f["taken"].sort(); f["heals"].sort(); f["deaths"].sort(); out.append(f)
    pickle.dump(out, open(f"/home/accoleon/wowmidnight-runtime/evidence/i1903ii/work/scratch/g_{key}.pkl", "wb"))
    return key, len(out), {l: sum(f["level"] == l for f in out) for l in {f["level"] for f in out}}


if __name__ == "__main__":
    with ProcessPoolExecutor(5) as ex:
        for x in ex.map(one, SETS): print(*x, flush=True)
