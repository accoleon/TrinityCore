"""One line per second of a key: where each member is, how far from the tank, and which creatures it strikes first; the log above ours.

  timeline.py DB RUN INSTANCE FROM TO     (from the repo root, `uv run --with click`)
"""
import sys, importlib.util, sqlite3, math
from importlib.machinery import SourceFileLoader
from pathlib import Path
from collections import defaultdict
T = "/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path.insert(0, T)
l = SourceFileLoader("mc", T + "mplus-compare"); m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); sys.modules["mc"] = m; l.exec_module(m)
db, run, inst, a, b = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])
q = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
ref = m.resolve_ref(run, m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")))
s, k = q.execute("select started_ms,id from keystone_run where instance_id=?", (inst,)).fetchone()
N = {250: 'Blood', 65: 'Holy', 71: 'Arms', 262: 'Elemental', 261: 'Subtlety', 268: 'Brewmaster', 264: 'Restoration', 103: 'Feral', 260: 'Outlaw', 104: 'Guardian', 577: 'Havoc', 70: 'Retribution', 251: 'Frost'}
S = {"Thornclaw Gatherer": "Gath", "Territorial Matriarch": "MATR", "Curious Yearling": "year", "Keen-Eyed Striker": "Strk", "Earthwhisper Tender": "Tend", "Spirit of Hunger": "SPIRIT"}
def show(who, tank, pos, first, casts):
    order = [tank] + [w for w in who if w != tank]
    t = a
    while t <= b:
        p = {w: pos(w, t) for w in order}; out = []
        for w in order:
            c = p[w]; 
            if not c: out.append(f"{who[w][:5]:5} -"); continue
            d = math.dist(c[:2], p[tank][:2]) if p[tank] and w != tank else None
            out.append(f"{who[w][:5]} {c[0]:.0f},{c[1]:.0f}" + (f" d{d:.0f}" if d is not None else ""))
        print(f"{t:5.1f} | " + " | ".join(out))
        for w in order:
            f = first[w].get(int(t), []); c = casts[w].get(int(t), [])
            if f or (c and w == tank) : print(f"          {who[w][:5]}: " + (", ".join(c) if w == tank else "") + ("  strikes first " + ", ".join(f) if f else ""))
        t += 1
actors, _ = ref.master(); pl = ref.players(); who = {i: p["spec"].split('-')[1] for i, p in pl.items()}
tank = next(i for i, p in pl.items() if p["role"] == "tank"); sp = m.Spells()
def book(rows):
    seen = set(); f = defaultdict(lambda: defaultdict(list)); any_ = set()
    for t, w, u, n in rows:
        if (w, u) in seen: continue
        seen.add((w, u)); f[w][int(t)].append(("*" if u not in any_ else "") + S.get(n, n)); any_.add(u)
    return f
r = m.align.ref_side(ref, 0, b + 1)
c = defaultdict(lambda: defaultdict(list))
for t, w, x, _ in r["casts"]: c[w][int(t)].append(sp.name(x))
print("== LOG  (* = first strike of that creature by anyone)")
show(who, tank, lambda w, t: (lambda e: e and e[1:3])(ref.near(f"{w}.0", t, 1.5)), book([(h[0], h[1], h[5], r["names"].get(h[4], str(h[4]))) for h in r["hits"]]), c)
who = {g: N[x] for g, x in q.execute("select guid,spec from keystone_member where keystone_run=?", (k,))}
tank = next(g for g, r_ in q.execute("select guid,role from keystone_member where keystone_run=?", (k,)) if r_ == "tank")
U = {i: n for i, n in q.execute("select id,name from unit")}
P = defaultdict(list)
for t, g, x, y in q.execute("select t,guid,x,y from member_sample where instance_id=? and t between ? and ? order by t", (inst, s + a * 1000 - 2000, s + b * 1000 + 2000)): P[g].append(((t - s) / 1000, x / 100, y / 100))
def at(w, t):
    e = min(P[w], key=lambda e: abs(e[0] - t), default=None); return e and abs(e[0] - t) < 1.6 and e[1:3] or None
rows = sorted(((t - s) / 1000, g, u, U.get(u, "?")) for t, g, u in q.execute("select t,guid,target from damage_done where instance_id=? and amount>0 and t<?", (inst, s + b * 1000 + 1000)))
c = defaultdict(lambda: defaultdict(list))
for t, g, x in q.execute("select t-coalesce(json_extract(payload,'$.read_ms'),0),guid,json_extract(payload,'$.spell') from event_row where instance_id=? and feature='rotation' and type in('cast_verified','cast_unverified') and t<? order by 1", (inst, s + b * 1000)): c[g][int((t - s) / 1000)].append(sp.name(x))
print("== OURS"); show(who, tank, at, book(rows), c)
