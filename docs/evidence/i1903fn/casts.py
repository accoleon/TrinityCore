"""casts.py: every enemy cast bar of the +24 parties of five archives (/tmp/fn/ours.pkl) and of the stored runs of +21 and more
(/tmp/fn/ref.pkl), one record per cast: t (s from the key start), end, how (interrupted | cc | died | completed | stopped), by, with, alive
(creatures the party has hit and will still hit), casters (of those, Earthwhisper Tenders), dmg (what a completed one took from the members,
absorbed included). Ours also: the orders on it, why no kicker was found, and per member the distance, whether it lived, the seconds its
interrupt still needed and what that interrupt was last used on, and the seconds each of its stops still needed.
The cast to outcome join is i1903eh's (readers/ours_casts.py, readers/ref_casts.py)."""
import bisect, collections, json, math, pickle, sqlite3, sys, importlib.util
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent / "i1903eu"), str(HERE.parent / "i1903eh" / "readers")]
SETS = {"dd": ("i1903dd/bots-events-final.sqlite.zst", (3, 5)), "df": ("i1903df/bots-events-final.sqlite.zst", (2, 3)), "dn": ("i1903dn/bots-events-final.sqlite.zst", (3,)),
        "dg": ("i1903dg/bots-events-final.sqlite.zst", (2, 3, 5, 6)), "dj": ("i1903dj/bots-events-final-w5.sqlite.zst", (4, 5, 6, 8, 9))}
TENDER = 241814; BOLT, BREEZE = 1241214, 1297696
KICKS = {116705: 15, 6552: 15, 93985: 15, 1766: 15, 57994: 12}
STOPS = {119381: 60, 115078: 45, 99: 30, 5211: 60, 5246: 90, 107570: 30, 192058: 60, 408: 30, 2094: 120, 22570: 30, 46968: 40}


def one(job):
    import pack_lib as L
    key, path, run = job; db = L.mpc.Ours(str(L.RT / "evidence" / path)).con; names = dict(db.execute("select guid,name from bot"))
    J = lambda q: [(t, g, ty, json.loads(p)) for t, g, ty, p in db.execute(f"select t,guid,type,payload from event where run_id={run} and ({q}) order by t,id")]
    inst = {}
    for t, g, ty, d in J("subsystem='Group' and feature='run' and type='keystone'"):
        if d.get("result") == "running" and d.get("level") == 24: inst.setdefault(d.get("instance_id"), (t, d.get("group")))
    gi = {}
    for t, g, ty, d in J("subsystem='Group' and feature='run' and type='enter'"):
        for i, (_, grp) in inst.items():
            if g is not None and grp == d.get("group"): gi[g] = i
    if not inst: return []
    members = collections.defaultdict(list)
    for g, i in gi.items(): members[i].append(g)
    by = {n: g for g, n in names.items()}
    begun = collections.defaultdict(list); byid = {}; out = []
    for t, g, ty, d in J("feature='timeline' and type in ('enemy_cast_begin','enemy_cast')"):
        i = d.get("instance_id")
        if i not in inst or t < inst[i][0]: continue
        k = (i, d["caster_guid"])
        if ty == "enemy_cast_begin":
            o = dict(set=key, run=run, inst=i, t=t, cguid=d["caster_guid"], entry=d["caster_entry"], spell=d["spell"], cast_id=d["cast_id"], ms=d["cast_ms"], xy=(d["caster_x"], d["caster_y"]),
                     victim=d.get("victim"), victim_yd=d.get("victim_yd"), home_yd=d.get("home_yd"), how=None, orders=[], stops=[], why=None, dmg=0, healed=0)
            begun[k].append(o); byid[i, d["cast_id"]] = o; out.append(o)
        else:
            for o in reversed(begun[k]):
                if o["spell"] == d["spell"] and o["how"] is None and t - o["t"] <= o["ms"] + 1500: o["how"] = "completed"; o["end"] = t; break
    life = collections.defaultdict(dict); kills = {}
    pos = collections.defaultdict(lambda: ([], []))
    for t, g, x, y in db.execute(f"select t,guid,x,y from event where run_id={run} and x is not null and x!=0 and map=2825 order by t"):
        if g in gi: pos[g][0].append(t); pos[g][1].append((x, y))
    for t, g, p in db.execute(f"select t,guid,payload from event where run_id={run} and subsystem='Combat' and feature='damage' and type='done' order by t"):
        i = gi.get(g)
        if i is None: continue
        d = json.loads(p); tg = d.get("target_guid") or ""
        if not tg.startswith("Creature"): continue
        c = int(tg.rsplit("-", 1)[1], 16); a = life[i].get(c); life[i][c] = (a[0], t, a[2]) if a else (t, t, d.get("target_entry"))
        if d.get("killed"): kills[i, c] = t
    kicked = collections.defaultdict(list)          # member -> [(t, spell stopped)]
    for t, g, ty, d in J("feature='rotation' and type='interrupt_outcome'"):
        if d.get("kick_spell") in KICKS: kicked[g].append((t, d.get("spell"), d["kick_spell"], d["result"], d.get("cast")))
        o = byid.get((gi.get(g), d.get("cast")))
        if o and d["result"] == "interrupted" and o["how"] is None: o.update(how="interrupted", end=t, by=names.get(g), with_=d["kick_spell"])
    for t, g, ty, d in J("feature='controller' and type='order'"):
        if d.get("kind") != "kick": continue
        i = gi.get(by.get(d["bot"])); row = (d["bot"], d["state"], d["reason"], d["order_id"], d["attempt"], d.get("step_in"))
        o = byid.get((i, d["cast_id"])) if d["cast_id"] else None
        if not o and i is not None: o = next((o for o in reversed(begun[i, d["caster_guid"]]) if o["spell"] == d["spell"] and 0 <= t - o["t"] <= o["ms"]), None)
        if o: o["orders"].append((t - o["t"],) + row)
    for t, g, ty, d in J("feature='controller' and type='kick_unassigned'"):
        o = byid.get((d["instance_id"], d["cast_id"]))
        if o: o["why"] = (t - o["t"], d["why"])
    for t, g, ty, d in J("feature='controller' and type='stop_order'"):
        for c in d["casts"].split(","):
            e, s = map(int, c.split(":"))
            for k, v in begun.items():
                for o in v if k[0] == d["instance_id"] else ():
                    if o["entry"] == e and o["spell"] == s and 0 <= t - o["t"] <= o["ms"]: o["stops"].append((t - o["t"], d["bot"], d["spell"], d["covers"])); break
    held = collections.defaultdict(list); alivecast = collections.defaultdict(list); knows = collections.defaultdict(set)
    for t, g, p in db.execute(f"select t,guid,payload from event where run_id={run} and subsystem='Combat' and feature in ('rotation','cooldown') and type in ('cast','cast_verified','cast_unverified','stop_cast') order by t"):
        if g not in gi: continue
        alivecast[g].append(t); s = str(json.loads(p).get("spell") or 0).split()[0]; s = int(s) if s.isdigit() else 0
        if s in STOPS and not (held[g, s] and t - held[g, s][-1] < 2000): held[g, s].append(t); knows[g].add(s)
    dead = collections.defaultdict(list); hits = collections.defaultdict(list)
    for t, g, p in db.execute(f"select t,guid,payload from event where run_id={run} and subsystem='Combat' and feature='damage' and type='taken' order by t"):
        if g not in gi: continue
        d = json.loads(p)
        if d.get("killed"): dead[g].append(t)
        sg = d.get("source_guid") or ""
        if d["spell"] and sg.startswith("Creature"): hits[gi[g], int(sg.rsplit("-", 1)[1], 16), d["spell"]].append((t, d["damage"] + (d.get("absorbed") or 0), names[g], d["max_hp"], d["hp"], d.get("killed")))
    heal = collections.defaultdict(list)
    for t, g, ty, d in J("feature='timeline' and type='enemy_heal'"): heal[d["instance_id"], d["caster_guid"], d["spell"]].append((t, d["gain"]))
    TRIG = {}
    for (i, cg), v in begun.items():
        for o in v:
            t = o["t"]; o["since"] = (t - inst[i][0]) / 1000
            L_ = [c for c, a in life[i].items() if a[0] <= t + 1000 and a[1] >= t]; o["alive"] = max(1, len(L_)); o["casters"] = max(1, sum(life[i][c][2] == TENDER for c in L_))
            if o["how"] is None:
                kt = kills.get((i, cg)); cc = [(x, names[g], s) for g in members[i] for s in knows[g] for x in held[g, s] if t - 600 <= x <= t + o["ms"] + 200]
                if kt and t - 50 <= kt <= t + o["ms"] + 100: o.update(how="died", end=kt)
                elif cc: c = max(cc); o.update(how="cc", end=c[0], by=c[1], with_=c[2])
                else: o.update(how="stopped", end=None)
            if o["how"] == "completed":
                h = [x for x in hits.get((i, cg, o["spell"]), ()) if 0 <= x[0] - o["end"] <= 4000]; o["dmg"] = sum(x[1] for x in h); o["killed"] = sum(bool(x[5]) for x in h); o["share"] = sum(x[1] / max(1, x[3]) for x in h)
                o["healed"] = sum(x[1] for x in heal[i, cg, o["spell"]] if 0 <= x[0] - o["end"] <= 8000)
            o["m"] = {}
            for g in members[i]:
                q = pos[g]; j = bisect.bisect_right(q[0], t) - 1
                j2 = bisect.bisect_right(q[0], t + o["ms"]) - 1
                dt = [x for x in dead[g] if x <= t]; al = True
                if dt: j3 = bisect.bisect_right(alivecast[g], dt[-1] + 3000); al = j3 < len(alivecast[g]) and alivecast[g][j3] <= t
                last = [x for x in kicked[g] if x[0] <= t and x[4] != o["cast_id"]]
                cd = max(0, KICKS[last[-1][2]] - (t - last[-1][0]) / 1000) if last else 0
                o["m"][names[g]] = dict(yd=math.dist(q[1][j], o["xy"]) if j >= 0 and t - q[0][j] < 3000 else None, yd2=math.dist(q[1][j2], o["xy"]) if j2 >= 0 and t - q[0][j2] < 5000 else None, up=al, cd=cd, last=(t - last[-1][0], last[-1][1]) if last else None,
                    stop={s: max(0, STOPS[s] - min([(t - x) / 1000 for x in held[g, s] if x <= t] or [999])) for s in knows[g]})
    for o in out: o["party"] = (key, run, o["inst"])
    # seconds of combat by creatures alive and Tenders alive, per instance: the minutes the rates divide by
    secs = collections.Counter(); tsec = collections.Counter()
    for i in inst:
        if not life[i]: continue
        for s in range(min(a[0] for a in life[i].values()) // 1000, max(a[1] for a in life[i].values()) // 1000 + 1):
            al = [a[2] for a in life[i].values() if a[0] <= s * 1000 + 999 and a[1] >= s * 1000]; n = sum(e == TENDER for e in al)
            if al: secs[len(al), n] += 1
    # each Tender's next cast after a stopped one, by how it was stopped
    return [("casts", out), ("secs", secs)]


def ref():
    import ref_casts as RC, pack_lib as L
    c = RC.mc.WclCache(RC.mc.runtime_root() / "cache" / "warcraftlogs"); out = []; secs = collections.Counter()
    for sel in ("26582959", "27596246", "27681167", "27700909", "22980036"):
        r = RC.mc.resolve_ref(sel, c); rows = []; RC.run(r, dict(id=sel, level=0), rows); act, _ = r.master(); life = {}
        for e in r.events("DamageDone", "Friendlies", check=False) or r.events("DamageTaken", "Enemies", check=False):
            if act.get(e.get("targetID"), {}).get("gameID") and act[e["targetID"]].get("type") != "Player":
                k = (e["targetID"], e.get("targetInstance") or 0); t = r.fs(e["timestamp"]); a = life.get(k); life[k] = (a[0], t, a[2]) if a else (t, t, act[k[0]]["gameID"])
        al = lambda t: [a[2] for a in life.values() if a[0] <= t + 1 and a[1] >= t]
        for o in rows:
            if o["how"] == "stopped" and o.get("with_"): o["how"] = "cc"
            x = al(o["t"]); o.update(party=sel, alive=max(1, len(x)), casters=max(1, sum(e == TENDER for e in x)), since=o["t"], dmg=o.get("net", 0)); out.append(o)
        for s in range(0, int(max(a[1] for a in life.values())) + 1):
            x = al(s)
            if x: secs[sel, len(x), sum(e == TENDER for e in x)] += 1
    pickle.dump((out, secs), open("/tmp/fn/ref.pkl", "wb")); print("ref", len(out))


if __name__ == "__main__":
    if "ours" not in sys.argv: ref()
    allc = []; secs = collections.Counter()
    with ProcessPoolExecutor(8) as ex:
        for r in ex.map(one, [(k, p, r) for k, (p, runs) in SETS.items() for r in runs]):
            for a, b in r:
                if a == "casts": allc += b
                else: secs.update(b)
    pickle.dump((allc, secs), open("/tmp/fn/ours.pkl", "wb")); print("ours", len(allc), "parties", len({o["party"] for o in allc}))
