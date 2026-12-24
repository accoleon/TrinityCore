"""logs_tombs.py: in the stored Den of Nalorakk logs every Glacial Tomb cast with a Pulverize landing within 10 s: per member the yards to the Avatar
as the tomb comes, how long the tomb's ticks last, whether Pulverize hits, and who struck tombs in between. Tank hits are counted apart."""
import importlib.machinery, importlib.util, sys, collections, math, statistics as st
l = importlib.machinery.SourceFileLoader("mc", "/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"); sp = importlib.util.spec_from_loader("mc", l); m = importlib.util.module_from_spec(sp); sys.modules["mc"] = m; l.exec_module(m)
allyd, stood, tot = [], collections.defaultdict(list), collections.Counter()
for rid in ("26968381", "26976463", "27177711", "27217303", "27263458", "26582959"):
    r = m.resolve_ref(rid, m.WclCache(m.runtime_root() / "cache" / "warcraftlogs")); p = r.players(); ac, _ = r.master(); r.positions()
    pos = lambda k, t, tol=1.5: r.near(f"{k}", t, tol) or r.near(f"{k}.0", t, tol)
    C = [(r.fs(e["timestamp"]), e["type"], e["abilityGameID"], e.get("sourceID"), e.get("sourceInstance", 0)) for e in r.events("Casts", "Enemies", check=False) if e.get("abilityGameID") in (1240280, 1241463)]
    try: DT = r.events("DamageTaken", "Friendlies", check=False)
    except Exception as x: print(rid, x); continue
    tick = collections.defaultdict(list); hit = []
    for e in DT:
        if e.get("targetID") not in p: continue
        if e.get("abilityGameID") == 1241464: tick[e["targetID"]].append(r.fs(e["timestamp"]))
        if e.get("abilityGameID") == 1240280 and (e.get("amount", 0) + e.get("absorbed", 0)) > 0: hit.append((r.fs(e["timestamp"]), e["targetID"], e.get("amount", 0) + e.get("absorbed", 0), e.get("hitType")))
    pulv = [c for c in C if c[2] == 1240280 and c[1] == "cast"]
    tot["casts"] += len(pulv); tot["hits tank"] += sum(p[a]["role"] == "tank" for _, a, _, _ in hit); tot["hits others"] += sum(p[a]["role"] != "tank" for _, a, _, _ in hit)
    print(f"== {rid} Pulverize finished {len(pulv)} hits", [(round(t), p[a]["spec"], n) for t, a, n, _ in hit])
    dmg = [(r.fs(e["timestamp"]), e.get("sourceID"), e.get("amount", 0)) for e in m.ref_damage_events(r, 0, None) if (ac.get(e.get("targetID")) or {}).get("gameID") == 246591]
    own = r.owner(); seen = 0
    for c in C:
        if c[2] != 1241463 or c[1] != "cast": continue
        t = c[0]; nxt = [q for q in pulv if t < q[0] <= t + 10 and q[3:] == c[3:]]
        for a in p:
            T = [x for x in tick[a] if t - .5 <= x <= t + 16]
            run = [x for n, x in enumerate(T) if n == 0 or x - T[n - 1] < 2.2]
            if run: stood["strike" if nxt else "none", p[a]["role"]].append(run[-1] - t)
        if not nxt: continue
        av = f"{c[3]}.{c[4]}"; A = pos(av, t, 4); row = []
        for a in p:
            v = pos(a, t, 2.5)
            d = math.hypot(v[1] - A[1], v[2] - A[2]) if v and A else None
            T = [round(x - t, 1) for x in tick[a] if t <= x <= nxt[0][0] + 6]
            row.append(f"{p[a]['spec'].split('-')[1][:5]} {'?' if d is None else round(d)}yd {T[-1] if T else '-'}")
            if d is not None: allyd.append((p[a]["role"], d))
        w = collections.Counter()
        for x, s, n in dmg:
            if t <= x <= nxt[0][0]: w[p.get(s, p.get(own.get(s), {"spec": "?-?"}))["spec"].split("-")[1][:5]] += n
        tl = sum(w.values()) or 1
        print(f"  tomb {t:.0f}, strike +{nxt[0][0]-t:.1f}:", "; ".join(row), "| tomb damage", {k: f"{100*n/tl:.0f}%" for k, n in w.most_common()})
print(dict(tot))
for ro in ("tank", "healer", "dps"):
    d = sorted(x for a, x in allyd if a == ro)
    if d: print("yd to the Avatar as the tomb comes", ro, "n", len(d), "median", round(st.median(d), 1), "beyond 13.5 yd", sum(x > 13.5 for x in d))
for k, v in sorted(stood.items()): print("last tick s after the cast", k, "n", len(v), "median", round(st.median(v), 1), "p90", round(sorted(v)[int(.9 * (len(v) - 1))], 1))
