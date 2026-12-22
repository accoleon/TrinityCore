#!/usr/bin/env python3
"""Every enemy cast with a cast bar that a kick order, a kick need or a kick named: its orders and its end.

usage: kick_orders.py EVENTS.sqlite [--since MS] [--until MS] [--cases N] [--spell ID] [--map ID] [--json OUT]

ends:  kicked (an interrupt landed) | stopped (a stun, incapacitate or fear ordered on it) | finished (it went off) |
       ended (neither: its caster died, was stunned by the rotation, or moved)
"""
import argparse, bisect, collections, json, math, sqlite3

ap = argparse.ArgumentParser()
ap.add_argument("db"); ap.add_argument("--since", type=int, default=0); ap.add_argument("--until", type=int, default=1 << 62); ap.add_argument("--boss", type=int, help="end each instance at the kill of this creature entry")
ap.add_argument("--cases", type=int, default=0); ap.add_argument("--spell", type=int); ap.add_argument("--map", type=int, default=2825)
ap.add_argument("--unordered", action="store_true"); ap.add_argument("--names"); ap.add_argument("--json"); ap.add_argument("--end", default="finished"); ap.add_argument("--minrank", type=int, default=9)
a = ap.parse_args()
db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
table = {(run, g): n for run, in db.execute("select run_id from run") for g, n in db.execute("select guid,name from bot")}
if a.names:                             # guids given again to the bots of a later server run: {run: {guid: name}}
    table.update({(int(run), int(g)): n for run, bots in json.load(open(a.names)).items() for g, n in bots.items()})
names = {(run, n): g for (run, g), n in table.items()}

def rows(sub, feat, typ):
    for run, t, guid, x, y, p in db.execute("select run_id,t,guid,x,y,payload from event where subsystem=? and feature=? and type=? "
                                         "and t between ? and ? order by id", (sub, feat, typ, a.since, a.until)):
        yield run, t, guid, x, y, json.loads(p)

casts, bykey, where = [], collections.defaultdict(list), collections.defaultdict(list)
for run, t, g, x, y, p in rows("Combat", "timeline", "enemy_cast_begin"):
    if p["map"] != a.map: continue
    c = dict(run=run, t=t, inst=p["instance_id"], caster=p["caster_guid"], entry=p["caster_entry"], spell=p["spell"], cid=p["cast_id"],
             ms=p["cast_ms"], cx=p["caster_x"], cy=p["caster_y"], nearest=p.get("nearest"), nearest_yd=p.get("nearest_yd"), orders=[], end="ended", need=None, un=None, stop=None, rank=None)
    casts.append(c); bykey[(run, c["caster"], c["cid"])].append(c)
    for n in (p.get("nearest"), p.get("victim")):
        if n: where[(run, n)].append((t, c["inst"]))

def inst_of(run, name, t):
    w = where.get((run, name))
    if not w: return None
    i = bisect.bisect(w, (t, 1 << 60)) - 1
    return w[max(i, 0)][1]

def find(run, caster, cid, t, inst=None, name=None, slack=1500):
    best = [c for c in bykey.get((run, caster, cid), []) if c["t"] - 100 <= t <= c["t"] + c["ms"] + slack]
    if inst is not None: best = [c for c in best if c["inst"] == inst]
    elif len(best) > 1 and name:
        i = inst_of(run, name, t); best = [c for c in best if c["inst"] == i] or best
    return best[0] if best else None

fin = collections.defaultdict(list)
for run, t, g, x, y, p in rows("Combat", "timeline", "enemy_cast"):
    fin[(run, p["instance_id"], p["caster_guid"], p["spell"])].append(t)
for c in casts:
    for t in fin.get((c["run"], c["inst"], c["caster"], c["spell"]), []):
        if abs(t - c["t"] - c["ms"]) < 400: c["end"] = "finished"; c["tend"] = t

pre = {}
order_rows = collections.defaultdict(list)
spells = set()
for run, t, g, x, y, p in rows("Group", "controller", "order"):
    if p["kind"] != "kick": continue
    order_rows[(run, p["order_id"], p["caster_guid"], p["bot"])].append((t, p))
for (run, oid, caster, bot), rr in order_rows.items():
    bound = [(t, p) for t, p in rr if p["cast_id"]]
    c = find(run, caster, bound[0][1]["cast_id"], bound[0][0], name=bot) if bound else None
    if c:
        c["orders"].append(dict(id=oid, bot=bot, predicted=not rr[0][1]["cast_id"], step=rr[0][1]["step_in"], cost=rr[0][1].get("cost"), rank=rr[0][1]["rank"],
            kick=rr[0][1]["kick_spell"], states=[(t - c["t"], p["state"], p["reason"]) for t, p in rr]))
        c["rank"] = min(c["rank"] or 9, rr[0][1]["rank"]); spells.add(c["spell"])
for run, t, g, x, y, p in rows("Group", "controller", "kick_unassigned"):
    c = find(run, p["caster_guid"], p["cast_id"], t, inst=p["instance_id"])
    if c: c["un"] = (t - c["t"], p["why"]); c["rank"] = min(c["rank"] or 9, p["danger"]); spells.add(c["spell"])
for run, t, g, x, y, p in rows("Group", "controller", "kick_open_need"):
    c = find(run, p["caster_guid"], p["cast_id"], t, inst=p["instance_id"])
    if c: c["need"] = t - c["t"]; c["rank"] = min(c["rank"] or 9, p["danger"]); spells.add(c["spell"])
for run, t, g, x, y, p in rows("Combat", "rotation", "interrupt_outcome"):
    c = find(run, p["victim_guid"], p["cast"], t, name=table.get((run, g))) if p.get("cast") else None
    if c and p["result"] == "interrupted": c["end"] = "kicked"; c["tend"] = t; c["by"] = table.get((run, g)); c["kick"] = p.get("kick_spell"); spells.add(c["spell"])
stops = [(run, t, p) for run, t, g, x, y, p in rows("Group", "controller", "stop_order")]
spells &= {c["spell"] for c in casts if c["end"] == "kicked"}     # a spell no interrupt ever stopped is none to kick
kc = [c for c in casts if c["spell"] in spells]
for run, t, p in stops:
    want = collections.Counter(p["casts"].split(","))
    for c in kc:
        k = f"{c['entry']}:{c['spell']}"
        if c["run"] == run and c["inst"] == p["instance_id"] and c["t"] <= t <= c["t"] + c["ms"] and want[k] > 0:
            want[k] -= 1; c["stop"] = (t - c["t"], p["bot"], p["spell"])
            if c["end"] == "ended": c["end"] = "stopped"
hurt = collections.defaultdict(list)
for run, t, g, x, y, p in rows("Combat", "damage", "taken"):
    hurt[(run, p["source_entry"], p["spell"])].append((t, g, p["health_removed"], p["killed"], p["source_guid"]))
for c in kc:
    if c["end"] != "finished": continue
    h = [r for r in hurt.get((c["run"], c["entry"], c["spell"]), []) if c["tend"] - 50 <= r[0] <= c["tend"] + 1500
         and int(r[4].rsplit("-", 1)[1], 16) == c["caster"] and inst_of(c["run"], table.get((c["run"], r[1])), r[0]) in (None, c["inst"])]
    c["dmg"] = sum(r[2] for r in h); c["killed"] = [table.get((c["run"], r[1])) for r in h if r[3]]

if a.json: json.dump(kc, open(a.json, "w"))
if a.boss:      # each instance's casts up to the kill of the boss entry
    stop = {}
    for run, t, inst in db.execute("select run_id,t,json_extract(payload,'$.instance_id') from event where type='keystone_forces' and json_extract(payload,'$.entry')=? and t between ? and ?", (a.boss, a.since, a.until)):
        stop.setdefault((run, inst), t)
    casts = [c for c in casts if c["t"] <= stop.get((c["run"], c["inst"]), 1 << 62)]
def cls(c):
    o = c["orders"]
    if not o: return "no order"
    last = max(o, key=lambda q: q["id"])
    return last["states"][-1][1] + "/" + last["states"][-1][2]
print(f"{len(casts)} casts with a cast bar, {len(kc)} of spells that are kicked")
tab = collections.defaultdict(collections.Counter)
for c in kc: tab[(c["entry"], c["spell"])][c["end"] + (" ordered" if c["orders"] else " no order")] += 1
cols = ["kicked ordered", "kicked no order", "stopped ordered", "stopped no order", "ended ordered", "ended no order", "finished ordered", "finished no order"]
print("entry  spell   " + " | ".join(cols) + " | damage M | deaths")
for k, v in sorted(tab.items(), key=lambda kv: -sum(kv[1].values())):
    f = [c for c in kc if (c["entry"], c["spell"]) == k and c["end"] == "finished"]
    print(*k, " | ".join(str(v[x]) for x in cols), f"| {sum(c['dmg'] for c in f)/1e6:.1f} | {sum(len(c['killed']) for c in f)}")
print("total", " | ".join(str(sum(v[x] for v in tab.values())) for x in cols))
why = collections.Counter()
for c in kc:
    if c["end"] == "finished" and not c["orders"]:
        why["; ".join(sorted({w.split(":", 1)[1].split("(")[0] for w in c["un"][1].split(",") if ":" in w})) if c["un"] else "never listed", (c["rank"] or 0)] += 1
print("\nfinished casts without an order, by the reasons the members were passed over and the danger rank:")
for (k, r), n in why.most_common(): print(f"  {n:4} rank {r} {k}")
print("\nfinished casts by the end of their last order:")
for k, n in collections.Counter(cls(c) for c in kc if c["end"] == "finished").most_common():
    f = [c for c in kc if c["end"] == "finished" and cls(c) == k]
    print(f"  {n:4} {k:32} damage {sum(c['dmg'] for c in f)/1e6:6.1f} M deaths {sum(len(c['killed']) for c in f)}")

def show(c):
    print(f"\n{c['t']} i{c['inst']} caster {c['caster']} ({c['entry']}) spell {c['spell']} cast {c['cid']} {c['ms']} ms -> {c['end']} rank {c['rank']} damage {c.get('dmg',0)/1e6:.2f} M killed {c.get('killed')} nearest {c['nearest']} {c['nearest_yd'] or 0:.0f} yd stop {c['stop']}")
    if c["un"]: print("   unassigned", c["un"])
    for o in sorted(c["orders"], key=lambda q: q["id"]):
        g = names.get((c["run"], o["bot"]))
        print(f"   #{o['id']} {o['bot']} kick {o['kick']} {'predicted ' if o['predicted'] else ''}{'step_in ' if o['step'] else ''}cost {o['cost']:.2f}", *[f"{t}:{s}{'/'+r if r else ''}" for t, s, r in o["states"]])
        for t, x, y, s, f, ty, p in db.execute("select t,x,y,subsystem,feature,type,payload from event where guid=? and t between ? and ? order by id", (g, c["t"] - 600, c["t"] + c["ms"] + 100)):
            if ty in ("taken", "white", "done", "projection", "posture", "aura", "stagger_cleared", "pet_white", "learn_cast") : continue
            d = math.dist((x, y), (c["cx"], c["cy"])) if x is not None else 0
            print(f"        {t-c['t']:6} {d:5.1f} yd {f}.{ty} {p[:170]}")
if a.cases:
    pick = [c for c in kc if c["end"] == a.end and (c["orders"] or a.unordered) and (not a.spell or c["spell"] == a.spell) and (c["rank"] or 9) <= a.minrank]
    pick.sort(key=lambda c: -(len(c.get("killed") or []) * 1e9 + c.get("dmg", 0)))
    for c in pick[:a.cases]: show(c)
