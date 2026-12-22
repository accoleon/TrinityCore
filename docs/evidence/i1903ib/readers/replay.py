"""replay.py DB[:RUN,..] ...: the escape query of every melee dealer's escape from Rotten Ground (first gather, from 10 s), rebuilt from the throws and the logged pack: does
a spot that keeps the victim's reach exist, with the announced pool at 4 yd and at 2.5 yd (plus the member's 1.5 yd), with a spot's clearance of 2, 1.6 and 1 yd,
and does a spot in reach of any creature exist. Rings and hold as `BotHazard::ChooseEscapeSpot`: six radii, 24 bearings. The victim is the creature nearest the member."""
import sys, pathlib
src = pathlib.Path(__file__).with_name("refs.py").read_text().split("def load(")[0]; ARGS = sys.argv[1:]; sys.argv = sys.argv[:1]; exec(src)
import json, collections as C
V = [("announced 4, clearance 2 (as built)", 4.0, 2.0), ("announced 2.5, clearance 2", 2.5, 2.0), ("announced 2.5, clearance 1.6", 2.5, 1.6), ("announced 2.5, clearance 1", 2.5, 1.0)]
n = C.Counter(); ok = C.Counter(); pk = C.Counter(); tr = C.defaultdict(list); npool = C.defaultdict(list)
for spec in ARGS:
    O = M.Ours(spec)
    for P in O.parties(24):
        tank = P.tank(); ch = [(c, e) for c, e in sorted(P.chains().items(), key=lambda x: x[1]["begin"] or 0) if e["stand"]]
        if not ch: continue
        c, e = ch[0]; S = e["stand"]; mem = list(P.members)
        R = [(t, g, f, y, x, yy, json.loads(p)) for t, g, f, y, x, yy, p in O.q(f"select t, guid, feature, type, x, y, payload from event where guid in ({','.join(map(str, mem))}) and run_id=? and t between ? and ? and (feature='avoid' or type in ('taken','stand_pack')) order by t, id", P.run, S - 21000, S + 45000)]
        pools = [(t + 1000, x, y2) for t, g, f, y, x, y2, d in R if f == "damage" and y == "taken" and d["spell"] == HIT and x is not None]; packs = [(t, [tuple(float(v) for v in u.split(":")[1:3]) for u in d["units"].split(";") if u]) for t, h, f, y, _, _, d in R if h == tank and y == "stand_pack" and d["chain"] == c]
        for t, g, f, y, x, yy, d in R:
            if g == tank or f != "avoid" or d.get("spell_id") != TICK or d.get("chosen") not in ("ring", "straight") or t < S + 10000 or not P.members[g]["spec"].startswith(MELEE): continue
            u = min(packs, key=lambda q: abs(q[0] - t), default=None)
            if not u or abs(u[0] - t) > 600 or not u[1]: continue
            kind = "left the reach" if d.get("hold_relaxed") else "kept it"; vic = min(u[1], key=lambda q: math.dist(q, (x, yy))); L = max(6.5, min(8, math.dist(vic, (x, yy))) if False else 6.5); n[kind] += 1
            live = [(p[1], p[2], p[0] > t) for p in pools if p[0] - 1000 <= t <= p[0] + LIFE * 1000]; npool[kind].append(sum(math.dist(p[:2], vic) <= 10 for p in live))
            for name, rad, clr in V:
                safe = lambda s: all(math.dist(s, p[:2]) > (rad if p[2] else 2.5) + 1.5 + clr for p in live)
                ring = lambda v: [(v[0] + L * k * math.cos(a * math.pi / 12), v[1] + L * k * math.sin(a * math.pi / 12)) for k in (.98, .85, .7, .55, .4, .25) for a in range(24)]
                s = [q for q in ring(vic) if safe(q)]; ok[kind, name] += bool(s); s2 = s or [q for v in u[1] if math.dist(v, (x, yy)) <= 12 for q in ring(v) if safe(q)]; pk[kind, name] += bool(s2)
                if s2: tr[kind, name].append(min(math.dist(q, (x, yy)) for q in s2))
for k in n:
    print(f"escapes that {k}: {n[k]}, pools within 10 yd of the victim median {med(npool[k])}")
    for name, _, _ in V: print(f"   {name:38} a spot in the victim's reach {ok[k, name] / n[k]:.0%}, in reach of it or another creature within 12 yd {pk[k, name] / n[k]:.0%}, travel median {med(tr[k, name]):.1f} yd")
