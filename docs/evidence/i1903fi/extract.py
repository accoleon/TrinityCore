"""extract.py: every closed capacity decision of the +24 parties of six archives as one fight, /tmp/fi/g_<set>.pkl. Per fight: d / o the decide and
outcome rows, role {name: t|h|d}, taken [(s, name, entry, spell, health removed, absorbed, staggered, hp after, max hp)], heals [(s, healer, target,
spell, effective, overheal)], life {creature: (first s, last s, entry)}, deaths [(name, s)], casts [(s, name, spell)], stops [(s, result)] of enemy casts."""
import collections, json, pickle, sqlite3, sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "i1903eu"))
SETS = {"dd": ("i1903dd/bots-events-final.sqlite.zst", (3, 5)), "df": ("i1903df/bots-events-final.sqlite.zst", (2, 3)), "dn": ("i1903dn/bots-events-final.sqlite.zst", (3,)),
        "de": ("i1903de/bots-events-final.sqlite.zst", (4, 5, 7)), "dg": ("i1903dg/bots-events-final.sqlite.zst", (2, 3, 5, 6)), "dj": ("i1903dj/bots-events-final-w5.sqlite.zst", (4, 5, 6, 8, 9))}


def one(key):
    import pack_lib as L
    path, runs = SETS[key]; o = L.mpc.Ours(str(L.RT / "evidence" / path)); c = o.con; out = []
    P = {}
    for r in runs:
        for t, p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and ((feature='pull' and type='capacity') or (feature='run' and type='keystone')) order by id", (r,)):
            p = json.loads(p); g = p.get("group")
            if not g: continue
            x = P.setdefault((key, r, g), dict(start=None, level=None, rows=[]))
            if p.get("result") == "running" and x["start"] is None: x["start"], x["level"] = t, p.get("level")
            x["rows"].append((t, p))
    name = {n: g for g, n in c.execute("select guid,name from bot")}
    for k, v in P.items():
        if not v["start"] or v["level"] != 24: continue
        dec = {}
        for t, p in v["rows"]:
            if p.get("result") == "decide": dec[p["seq"]] = p
            if p.get("result") != "outcome" or p["seq"] not in dec: continue
            t0 = t - int(p["fight_s"] * 1000); d = dec[p["seq"]]; role = {m.split(":")[0]: m.split(":")[1] for m in d["members"].split()}
            f = dict(key=k, tkey=(t0 - v["start"]) / 1000, d=d, o=p, role=role, taken=[], heals=[], casts=[], deaths=[], life={})
            for n in role:
                g = name.get(n)
                if g is None: continue
                for tt, ty, fe, pl in c.execute("select t,type,feature,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature in ('damage','heal','rotation','cooldown')", (g, t0, t + 1500)):
                    s = (tt - t0) / 1000
                    if fe == "damage" and ty == "taken":
                        q = json.loads(pl); f["taken"].append((s, n, q["source_entry"], q["spell"], q["health_removed"], q.get("absorbed", 0), q.get("staggered", 0), q["hp"], q["max_hp"]))
                        if q.get("killed"): f["deaths"].append((n, s))
                    elif fe == "damage" and ty == "done":
                        q = json.loads(pl); e = q.get("target_entry"); tg = q.get("target_guid")
                        if e and tg:
                            a = f["life"].get(tg); f["life"][tg] = (min(a[0], s), max(a[1], s), e, a[3] + q.get("amount", 0)) if a else (s, s, e, q.get("amount", 0))
                    elif fe == "heal" and ty == "done":
                        q = json.loads(pl)
                        if q["target"] in role: f["heals"].append((s, n, q["target"], q["spell"], q["effective"], q.get("overheal", 0)))
                    elif ty == "cast_verified" or fe == "cooldown" and ty == "cast":
                        f["casts"].append((s, n, json.loads(pl).get("spell")))
            out.append(f)
    pickle.dump(out, open(f"/tmp/fi/g_{key}.pkl", "wb"))
    return key, len(out)


if __name__ == "__main__":
    with ProcessPoolExecutor(6) as ex:
        for x in ex.map(one, SETS): print(*x)
