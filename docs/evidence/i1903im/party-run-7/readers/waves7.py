"""waves.py DB:RUN ...: the waves side by side, one line a party for its first gather and one for its second, from the stand: the first 60 s (or to the last creature):
creatures, party damage a second, seconds to half the creatures dead, lowest health of the tank and of the others, deaths, melee out of reach from 10 s on, pool ticks,
escapes from Rotten Ground and how many ended out of reach of every creature; then the medians."""
import sys, pathlib
src = pathlib.Path("/home/accoleon/wowmidnight/stacks/active/i1903im/tree/docs/evidence/i1903ib/readers/refs.py").read_text().split("def load(")[0]; ARGS = sys.argv[1:]; sys.argv = sys.argv[:1]; exec(src)
import json, collections as C
for spec in ARGS:
    O = M.Ours(spec); pool = []; print(f"== {spec.rsplit('/', 1)[-1]}")
    for P in (O.parties(20) + O.parties(24)):
        tank = P.tank(); mem = list(P.members); ch = [(c, e) for c, e in sorted(P.chains().items(), key=lambda x: x[1]["begin"] or 0) if e["stand"]]
        for k, (c, e) in enumerate(ch[:2], 1):
            S = e["stand"]; R = [(t, g, f, y, x, yy, json.loads(p)) for t, g, f, y, x, yy, p in O.q(f"select t, guid, feature, type, x, y, payload from event where guid in ({','.join(map(str, mem))}) and run_id=? and t between ? and ? and (feature in ('avoid','damage','boon') or type='stand_pack') order by t, id", P.run, S - 5000, S + 60000)]
            packs = [(t, [tuple(float(v) for v in u.split(":")[1:3]) for u in d["units"].split(";") if u]) for t, h, f, y, _, _, d in R if h == tank and y == "stand_pack" and t >= S and d["chain"] == c]
            if not packs: continue
            n0 = max(len(u) for _, u in packs); half = next(((t - S) / 1000 for t, u in packs if t > S + 5000 and len(u) <= n0 / 2), None); T1 = max(t for t, u in packs); pos = C.defaultdict(list); low = C.defaultdict(lambda: 100.0); dmg = ticks = 0; esc = [0, 0, 0]
            for t, g, f, y, x, yy, d in R:
                if x is not None: pos[g].append((t, x, yy))
                if t < S or t > T1: continue
                if f == "damage" and y == "done" and d.get("target_entry"): dmg += d["amount"]
                if f == "damage" and y == "taken":
                    if d.get("max_hp"): low[g] = min(low[g], 100 * d["hp"] / d["max_hp"])
                    ticks += d["spell"] == TICK and d["damage"] + d["absorbed"] > 0
                if f == "avoid" and d.get("spell_id") == TICK and d.get("chosen") not in (None, "refused") and P.members[g]["spec"].startswith(MELEE) and g != tank and t >= S + 10000:
                    u = min(packs, key=lambda q: abs(q[0] - t))[1]; esc[0] += 1; esc[1] += bool(u) and min(math.dist((d["spot_x"], d["spot_y"]), v) for v in u) > 7; esc[2] += bool(d.get("close"))
            o = nn = 0
            for g in mem:
                if g == tank or not P.members[g]["spec"].startswith(MELEE): continue
                v = pos[g]
                for t, u in packs:
                    if t < S + 10000 or len(u) < 3: continue
                    i = bisect.bisect_left(v, (t,)); q = min(v[max(0, i - 1):i + 1], key=lambda q: abs(q[0] - t), default=None)
                    if q and abs(q[0] - t) <= 700: nn += 1; o += min(math.dist(q[1:3], w) for w in u) > 7
            dead = [f"{P.members[g]['name'][:4]} {(t - S) / 1000:.0f}" for g in mem for t in P.deaths[g] if S - 20000 <= t <= T1]; oth = min([v for g, v in low.items() if g != tank], default=100); row = (k, n0, dmg / max(1, (T1 - S) / 1000) / 1e6, half, low[tank], oth, len(dead), o / nn if nn else None, ticks, *esc, (T1 - S) / 1000); pool.append(row)
            print(f"  {P.suffix} gather {k}: {n0} creatures, read {row[-1]:.0f} s, damage {row[2]:.1f} M/s, half dead {f'{half:.0f} s' if half else '-'}, lowest tank {row[4]:.0f} others {oth:.0f}, deaths {dead}, melee out of reach {f'{row[7]:.0%}' if nn else '-'}, ticks {ticks}, escapes {esc[0]}, spot over 7 yd from every creature {esc[1]}, close spots {esc[2]}")
    for k in (1, 2):
        w = [r for r in pool if r[0] == k]
        if w: print(f"  gather {k}: {len(w)}; median damage {med([r[2] for r in w]):.2f} M/s, half dead {med([r[3] for r in w if r[3]]):.0f} s, lowest tank {med([r[4] for r in w]):.0f} (worst {min(r[4] for r in w):.0f}), others {med([r[5] for r in w]):.0f} ({min(r[5] for r in w):.0f}), with a death {sum(r[6] > 0 for r in w)}, melee out of reach {med([r[7] for r in w if r[7] is not None]):.0%} (mean {mean([r[7] for r in w if r[7] is not None]):.0%}), ticks {med([r[8] for r in w])}, escapes {sum(r[9] for r in w)}, out of reach {sum(r[10] for r in w)}, close {sum(r[11] for r in w)}")
