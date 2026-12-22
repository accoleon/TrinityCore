#!/usr/bin/env python3
"""rounds.py DB RUN [--gathers] [--wipes]: one line a party, then one a gather and one a wipe. Seconds from the key's `running` row. The window of a party ends 15 s
after its third wipe, at the key's completion or at 2500 s, the first of them; the same for every recording.
p12: all four creatures of route pull 12 dead; deaths<=p12: the members lost until then. wipe s: from the first death of a wipe (everybody alive before) to the `recovery.resume` after it.
gather: a `Group.pull.capacity` decide row that led to a fight, until the next one or its outcome, whichever is later than the fight; chosen: `chosen`+`beside`; met: creatures of the dungeon's
trash that dealt damage to or took it from a member in it and were not already fighting at the decision. The rows name a part of a route pull by its number only, so the chosen spawns are the parts (one formation, or the creatures without one) whose count fits `chosen`. An extra creature is a patrol (its spawn has a patrol row or path), an Effigy (summoned), or a neighbor (any other spawn not in the chosen pulls)."""
import sqlite3, sys, json, collections, itertools, statistics as st, pickle
from pathlib import Path
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot")); HERE = Path(__file__).resolve().parent
T = Path("/home/accoleon/wowmidnight/stacks/active/i1903if/tree/docs/evidence/i1903gf"); route = collections.defaultdict(list); leader = {}
for l in (T / "route.tsv").read_text().splitlines()[1:]: x = l.split("\t"); route[int(x[2])].append(int(x[4]))
for l in (T / "spawns.tsv").read_text().splitlines()[1:]: x = l.split("\t"); leader[int(x[0])] = x[5]
pullof = {s: p for p, v in route.items() for s in v}
def parts(p):
    d = collections.OrderedDict()
    for s in route[p]: d.setdefault(leader.get(s, "NULL"), []).append(s)
    return list(d.values())
PATROL = {11000504, 11000565, 11000508}; TRASH = {241808, 241809, 241813, 241814, 241816, 245752, 245855, 245567}; EFF = 245567
SHORT = {241808: "Matriarch", 241809: "Yearling", 241813: "Gatherer", 241814: "Tender", 241816: "Striker", 245752: "Striker", 245855: "Spirit", 245567: "Effigy"}
MEM = ("Viad", "Kuko", "Tufl", "Tret", "Saed"); K = {}; inst = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running" and g in n: K.setdefault(n[g][-2:], (t, d["level"], d["instance_id"]))
def read():
    out = {}
    for s, (t0, lv, ins) in sorted(K.items()):
        mem = {g: x[:4] for g, x in n.items() if x[-2:] == s and x[:4] in MEM}; q = ",".join(map(str, mem)); E = []
        for t, g, f, ty, p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and t>=? and ((feature='pull' and type in ('capacity','kill','engaged','leftover','add')) or (feature='death' and type in('died','revived')) or (feature='wipe' and type='wipe') or (feature='recovery' and type in('start','resume')) or (feature='run' and type like 'keystone%') or (feature='run' and type='end')) order by t,id", (R, t0)):
            E.append(((t - t0) / 1000, mem[g], ty, json.loads(p)))
        D = []
        for t, g, ty, p in c.execute(f"select t,guid,type,payload from event where run_id=? and guid in ({q}) and t>=? and feature='damage' and type in('done','taken') order by t", (R, t0)):
            d = json.loads(p); a, e = (d.get("target_guid"), d.get("target_entry")) if ty == "done" else (d.get("source_guid"), d.get("source_entry"))
            if e in TRASH: D.append(((t - t0) / 1000, a, e))
        out[s] = dict(level=lv, E=E, D=D, enc=[(nm, (a - t0) / 1000, (b - t0) / 1000 if b else None, r, (h or (0, 0))) for i, nm, a, b, r, h in [(*x, c.execute("select max_health,health_end from encounter_target where encounter=? and name=?", (x[0], x[1])).fetchone()) for x in c.execute("select id,name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (R, ins, t0)).fetchall()]], last=(c.execute(f"select max(t) from event where run_id=? and guid in ({q})", (R,)).fetchone()[0] - t0) / 1000)
    return out
P = read(); OUT = {}
print("party | level | end s | finished | p12 dead s | deaths<=p12 | Hoardmonger pulls | killed | Sentinel | forces | deaths | wipes at (s from first death to resume)")
for s, x in P.items():
    E = x["E"]; wipes = []
    for t, m, ty, d in E:
        if ty == "wipe" and d.get("result") == "detected" and (not wipes or t - wipes[-1] > 5): wipes.append(t)
    comp = next((t for t, m, ty, d in E if ty == "keystone_complete"), None); end = min(v for v in (comp, wipes[2] + 15 if len(wipes) > 2 else None, 2500, x["last"]) if v is not None)
    deaths = [(t, m, d) for t, m, ty, d in E if ty == "died" and t <= end]; kills = {}
    for t, m, ty, d in E:
        if ty == "kill" and d.get("spawn_id"): kills.setdefault(d["spawn_id"], t)
    p12 = max(kills[q] for q in route[12]) if all(q in kills for q in route[12]) else None
    dead = set(); first = None; W = []; res = [t for t, m, ty, d in E if ty == "resume"]
    ev = sorted([(t, m, 1) for t, m, d in deaths] + [(t, m, 0) for t, m, ty, d in E if ty == "revived"])
    for w in [w for w in wipes if w <= end]:
        dead = set(); f = None
        for t, m, k in ev:
            if t > w + 1: break
            if k: f = t if not dead else f; dead.add(m)
            else: dead.discard(m)
        r = next((q for q in res if q > w), None); W.append((w, f if f is not None else w, r))
    F = [d["forces"] for t, m, ty, d in E if ty == "keystone_forces" and t <= end and "forces" in d]
    H = [e for e in x["enc"] if "Hoard" in e[0] and e[1] <= end]; S = [e for e in x["enc"] if "Sentinel" in e[0] and e[1] <= end]
    left = lambda e: "killed %.0f" % e[2] if e[3] == "kill" else "%.0f: %d%% left" % (e[1], 100 * e[4][1] / e[4][0] if e[4][0] else -1)
    print(s, "|", "+%d" % x["level"], "| %.0f |" % end, "yes" if comp else "no", "|", "%.0f" % p12 if p12 else "-", "|", sum(t <= (p12 or end) for t, *_ in deaths), "|", " ".join("%.0f" % e[1] for e in H) or "-", "|", "; ".join(map(left, H)) or "-", "|", "; ".join(("%.0f " % e[1]) + left(e) for e in S) or "-", "|", max(F or [0]), "|", len(deaths), "|", " ".join("%.0f (%s)" % (w, "%.0f" % (r - f) if r else "-") for w, f, r in W) or "-")
    # gathers
    G = []; dec = [(t, d) for t, m, ty, d in E if ty == "capacity" and d.get("result") == "decide" and t <= end]; outc = [(t, d) for t, m, ty, d in E if ty == "capacity" and d.get("result") == "outcome"]
    spawn = {d["guid"]: d.get("spawn_id") for t, m, ty, d in E if ty == "engaged" and d.get("guid")}; spawn.update({d["guid"]: d.get("spawn_id") for t, m, ty, d in E if ty == "kill" and d.get("guid") and d.get("spawn_id")})
    dec = [y for i, y in enumerate(dec) if i + 1 == len(dec) or dec[i + 1][0] - y[0] > 3]
    for i, (t, d) in enumerate(dec):
        nxt = dec[i + 1][0] if i + 1 < len(dec) else end; o = next(((a, b) for a, b in outc if a > t and b.get("seq") == d.get("seq")), None); z = min(o[0] if o else nxt, end); hh = next((e[1] for e in H if e[1] > t), end); z = min(z, hh)
        if z - t < 5: continue
        old = {a for y, a, e in x["D"] if t - 8 <= y <= t}; met = {}
        for y, a, e in x["D"]:
            if t < y <= z and a not in old and a not in met: met[a] = e
        ids = collections.Counter(int(r.split(".")[0]) for r in d.get("route_pulls", "").split(",") if r); sure = set(); opts = []
        for p, k in ids.items():
            v = [[q for q in w if kills.get(q, 9e9) > t] for w in parts(p)]; v = [w for w in v if w]
            opts.append([co for r in range(1, len(v) + 1) for co in itertools.combinations(v, r)] or [()])
        best = None
        for co in itertools.product(*opts):
            z_ = {q for a in co for w in a for q in w}
            sc = (abs(len(z_) - d["chosen"]), -sum(spawn.get(a) in z_ for a in met))
            if best is None or sc < best[0]: best = (sc, z_)
        ch = best[1] if best else set(); ex = collections.Counter(); names = collections.Counter()
        for a, e in met.items():
            sp = spawn.get(a)
            if sp in ch: continue
            k = "Effigy" if e == EFF else "patrol" if sp in PATROL else "neighbor" if sp else "unknown"; ex[k] += 1
            if k != "Effigy": names[f"{SHORT[e]}@{pullof.get(sp, '-')}"] += 1
        dd = [q for q in deaths if t <= q[0] <= z + 15]; ww = [w for w in W if t <= w[0] <= z + 15]
        G.append(dict(party=s, level=x["level"], t=t, end=z, chosen=d["chosen"], beside=d.get("beside", 0), ceiling=d["ceiling"], reason=d["reason"], gmax=d.get("gather_max"), pulls=d.get("route_pulls"), met=len(met), extra=dict(ex), names=dict(names), chosen_met=sum(spawn.get(a) in ch for a in met), deaths=len(dd), first=(round(dd[0][0] - t), dd[0][1], dd[0][2].get("killer_name")) if dd else None, wipes=len(ww), outcome=o[1].get("outcome") if o else None, before12=p12 is None or t < p12))
    OUT[s] = dict(level=x["level"], end=end, comp=comp, p12=p12, deaths=[(t, m, d.get("killer_name")) for t, m, d in deaths], wipes=W, G=G, H=[e[:4] for e in H], S=[e[:4] for e in S], forces=max(F or [0]), d12=sum(t <= (p12 or end) for t, *_ in deaths))
if "--gathers" in sys.argv:
    print("\nparty | at s | chosen+beside of ceiling | bound, reason | met new | of the chosen | extra | wipe | deaths, first | route pulls")
    for s, x in OUT.items():
        for g in x["G"]: print(s, "| %.0f-%.0f" % (g["t"], g["end"]), "| %d+%d of %d |" % (g["chosen"], g["beside"], g["ceiling"]), g["gmax"], g["reason"], "|", g["met"], "|", g["chosen_met"], "|", " ".join(f"{k} {v}" for k, v in g["extra"].items()), " ".join(f"{k}x{v}" for k, v in g["names"].items()), "|", g["wipes"], "|", g["deaths"], g["first"] or "", "|", g["pulls"])
if "--pickle" in sys.argv: pickle.dump(OUT, open(sys.argv[sys.argv.index("--pickle") + 1], "wb"))
