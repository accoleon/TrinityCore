"""refs.py [RUN ...]: the reference tanks' movement in the 45 s from the stand of the first two gathers (Warcraft Logs positions through
mplus-compare's reader): path, bouts of movement with their pools, the pack while it moves and stands, the melee dealers' casts and reach."""
import sys, math, bisect, statistics as st, importlib.machinery, importlib.util, os
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight"); sys.path[:0] = [ROOT + "/tools/lib"]
l = importlib.machinery.SourceFileLoader("mplus_compare", ROOT + "/tools/mplus-compare/mplus-compare"); s = importlib.util.spec_from_loader("mplus_compare", l)
M = importlib.util.module_from_spec(s); sys.modules["mplus_compare"] = M; l.exec_module(M)
RUNS = sys.argv[1:] or ["26135323", "24884139", "22537757", "22980036", "27700909", "27681167", "26582959", "27596246"]
HIT, TICK, LIFE, REACH, WIN = 1297699, 1297701, 20.0, 4.0, 45.0
MELEE = ("Rogue", "Warrior", "DemonHunter-Havoc", "Druid-Feral", "Monk-Windwalker", "Paladin-Retribution", "DeathKnight", "Shaman-Enhancement", "Hunter-Survival")
med = lambda v: st.median(v) if v else float("nan")
mean = lambda v: st.mean(v) if v else float("nan")
def ang(a, b, f): return abs(M.rel_deg(math.atan2(b[1] - a[1], b[0] - a[0]) - f))
def path(pts):
    n, last = 0.0, None
    for p in pts:
        if last is None: last = p; continue
        d = math.dist(p, last)
        if d > 1: n += d; last = p
    return n
def load(run, cache):
    R = M.resolve_ref(run, cache)            # the logged facing is the orientation's negative (facing_sign.py)
    for v in R.positions().values():
        for q in v: q[3] = -q[3]
    return R
pool = {"mv": [], "st": []}; allb = []; tot = []; BYP = {i: [0, 0, 0, 0] for i in range(5)}
cache = M.WclCache(M.runtime_root() / "cache" / "warcraftlogs")
for run in RUNS:
    R = load(run, cache); pl = R.players(); act, _ = R.master(); fr = set(pl) | set(R.owner()); T = R.by_role("tank")[0]; tk = f"{T}.0"; P = R.positions()
    hostile = [k for k in P if act.get(int(k.split(".")[0]), {}).get("type") == "NPC" and int(k.split(".")[0]) not in fr]
    taken = R.events("DamageTaken", "Friendlies", check=False); casts = R.events("Casts", "Friendlies", check=False); done = R.events("DamageDone", "Friendlies", check=False)
    first = {}
    for e in done:
        if e["type"] == "damage" and e.get("targetID") not in fr: first.setdefault(f'{e["targetID"]}.{e.get("targetInstance", 0)}', R.fs(e["timestamp"]))
    pools, ticks = [], []
    for e in taken:
        t = R.fs(e["timestamp"])
        if e.get("abilityGameID") == HIT and (p := R.near(f'{e["targetID"]}.0', t, 1.0)): pools.append((t + 1, p[1], p[2], e["targetID"]))
        if e.get("abilityGameID") == TICK: ticks.append((t, e["targetID"]))
    for k, g in enumerate(M.ref_gathers(R, 8)[:2], 1):
        c = sorted(v for v in first.values() if g["contact"] - 1 <= v <= g["last_contact"] + 1); t80 = c[int(0.8 * (len(c) - 1))]
        S = next((x / 2 for x in range(int(t80 * 2), int(t80 * 2) + 80) if (a := R.speed(tk, x / 2)) is not None and a < 7.5 and (b := R.speed(tk, x / 2 + 1)) is not None and b < 7.5), None)
        if S is None: print(run, "gather", k, "no stand"); continue
        rows = []
        for i in range(int(WIN * 2) + 1):
            t = S + i / 2; tp = R.near(tk, t, 0.6)
            if not tp: continue
            v, d = M.tank_motion(R, tk, t); n30, w8, beh, spr, cd, ca = M.pack_around(R, tp, hostile, t); live = [p for p in pools if p[0] <= t <= p[0] + LIFE]
            near = [q for h in hostile if (q := R.near(h, t, 0.6)) and q[4] > 0 and math.dist(q[1:3], tp[1:3]) <= 30]
            cen = (mean([q[1] for q in near]), mean([q[2] for q in near])) if near else tp[1:3]
            r = {"t": t - S, "v": v, "d": d, "n": n30, "w8": w8, "beh": beh, "spr": spr, "ca": ca, "x": tp[1], "y": tp[2], "hp": 100 * tp[4] / max(1, tp[5]), "tankpool": min([math.dist(p[1:3], tp[1:3]) for p in live], default=99),
                 "cenpool": sum(math.dist(p[1:3], cen) <= 8 for p in live), "live": len(live), "on": 0, "reach": []}
            for a, q in pl.items():
                if a == T or not q["spec"].startswith(MELEE): continue
                m = R.near(f"{a}.0", t, 0.6)
                if m and near: r["reach"].append(min(math.dist(m[1:3], q2[1:3]) for q2 in near) > 7.0); r["on"] += any(math.dist(p[1:3], m[1:3]) <= REACH for p in live)
            rows.append(r)
        rows = [r for r in rows if r["n"] >= 3 or r["t"] < 8]
        end = rows[-1]["t"]
        share = [sum(e.get("amount", 0) + e.get("absorbed", 0) for e in taken if S <= R.fs(e["timestamp"]) <= S + end and e.get("targetID") in pl and (a is None or e.get("abilityGameID") == a)) for a in (TICK, HIT, None)]
        for r in rows:
            if r["t"] >= 10: q = BYP[min(r["cenpool"], 4)]; q[0] += len(r["reach"]); q[1] += sum(r["reach"]); q[2] += sum(1 for e in casts if e["type"] == "cast" and e["sourceID"] in pl and e["sourceID"] != T and pl[e["sourceID"]]["spec"].startswith(MELEE) and abs(R.fs(e["timestamp"]) - S - r["t"]) <= 0.25); q[3] += r["on"]
        mv = [r for r in rows if r["v"] is not None and r["v"] >= 1.5]; sd = [r for r in rows if r["v"] is not None and r["v"] < 1.5]
        pts = [(q[1], q[2]) for q in P[tk] if S <= q[0] <= S + end]; pth = path(pts)
        off = next((r["t"] for r in rows if math.dist((r["x"], r["y"]), (rows[0]["x"], rows[0]["y"])) > 4), None); net = max(math.dist((r["x"], r["y"]), (rows[0]["x"], rows[0]["y"])) for r in rows)
        bouts = []; cur = []
        for r in rows:
            if r["v"] is not None and r["v"] >= 1.5: 
                if cur and r["t"] - cur[-1]["t"] > 1.01: bouts.append(cur); cur = []
                cur.append(r)
        if cur: bouts.append(cur)
        mel = [a for a, q in pl.items() if a != T and q["spec"].startswith(MELEE)]; secs = lambda rs: {round((S + r["t"]) * 2) for r in rs}
        cps = lambda rs: sum(1 for e in casts if e["type"] == "cast" and e["sourceID"] in mel and round(R.fs(e["timestamp"]) * 2) in secs(rs)) / max(1, len(secs(rs)) / 2) / max(1, len(mel))
        dps = lambda rs: sum(e.get("amount", 0) + e.get("absorbed", 0) for e in done if e["type"] == "damage" and e.get("sourceID") in fr and round(R.fs(e["timestamp"]) * 2) in secs(rs)) / max(1, len(secs(rs)) / 2) / 1e6
        hits = [e for e in taken if e.get("targetID") == T and e.get("abilityGameID") == 1 and S <= R.fs(e["timestamp"]) <= S + end]; fb = [0, 0]; av = [0, 0]
        for e in hits:
            t = R.fs(e["timestamp"]); a = R.near(tk, t, 0.6); b = R.near(f'{e["sourceID"]}.{e.get("sourceInstance", 0)}', t, 0.6)
            if a and b and math.dist(a[1:3], b[1:3]) > 0.5: i = ang(a[1:3], b[1:3], a[3]) > 90; fb[i] += 1; av[i] += e.get("hitType") in (7, 8)
        tk5 = [(t, a) for t, a in ticks if S <= t <= S + end]; np = [p for p in pools if S - 5 <= p[0] <= S + end]
        print(f"== {run} +{R.record.get('level') or R.record.get('key_level') or '?'} {pl[T]['spec']} gather {k}: stand {S:.1f}, read {end:.0f} s, pack {max(r['n'] for r in rows)}; path {pth:.0f} yd, first 4 yd off at {off}, farthest {net:.0f} yd; moving {len(mv) / max(1, len(mv) + len(sd)):.0%}")
        print(f"   pools {len(np)}, ticks {len(tk5)} (tank {sum(a == T for _, a in tk5)}); pools within 8 yd of the pack's centre, mean: moving {mean([r['cenpool'] for r in mv]):.1f} standing {mean([r['cenpool'] for r in sd]):.1f}; melee standing in a pool, share of samples {mean([r['on'] / max(1, len(r['reach'])) for r in rows if r['reach']]):.0%}")
        print(f"   pack moving/standing: spread {med([r['spr'] for r in mv if r['spr']]):.1f}/{med([r['spr'] for r in sd if r['spr']]):.1f} yd, within 8 {mean([r['w8'] / r['n'] for r in mv if r['n']]):.0%}/{mean([r['w8'] / r['n'] for r in sd if r['n']]):.0%}, behind {mean([r['beh'] / max(1, r['w8']) for r in mv]):.0%}/{mean([r['beh'] / max(1, r['w8']) for r in sd]):.0%}")
        dirs = [M.direction_class(r["d"]) for r in mv if r["d"] is not None]
        print(f"   direction moving: forward {dirs.count('forward')}, strafe {dirs.count('strafe')}, back {dirs.count('back')}; tank swings front {fb[0]} (avoided {av[0]}), behind {fb[1]} (avoided {av[1]})")
        print(f"   melee casts/s moving {cps(mv):.2f} standing {cps(sd):.2f}; out of reach {mean([x for r in mv for x in r['reach']]):.0%}/{mean([x for r in sd for x in r['reach']]):.0%}; party damage M/s {dps(mv):.1f}/{dps(sd):.1f}; damage taken from ticks {share[0] / share[2]:.1%}, throws {share[1] / share[2]:.1%}; tank health low {min(r['hp'] for r in rows):.0f}")
        for b in bouts:
            L = path([(r["x"], r["y"]) for r in b]); 
            if L < 4: continue
            a, z = b[0], b[-1]; dd = [M.direction_class(r["d"]) for r in b if r["d"] is not None]; dur = z["t"] - a["t"] + 0.5
            print(f"     bout {a['t']:5.1f} s for {dur:4.1f} s, {L:4.0f} yd ({L / dur:.1f} yd/s) {max(set(dd), key=dd.count) if dd else '-':8} nearest pool to the tank {a['tankpool']:.0f} -> {z['tankpool']:.0f} yd, pools at the pack {a['cenpool']} -> {z['cenpool']} of {z['live']}, behind {mean([r['beh'] for r in b]):.1f} of {mean([r['w8'] for r in b]):.1f}, spread {a['spr'] or 0:.1f} -> {z['spr'] or 0:.1f}")
            allb.append((run, k, a, z, L, dur, dd))
        tot.append((run, k, pth, off, len(tk5), cps(mv), cps(sd), dps(mv), dps(sd), len(np), pth / max(1, end)))
B = allb; cl = lambda w, f: sum(f(r) for r in w)
print(f"\npooled: {len(B)} bouts of 4 yd and more, median {med([b[4] for b in B]):.0f} yd in {med([b[5] for b in B]):.1f} s; begun within 4 yd of a pool {sum(b[2]['tankpool'] <= 4 for b in B)}, within 8 {sum(b[2]['tankpool'] <= 8 for b in B)}, no pool lying {sum(b[2]['live'] == 0 for b in B)}; pools at the pack fewer at the end {sum(b[3]['cenpool'] < b[2]['cenpool'] for b in B)}, same {sum(b[3]['cenpool'] == b[2]['cenpool'] for b in B)}, more {sum(b[3]['cenpool'] > b[2]['cenpool'] for b in B)}")
for k, (n, o, c_, on) in BYP.items(): print(f"from 10 s, {k} pools within 8 yd of the pack's centre: {n} melee samples, out of reach {o / max(1, n):.0%}, casts/s {c_ / max(1, n) * 2:.2f}, standing in a pool {on / max(1, n):.0%}")
print(f"path against ticks over the first gathers: correlation {st.correlation([r[2] for r in tot if r[1] == 1], [r[4] for r in tot if r[1] == 1]):+.2f}; out of 8, second gathers {st.correlation([r[2] for r in tot if r[1] == 2], [r[4] for r in tot if r[1] == 2]):+.2f}")
print("gathers: path/s against ticks", [(r[0][-4:], r[1], round(r[2]), r[4], r[9]) for r in tot]); print(f"melee casts/s moving {mean([r[5] for r in tot]):.2f} standing {mean([r[6] for r in tot]):.2f}; party damage {mean([r[7] for r in tot]):.1f}/{mean([r[8] for r in tot]):.1f}")
