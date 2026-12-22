"""ours.py DB[:RUN,..] ...: our +24 tanks at the first two gathers' stands, the 45 s from the stand, as refs.py reads the references: path, movement, pools at the
pack, the melee dealers' reach, casts and damage; then what a pool costs: the members' escapes from Rotten Ground (`Combat.avoid.hazard`) with the casts and the
damage of the 3 s from each against the member's other seconds of the window, and the damage the pools do."""
import sys, re, pathlib, collections as C
src = pathlib.Path(__file__).with_name("refs.py").read_text().split("def load(")[0]; ARGS = sys.argv[1:]; sys.argv = sys.argv[:1]; exec(src)
import json; DETAIL = "--detail" in ARGS; TO2 = "--short" not in ARGS; ARGS = [a for a in ARGS if not a.startswith("--")]
tot = []; ESC = C.defaultdict(lambda: [0, 0, 0.0, 0.0, 0, 0.0]); steps = C.Counter(); stepyd = C.defaultdict(list)
for spec in ARGS:
    O = M.Ours(spec)
    for P in O.parties(24):
        tank = P.tank(); mem = list(P.members); chains = [(c, e) for c, e in sorted(P.chains().items(), key=lambda x: x[1]["begin"] or 0) if e["stand"]]
        for k, (c, e) in enumerate(chains[:2], 1):
            S = e["stand"]; W1 = S + int(WIN * 1000)
            R = [(t, g, f, y, x, yy, json.loads(p)) for t, g, f, y, x, yy, p in O.q(f"select t, guid, feature, type, x, y, payload from event where guid in ({','.join(map(str, mem))}) and run_id=? and t between ? and ? order by t, id", P.run, S - 6000, W1)]
            packs = [(t, d) for t, g, f, y, _, _, d in R if g == tank and f == "pull" and y == "stand_pack" and t >= S and d["chain"] == c]
            if len(packs) < 8: continue
            pos = C.defaultdict(list)
            for t, g, f, y, x, yy, d in R:
                if x is not None: pos[g].append((t, x, yy))
            def at(g, t, tol=700):
                v = pos[g]; i = bisect.bisect_left(v, (t,)); b = [q for q in v[max(0, i - 1):i + 1] if abs(q[0] - t) <= tol]
                return min(b, key=lambda q: abs(q[0] - t)) if b else None
            pools = []; ticks = []; swings = [0, 0]; taken = C.Counter(); low = C.defaultdict(lambda: 100.0)
            for t, g, f, y, x, yy, d in R:
                if f != "damage" or y != "taken": continue
                if d["spell"] == HIT and x is not None: pools.append((t + 1000, x, yy))
                if t < S: continue
                taken[d["spell"] if d["spell"] in (HIT, TICK) else 0] += d["damage"]
                if d.get("max_hp"): low[g] = min(low[g], 100 * d["hp"] / d["max_hp"])
                if d["spell"] == TICK and d["damage"] + d["absorbed"] > 0: ticks.append((t, g))
                if g == tank and d["kind"] == "melee": swings[not d["front"]] += 1
            rows = []
            for t, d in packs:
                U = [tuple(float(v) for v in u.split(":")[1:4]) + (u.split(":")[4],) for u in d["units"].split(";") if u]; tp = (d["tank_x"], d["tank_y"])
                near = [u for u in U if math.dist(u[:2], tp) <= 30]; live = [p for p in pools if p[0] <= t <= p[0] + LIFE * 1000]
                cen = (mean([u[0] for u in near]), mean([u[1] for u in near])) if near else tp
                r = {"t": (t - S) / 1000, "ms": t, "x": tp[0], "y": tp[1], "o": d["tank_o"], "n": len(near), "w8": sum(math.dist(u[:2], tp) <= 8 for u in near), "beh": sum(math.dist(u[:2], tp) <= 8 and ang(tp, u, d["tank_o"]) > 90 for u in near),
                     "spr": mean([math.dist(u[:2], cen) for u in near]) if near else None, "live": len(live), "tankpool": min([math.dist(p[1:3], tp) for p in live], default=99), "cenpool": sum(math.dist(p[1:3], cen) <= 8 for p in live), "gate": d["gate"], "reach": [], "on": 0, "hp": d["tank_hp_pct"]}
                for g in mem:
                    if g == tank or not P.members[g]["spec"].startswith(MELEE): continue
                    m = at(g, t)
                    if m and near: r["reach"].append(min(math.dist(m[1:3], u[:2]) for u in near) > 7); r["on"] += any(math.dist(p[1:3], m[1:3]) <= REACH for p in live)
                rows.append(r)
            for i, r in enumerate(rows):
                a, b = rows[max(0, i - 1)], rows[min(len(rows) - 1, i + 1)]; dt = b["t"] - a["t"]; L = math.dist((a["x"], a["y"]), (b["x"], b["y"])); r["v"] = L / dt if 0.3 <= dt <= 2.5 else None
                r["d"] = M.rel_deg(math.atan2(b["y"] - a["y"], b["x"] - a["x"]) - r["o"]) if r["v"] and r["v"] >= 1 else None
            rows = [r for r in rows if r["n"] >= 3 or r["t"] < 8]; end = rows[-1]["t"]; mv = [r for r in rows if r["v"] is not None and r["v"] >= 1.5]; sd = [r for r in rows if r["v"] is not None and r["v"] < 1.5]
            pth = path([(r["x"], r["y"]) for r in rows]); net = max(math.dist((r["x"], r["y"]), (rows[0]["x"], rows[0]["y"])) for r in rows); mel = [g for g in mem if g != tank and P.members[g]["spec"].startswith(MELEE)]
            casts = {g: [x[0] for x in M.dedupe_casts(M.our_casts(P, g, S, S + int(end * 1000), M.ALL_SOURCES))] for g in mem}
            dmg = {g: [(t, d["amount"]) for t, h, f, y, _, _, d in R if h == g and f == "damage" and y == "done" and d.get("target_entry") and t >= S] for g in mem}
            sec = lambda rs: {round(r["ms"] / 500) for r in rs}; cps = lambda rs: sum(round(t / 500) in sec(rs) for g in mel for t in casts[g]) / max(1, len(sec(rs)) / 2) / max(1, len(mel))
            dps = lambda rs: sum(a for g in mem for t, a in dmg[g] if round(t / 500) in sec(rs)) / max(1, len(sec(rs)) / 2) / 1e6
            dirs = [M.direction_class(r["d"]) for r in mv if r["d"] is not None]; dead = [g for g in mem if any(S <= t <= S + end * 1000 for t in P.deaths[g])]
            tot.append(dict(k=k, pth=pth, end=end, mv=len(mv) / max(1, len(mv) + len(sd)), pools=sum(S - 5000 <= p[0] <= S + end * 1000 for p in pools), ticks=len([1 for t, _ in ticks if t <= S + end * 1000]), cen=mean([r["cenpool"] for r in rows]), on=mean([r["on"] / len(r["reach"]) for r in rows if r["reach"]]),
                       reach=mean([x for r in rows for x in r["reach"]]), cps=mean([cps(rows)]), cmv=cps(mv), csd=cps(sd), dps=dps(rows), beh=swings[1] / max(1, sum(swings)), spr=med([r["spr"] for r in rows if r["spr"]]), w8=mean([r["w8"] / r["n"] for r in rows if r["n"]]), low=low[tank], dead=len(dead), fwd=dirs.count("forward"), stf=dirs.count("strafe"), bck=dirs.count("back"),
                       tick=taken[TICK] / max(1, sum(taken.values())), hit=taken[HIT] / max(1, sum(taken.values())), pack=max(r["n"] for r in rows)))
            r = tot[-1]
            for t, g, f, y, _, _, d in R:
                if t >= S and g == tank and f == "pull" and y == "stand" and d.get("chain") == c: steps[d["result"] + (":" + d["kind"] if d["result"] == "step_cut" else "")] += 1
            for r2 in rows: steps["gate " + r2["gate"]] += 1
            if DETAIL: print(f"{O.label} run {P.run} {P.suffix} gather {k}: " + ", ".join(f"{a} {b:.2f}" if isinstance(b, float) else f"{a} {b}" for a, b in r.items()))
            for g in mem:   # escapes from Rotten Ground: a run of hazard rows until `clear`
                H = [(t, d) for t, h, f, y, _, _, d in R if h == g and f == "avoid" and y == "hazard" and S <= t <= S + end * 1000]; spans = []; cur = None
                for t, d in H:
                    if d.get("what") == "clear":
                        if cur: spans.append((cur, t)); cur = None
                    elif d.get("spell_id") == TICK and cur is None: cur = t
                if cur: spans.append((cur, min(cur + 3000, S + end * 1000)))
                E3 = [(a, a + 3000) for a, _ in spans]; inn = lambda t: any(a <= t < b for a, b in E3); L = sum(1 for t in range(int(S), int(S + end * 1000), 100) if inn(t)) / 10; ro = P.members[g]["spec"]
                Z = ESC[ro]; Z[0] += len(spans); Z[1] += sum(inn(t) for t in casts[g]); Z[2] += L; Z[3] += sum(a for t, a in dmg[g] if inn(t)); Z[4] += sum(not inn(t) for t in casts[g]); Z[5] += end - L; ESC[ro + " dmg"][3] += sum(a for t, a in dmg[g] if not inn(t))
for k in (1, 2):
    w = [r for r in tot if r["k"] == k]
    if not w: continue
    g = lambda f: med([r[f] for r in w])
    print(f"gather {k}: {len(w)}; median: pack {g('pack')}, read {g('end'):.0f} s, path {g('pth'):.0f} yd (a second {med([r['pth'] / r['end'] for r in w]):.1f}), moving {g('mv'):.0%}, pools {g('pools')}, ticks {g('ticks')} (range {min(r['ticks'] for r in w)}-{max(r['ticks'] for r in w)}), pools within 8 yd of the pack {g('cen'):.1f}, melee in a pool {g('on'):.0%}, melee out of reach {g('reach'):.0%}, spread {g('spr'):.1f}, within 8 {g('w8'):.0%}")
    print(f"   melee casts/s {g('cps'):.2f} (tank moving {g('cmv'):.2f}, standing {g('csd'):.2f}), party damage M/s {g('dps'):.1f}; swings from behind {mean([r['beh'] for r in w]):.1%}; directions forward {sum(r['fwd'] for r in w)} strafe {sum(r['stf'] for r in w)} back {sum(r['bck'] for r in w)}; share of the party's damage taken: ticks {mean([r['tick'] for r in w]):.1%}, throws {mean([r['hit'] for r in w]):.1%}; tank lowest {g('low'):.0f}; with a death {sum(r['dead'] > 0 for r in w)}")
    for f in ("pth", "cen", "mv", "reach"):
        x = [r[f] / (r["end"] if f == "pth" else 1) for r in w]
        if len(x) > 6 and st.pstdev(x) > 0: print(f"   correlation of {f}: with party damage {st.correlation(x, [r['dps'] for r in w]):+.2f}, melee casts {st.correlation(x, [r['cps'] for r in w]):+.2f}, ticks {st.correlation(x, [float(r['ticks']) for r in w]):+.2f}")
print("escapes from Rotten Ground, by spec: number (a gather), casts/s in the 3 s from it against the other seconds, damage M/s the same")
for s, z in sorted(ESC.items()):
    if s.endswith(" dmg") or not z[2]: continue
    print(f"   {s:20} {z[0]} ({z[0] / len(tot):.1f}), seconds {z[2] / len(tot):.1f} a gather, casts {z[1] / z[2]:.2f} against {z[4] / z[5]:.2f}, damage {z[3] / z[2] / 1e6:.2f} against {ESC[s + ' dmg'][3] / z[5] / 1e6:.2f}")
print("stand lane rows", steps.most_common(40))
