"""load.py [DB RUN]: reads a recorded wave into /tmp/gi/<name>.pkl, one dict per party, seconds from the key's start:
tank, healer, members {guid: name}; dmg {creature guid: [entry, spawn, first s, last s, death s or None, [(s, damage taken)]]}; hits [(s, member, creature guid, melee)];
hp {member: [(s, share)]}, mana [(s, share)], pos {member: [(s, x, y)]}, deaths [(s, member)], revived [(s, member)], pulls/capacity/walk/leftover/hold/... rows as (s, dict)."""
import sqlite3, json, sys, collections, pickle, bisect
DB = "/home/accoleon/wowmidnight-runtime/evidence/i1903ea/party-run-1.sqlite"
ROWS = ("pull", "capacity", "walk_plan", "leftover", "healer_hold", "engaged", "kill", "chain", "carry", "route_pull", "patrol_pass", "stand_pack", "secure", "patrol_first", "patrol_first_refused", "open_refused", "skip")


def load(db, run, out, manamax=283920.0):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); names = dict(c.execute("select guid,name from bot")); K = {}
    for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (run,)):
        d = json.loads(p)
        if d["result"] == "running": K.setdefault(d["instance_id"], (t, d["level"], names[g][-2:]))
    P = {}; of = {}
    for inst, (t0, lvl, s) in K.items():
        mem = {g: n for g, n in names.items() if n[-2:] == s and n[:4] in ("Viad", "Kuko", "Tufl", "Tret", "Saed")}
        P[s] = dict(name=s, t0=t0, level=lvl, inst=inst, members=mem, tank=next(g for g, n in mem.items() if n[:4] == "Viad"), healer=next(g for g, n in mem.items() if n[:4] == "Kuko"),
                    dmg={}, hits=[], hp=collections.defaultdict(list), mana=[], pos=collections.defaultdict(list), deaths=[], revived=[], heals=[], **{r: [] for r in ROWS})
        for g in mem: of[g] = P[s]
    byinst = {p["inst"]: p for p in P.values()}
    q = "select t,guid,feature,type,x,y,payload from event where run_id=? and (feature in ('damage','death','pull','posture') or (feature='heal' and type='projection') or (feature='rotation' and type='cast_verified') or type='enemy_heal' or (feature='recovery' and type in ('start','resume')) or (feature='spacing' and type='posture') or type='wipe') order by t,id"
    for t, g, f, ty, x, y, js in c.execute(q, (run,)):
        if ty == "enemy_heal":
            d = json.loads(js); p = byinst.get(d.get("instance_id"))
            if p: p["heals"].append(((t - p["t0"]) / 1000, d["target_entry"], d["gain"]))
            continue
        p = of.get(g)
        if not p or t < p["t0"]: continue
        s = (t - p["t0"]) / 1000
        if x is not None and (not p["pos"][g] or s - p["pos"][g][-1][0] >= .25): p["pos"][g].append((s, x, y))
        if f == "damage":
            if ty == "done":
                d = json.loads(js); u = d["target_guid"]
                if not u.startswith(("Creature", "Vehicle")): continue
                r = p["dmg"].setdefault(u, [d["target_entry"], 0, s, s, None, []]); r[3] = s; r[5].append((s, d["amount"], g))
                if d["killed"]: r[4] = s
            elif ty == "taken":
                d = json.loads(js); u = d["source_guid"] or ""
                if d["max_hp"]: p["hp"][g].append((s, d["hp"] / d["max_hp"]))
                if not u.startswith(("Creature", "Vehicle")): continue
                r = p["dmg"].setdefault(u, [d["source_entry"], 0, s, s, None, []]); r[3] = s
                p["hits"].append((s, g, u, d["kind"] == "melee", d["health_removed"], d["source_entry"]))
        elif f == "death":
            if ty == "died": p["deaths"].append((s, g, json.loads(js).get("killer_name")))
            elif ty == "revived": p["revived"].append((s, g, json.loads(js).get("how")))
        elif f == "heal":
            d = json.loads(js); p["hp"][d["member_guid"]].append((s, d["now_pct"] / 100))
        elif f == "rotation":
            if g == p["healer"]:
                d = json.loads(js); p["mana"].append((s, min(1, d["power_before"] / manamax), d["spell"]))
        elif f == "pull" and ty in ROWS:
            d = json.loads(js); p[ty].append((s, d))
            if ty == "engaged":
                r = p["dmg"].setdefault(d["guid"], [d["entry"], 0, s, s, None, []]); r[1] = d["spawn_id"]; r[2] = min(r[2], s)
            if ty == "kill":
                r = p["dmg"].setdefault(d["guid"], [d["entry"], d["spawn_id"], s, s, None, []]); r[4] = r[4] or s; r[1] = d["spawn_id"] or r[1]
        elif f in ("recovery", "wipe"): p.setdefault(f + "_" + ty, []).append((s, json.loads(js)))
    for s, p in P.items():
        b = c.execute("select min(opened_ms) from encounter where run_id=? and instance_id=? and encounter_id=3207 and opened_ms>=?", (run, p["inst"], p["t0"])).fetchone()[0]
        p["boss"] = (b - p["t0"]) / 1000 if b else None
        p["end"] = max(x[3] for x in p["dmg"].values())
        for v in p["hp"].values(): v.sort()
    pickle.dump({s: {k: dict(v) if isinstance(v, collections.defaultdict) else v for k, v in p.items()} for s, p in P.items()}, open(out, "wb"))


if __name__ == "__main__":
    load(sys.argv[1] if len(sys.argv) > 1 else DB, int(sys.argv[2]) if len(sys.argv) > 2 else 50, sys.argv[3] if len(sys.argv) > 3 else "/tmp/gi/run1.pkl")
