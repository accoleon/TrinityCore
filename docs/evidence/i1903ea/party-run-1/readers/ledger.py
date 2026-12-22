#!/usr/bin/env python3
"""ledger.py DB RUN [--fights]: each party's seconds from the key start (the keystone `running` row) to its completion or the recording's end.
fight = a creature deals damage to or takes it from a member (gaps up to 3 s joined). recovery = not fighting between a `wipe` detected row and
the next `recovery.resume` with wipe true. idle = the rest. Stretches end at a boss's first pull and at its kill.
--fights lists every fight: from-to, creatures of 0.5M damage or more, seconds with 1-2 of them fighting, deaths in it."""
import sqlite3, sys, json, collections, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); FI = "--fights" in sys.argv
names = dict(c.execute("select guid,name from bot")); K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d["result"] == "running": K.setdefault(names[g][-2:], (t, d["instance_id"], d["group"]))
T = collections.defaultdict(lambda: collections.defaultdict(list)); rowsout = []
print("| party | end s | why | fight | recovery | idle | deaths | wipes | " + " | ".join(("to Hoardmonger", "Hoardmonger", "to Sentinel", "Sentinel", "to Nalorakk", "Nalorakk")) + " |\n|" + "---|" * 14)
det = []
for s, (t0, inst, grp) in sorted(K.items()):
    mem = [g for g, n in names.items() if n[-2:] == s and n[:4] in ("Viad", "Kuko", "Tufl", "Tret", "Saed")]; q = ",".join(map(str, mem)); k = lambda t: (t - t0) / 1000
    comp = c.execute(f"select min(t) from event where run_id=? and type='keystone_complete' and guid in ({q})", (R,)).fetchone()[0]
    last = c.execute(f"select max(t) from event where run_id=? and guid in ({q}) and feature='damage'", (R,)).fetchone()[0]; end = k(comp or last)
    sec = collections.defaultdict(set); F = {}
    for t, ty, a, b, e1, e2, am in c.execute(f"select t,type,json_extract(payload,'$.target_guid'),json_extract(payload,'$.source_guid'),json_extract(payload,'$.target_entry'),json_extract(payload,'$.source_entry'),json_extract(payload,'$.amount') from event where run_id=? and guid in ({q}) and feature='damage' and t>=? order by t", (R, t0)):
        x, e = (a, e1) if ty == "done" else (b, e2)
        if not x or not str(x).startswith(("Creature", "Vehicle")): continue
        sec[int(k(t))].add(x); f = F.setdefault(x, [k(t), k(t), 0, e]); f[1] = k(t); f[2] += (am or 0) if ty == "done" else 0
    F = {x: f for x, f in F.items() if f[2] >= 5e5}
    ss = sorted(sec); fights = []
    for x in ss:
        if fights and x - fights[-1][1] <= 3: fights[-1][1] = x
        else: fights.append([x, x])
    deaths = [(k(t), names[g][:4], json.loads(p).get("killer_name")) for t, g, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in ({q}) and feature='death' and type='died' and t>=?", (R, t0))]
    W = [k(t) for t, in c.execute(f"select t from event where run_id=? and guid in ({q}) and feature='wipe' and type='wipe' and json_extract(payload,'$.result')='detected'", (R,))]
    Re = [k(t) for t, in c.execute(f"select t from event where run_id=? and guid in ({q}) and feature='recovery' and type='resume' order by t", (R,))]
    rec = [(w, next((r for r in Re if r > w), end)) for w in W]
    fs = set(); [fs.update(range(a, b + 1)) for a, b in fights]; n = int(end)
    rs = {x for a, b in rec for x in range(int(a), int(b)) if x not in fs}
    def split(a, b): A = range(int(a), int(b)); f = sum(x in fs for x in A); r = sum(x in rs for x in A); return f, r, len(A) - f - r
    en = [(nm, k(o), k(z), r) for nm, o, z, r in c.execute("select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (R, inst, t0))]
    cells, at = [], 0
    for b in ("Hoardmonger", "Sentinel", "Nalorakk"):
        P = [e for e in en if b in e[0]]
        if not P:
            if at is not None: f, r, i = split(at, end); cells += [f"{end-at:.0f}+ ({f}/{r}/{i})", "-"]; at = None
            else: cells += ["-", "-"]
            continue
        f, r, i = split(at, P[0][1]); cells.append(f"{P[0][1]-at:.0f} ({f}/{r}/{i})"); T[b]["to"].append(P[0][1] - at); T[b]["pull"].append(P[0][1])
        kl = next((e for e in P if e[3] == "kill"), None); cells.append(f"{len(P)} pull(s), " + (f"killed at {kl[2]:.0f} in {kl[2]-kl[1]:.0f}" if kl else "no kill " + ",".join(f"{e[2]-e[1]:.0f}" for e in P)))
        if kl: T[b]["kill"].append(kl[2]); at = kl[2]
        else: at = None
    f, r, i = split(0, end); T["all"]["fight"].append(f); T["all"]["rec"].append(r); T["all"]["idle"].append(i); T["all"]["deaths"].append(len(deaths))
    print(f"| {s} | {end:.0f} | {'complete' if comp else 'recording'} | {f} | {r} | {i} | {len(deaths)} | {' '.join('%.0f' % w for w in W)} | " + " | ".join(cells) + " |")
    if FI:
        det.append(f"\n{s}: from-to (s) creatures, seconds at 1-2 alive, deaths")
        for a, b in fights:
            if b - a < 5: continue
            cr = [f for f in F.values() if a - 1 <= f[0] <= b + 1]; low = sum(1 <= sum(f[0] <= x <= f[1] for f in F.values()) <= 2 for x in range(a, b + 1))
            dd = [d for d in deaths if a - 1 <= d[0] <= b + 4]; bn = [e[0] for e in en if a - 3 <= e[1] <= b]
            det.append(f"  {a}-{b} ({b-a}) {len(cr)} cr, low {low}{' BOSS ' + '/'.join(bn) if bn else ''}" + (" deaths " + " ".join(f"{d[0]:.0f}:{d[1]}<{d[2]}" for d in dd) if dd else ""))
m = lambda v: "-" if not v else "%.0f (%.0f-%.0f, n %d)" % (st.median(v), min(v), max(v), len(v))
print("\nmedians:", "; ".join(f"{b} {x} {m(v)}" for b, D in T.items() for x, v in D.items())); print("\n".join(det))
