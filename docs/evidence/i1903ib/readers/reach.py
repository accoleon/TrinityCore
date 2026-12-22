"""reach.py DB[:RUN,..] ...: why a melee dealer of ours has no creature within 7 yd in the 45 s from the first gather's stand: each half second out of reach by
the member's state (an open escape and from what, how long since it cleared, moving), and whether a spot within 5 yd of a living creature was free of every pool."""
import sys, pathlib
src = pathlib.Path(__file__).with_name("refs.py").read_text().split("def load(")[0]; ARGS = sys.argv[1:]; sys.argv = sys.argv[:1]; exec(src)
import json, collections as C
why = C.Counter(); N = 0; free = C.Counter(); esc = C.defaultdict(list); chosen = C.Counter(); far = C.Counter(); byT = C.defaultdict(lambda: [0, 0]); rate = C.defaultdict(lambda: [0, 0.0, 0.0]); byP = C.defaultdict(lambda: [0, 0, 0, 0.0]); whyL = C.Counter()
for spec in ARGS:
    O = M.Ours(spec)
    for P in O.parties(24):
        tank = P.tank(); ch = [(c, e) for c, e in sorted(P.chains().items(), key=lambda x: x[1]["begin"] or 0) if e["stand"]]
        if not ch: continue
        c, e = ch[0]; S = e["stand"]; W1 = S + 45000; mem = list(P.members)
        R = [(t, g, f, y, x, yy, json.loads(p)) for t, g, f, y, x, yy, p in O.q(f"select t, guid, feature, type, x, y, payload from event where guid in ({','.join(map(str, mem))}) and run_id=? and t between ? and ? order by t, id", P.run, S - 6000, W1)]
        pos = C.defaultdict(list); pools = [(t + 1000, x, y2) for t, g, f, y, x, y2, d in R if f == "damage" and y == "taken" and d["spell"] == HIT and x is not None]
        for t, g, f, y, x, yy, d in R:
            if x is not None: pos[g].append((t, x, yy))
        for g in mem:
            if g == tank or not P.members[g]["spec"].startswith(MELEE): continue
            cs = [x[0] for x in M.dedupe_casts(M.our_casts(P, g, S, W1, M.ALL_SOURCES))]; dm = [(t, d["amount"]) for t, h, f, y, _, _, d in R if h == g and f == "damage" and y == "done" and d.get("target_entry") and t >= S]; orders = [(t, d) for t, h, f, y, _, _, d in R if h == g and f == "order"]
            hz = [(t, d) for t, h, f, y, _, _, d in R if h == g and f == "avoid" and y == "hazard"]
            for t, d in hz:
                if d.get("spell_id") == TICK and t >= S: esc["victim_yd"].append(d.get("victim_yd") or 0); esc["over"].append((d.get("victim_yd") or 0) > (d.get("limit_yd") or 0)); chosen[d.get("chosen")] += 1
            for t, h, f, y, _, _, d in R:
                if h != tank or f != "pull" or y != "stand_pack" or t < S or d["chain"] != c: continue
                U = [tuple(float(v) for v in u.split(":")[1:4]) for u in d["units"].split(";") if u]; tp = (d["tank_x"], d["tank_y"]); v = pos[g]; i = bisect.bisect_left(v, (t,)); q = min(v[max(0, i - 1):i + 1], key=lambda q: abs(q[0] - t), default=None)
                if len(U) < 3 or not q or abs(q[0] - t) > 700: continue
                N += 1; m = q[1:3]; near = min(math.dist(m, u[:2]) for u in U)
                b = byT[int((t - S) / 5000) * 5]; b[0] += 1; b[1] += near > 7; z = rate[near > 7]; z[0] += 1; z[1] += sum(t - 250 <= x < t + 250 for x in cs); z[2] += sum(a for x, a in dm if t - 250 <= x < t + 250)
                if t - S >= 10000:
                    cen = (mean([u[0] for u in U]), mean([u[1] for u in U])); k = sum(math.dist(p[1:3], cen) <= 8 for p in pools if p[0] <= t <= p[0] + 20000); q2 = byP[min(k, 4)]; q2[0] += 1; q2[1] += near > 7; q2[2] += sum(t - 250 <= x < t + 250 for x in cs); q2[3] += sum(a for x, a in dm if t - 250 <= x < t + 250)
                if near <= 7: continue
                last = next((x for x in reversed(hz) if x[0] <= t), None); live = [p[1:3] for p in pools if p[0] - 1000 <= t <= p[0] + 20000]
                st_ = "no escape before" if not last else f"escape open from {last[1].get('spell') or last[1].get('source') or last[1].get('what')}" if last[1].get("what") != "clear" else "cleared under 2 s ago" if t - last[0] < 2000 else "cleared 2 s and more ago"
                why[st_] += 1; whyL[st_] += t - S >= 10000; far[min(30, int(near) // 5 * 5)] += 1
                w8 = [u for u in U if math.dist(u[:2], tp) <= 8] or U
                spots = [(u[0] + r * math.cos(a / 8 * math.pi), u[1] + r * math.sin(a / 8 * math.pi)) for u in w8 for r in (1.5, 3, 5) for a in range(16)]; ok = [s for s in spots if all(math.dist(s, p) > 4.5 for p in live)]
                on = sum(1 for p in live if math.dist(p, tp) <= 8); free["free spot in reach" if ok else "none"] += 1; free[f"share of spots free {int(len(ok) / len(spots) * 4) * 25}%+"] += 1
print(f"melee samples {N}, out of reach {sum(why.values())} ({sum(why.values()) / N:.0%})"); print("state", why.most_common(12)); print("yards to the nearest creature", sorted(far.items())); print("spots within 5 yd of the pack at the tank, clear of every pool", free.most_common())
print(f"escape rows from Rotten Ground {len(esc['victim_yd'])}: chosen {chosen.most_common(6)}, victim_yd of the spot median {med(esc['victim_yd']):.1f}, beyond the member's limit {mean(esc['over']):.0%}")
print("out of reach by seconds from the stand", {k: f"{b / a:.0%}" for k, (a, b) in sorted(byT.items())})
for k, (n, c_, d_) in sorted(rate.items()): print(f"{'out of' if k else 'in'} reach: casts/s {c_ / n * 2:.2f}, damage M/s {d_ / n * 2 / 1e6:.2f}")
print("from 10 s: state", whyL.most_common()); print("from 10 s, by the pools lying within 8 yd of the pack's centre (4: 4 and more)")
for k, (n, o, c_, d_) in sorted(byP.items()): print(f"  {k}: {n} samples, out of reach {o / n:.0%}, casts/s {c_ / n * 2:.2f}, damage M/s {d_ / n * 2 / 1e6:.2f}")
