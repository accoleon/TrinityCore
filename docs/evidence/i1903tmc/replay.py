"""replay.py DB... [--reserve S] [--out FILE]: every Glacial Tomb wave of the keys under the old orders (as played) and under the rule of `BotTargetPlan::LeftToArea`.
A tomb's loss under the rule: what members that did not aim at it dealt, for a dealer that did and is not ordered on it any more what its specialization deals to a tomb
it does not aim at (pooled over the sets); past the played end every member deals its pooled rate, aimed where the rule orders it. Freed by a cast as played.
A row per wave with a strike; totals after them."""
import sys, argparse, collections, bisect, statistics as st, math, json
from rates import load, hits, aims, aim_at, TOMB
p = argparse.ArgumentParser(); p.add_argument("db", nargs="+"); p.add_argument("--reserve", type=float, default=1.0); p.add_argument("--wave", action="store_true"); p.add_argument("--need", action="store_true"); a = p.parse_args()
STEP, PLAN, SPARE, SPEED, STRIKE_YD, LOW = 250, 500, .4, 7.0, 13.5, 50.0
KEYS, W = [], []
un, ai = collections.defaultdict(lambda: [0, 0.0]), collections.defaultdict(lambda: [0, 0.0])
for db in a.db:
    for c, inst, key, m, mem, unit, waves, fit in load(db):
        strikes = [t for (t, q) in c.execute("select t,payload from event_row where type='enemy_cast' and payload like '%1240280%'") if json.loads(q)["instance_id"] == inst]
        fights = c.execute("select begin_ms,end_ms from creature_combat where instance_id=?", (inst,)).fetchall()
        free = collections.defaultdict(list)
        for t, q in c.execute("select t,payload from event_row where instance_id=? and type='root_free'", (inst,)): free[inst].append(t)
        dbname = db.split("/")[-1][:3]
        for w, tombs in waves:
            end = max(e for _, _, e, *_ in tombs)
            H, A = hits(c, inst, w, end + 500), aims(c, inst, w, end + 500)
            pos = collections.defaultdict(list)
            for t, g, x, y, hp, mx in c.execute("select t,guid,x,y,hp,max_hp from member_sample where instance_id=? and t between ? and ?", (inst, w - 600, end + 600)): pos[g].append((t, x / 100, y / 100, 100 * hp / max(mx, 1)))
            av = {}
            for t, u, x, y in c.execute("select t,unit,x,y from creature_sample where instance_id=? and t between ? and ?", (inst, w - 600, w + 900)):
                if unit[u][0] == 241869: av[u] = (x / 100, y / 100)
            proj = collections.defaultdict(list)
            for t, g, loss, heal, ahead in c.execute("select h.t,u.low,h.loss_pct,h.heal_rate_pct_per_sec,h.look_ahead_ms from heal_projection h join unit u on u.id=h.member where h.instance_id=? and h.t between ? and ?", (inst, w - 1500, end)):
                proj[g].append((t, loss / 1000 / (ahead / 1000), heal / 1000))
            strike = next((t for t in strikes if w + 1000 < t < w + 10500), None)
            f = [q for q in fit if q[0] <= w]
            T, taken = [], set()
            for u, b, e, x, y, hp in tombs:
                near = sorted((min((math.hypot(q[1] - x, q[2] - y) for q in pos[g] if abs(q[0] - b) < 700), default=99), g) for g in mem if g not in taken)
                g = near[0][1] if near and near[0][0] < 4 else None
                taken.add(g)
                yd = min((math.hypot(x - q[0], y - q[1]) for q in av.values()), default=5.)
                tank = next((g2 for g2 in mem if mem[g2][1] == "tank"), None)
                tq = min((q for q in pos[tank]), key=lambda q: abs(q[0] - b), default=None)
                loss = collections.Counter()
                for h in H:
                    if h[2] == u: loss[(h[0] - b) // STEP, h[1]] += h[3]
                T.append(dict(u=u, b=b, end=e, hp=hp, g=g, yd=yd, tank=math.hypot(tq[1] - x, tq[2] - y) if tq else 99, loss=loss, dealt=sum(loss.values()), kill=sum(loss.values()) >= .97 * hp))
                for s in range((e - b) // STEP + 1):
                    for g2 in mem:
                        at = aim_at(A.get(g2, []), b + s * STEP + STEP // 2) == u
                        r = (ai if at else un)[mem[g2][2]]; r[0] += 1; r[1] += loss[s, g2]
            W.append(dict(set=dbname, key=key, at=(w - m) / 1000, w=w, T=T, A=A, pos=pos, proj=proj, strike=strike, fit=f[-1] if f else None, mem=mem,
                n=lambda t, F=fights: sum(1 for b, e in F if b <= t and (e or 1e18) > t)))
rate = lambda tab, spec: tab[spec][1] / max(tab[spec][0], 1)      # damage a STEP
def rule(w):
    """{tomb: (end s by the rule, aimed dealer seconds, ever short)}"""
    area = lambda n: .7 * w["fit"][1] * max(n, 1) ** (w["fit"][2] - 1) if w["fit"] else 0
    left = {t["u"]: t["hp"] for t in w["T"]}; out = {}; aimers = {}; aimed = 0
    gain = .3 * .28 * w["fit"][1]
    dealers = [g for g in w["mem"] if w["mem"][g][1] == "dps"]
    for s in range(0, 120):
        now = w["w"] + s * STEP
        live = [t for t in w["T"] if t["u"] in left and now >= t["b"] - 1]
        if not left: break
        if s % (PLAN // STEP) == 0:
            short = []
            for t in live:
                el = (now - t["b"]) / 1000
                A = (area(w["n"](now)) + t["hp"] - left[t["u"]]) / (1 + el)
                need = left[t["u"]] / max(A, 1)
                due = (w["strike"] - now) / 1000 - SPARE - (.1 + (STRIKE_YD - t["yd"]) / SPEED) if w["strike"] and t["yd"] < STRIKE_YD else None
                q = [r for r in w["proj"].get(t["g"], []) if r[0] <= now][-1:]
                hp = min(w["pos"].get(t["g"], []) or [(0, 0, 0, 100)], key=lambda r: abs(r[0] - now))[3]
                ahead = hp - (q[0][1] - q[0][2] if q else 0) * need
                isshort = t["tank"] > 9.5 or (due is not None and need + a.reserve > due) or ahead <= LOW
                byorder = t.get("byorder", 0)
                t["area"] = (area(w["n"](now)) + max(0, t["hp"] - left[t["u"]] - byorder)) / (1 + el) if t["tank"] <= 9.5 else 0
                lim = [due - a.reserve] if due is not None else []
                rest = (q[0][1] - q[0][2]) if q else 0
                if ahead <= LOW: lim.append((hp - LOW) / rest if rest > 0 else 0)
                t["limit"] = max(0, min(lim)) if lim else 99
                if isshort: short.append((due if due is not None else 99, t)); 
                if isshort: t.setdefault("why", "far" if t["tank"] > 9.5 else "strike" if due is not None and need + a.reserve > due else "health")
            short.sort(key=lambda q: (q[0], left[q[1]["u"]]))
            for g in list(aimers):
                if aimers[g] not in left: del aimers[g]
            for g in dealers:
                if g in aimers: continue
                for due, t in short:
                    if a.need and t["limit"] and left[t["u"]] <= (t["area"] + sum(gain for v in aimers.values() if v == t["u"])) * t["limit"]: continue
                    aimers[g] = t["u"]; break
        for t in live:
            u, dmg = t["u"], 0
            for g in w["mem"]:
                k, spec = (now - t["b"]) // STEP, w["mem"][g][2]
                was = now < t["end"] and aim_at(w["A"].get(g, []), now + STEP // 2) == u
                on = aimers.get(g) == u
                if now < t["end"] and was == on: dmg += t["loss"][k, g]
                elif now < t["end"] and was and g not in dealers: dmg += t["loss"][k, g]
                else: dmg += rate(ai if on else un, spec)
            t["byorder"] = t.get("byorder", 0) + sum(t["loss"][(now - t["b"]) // STEP, g] if now < t["end"] and aim_at(w["A"].get(g, []), now + STEP // 2) == u else rate(ai, w["mem"][g][2]) for g, v in aimers.items() if v == u)
            aimed += sum(1 for v in aimers.values() if v == u) * STEP / 1000
            left[u] -= dmg
            if left[u] <= 0 or (not t["kill"] and now + STEP >= t["end"]):
                out[u] = (now + STEP - t["b"]) / 1000; del left[u]
    for u in left: out[u] = 30.
    return out, aimed
print("model gain k/s of a dealer aimed, quartiles", [round(x / 1e3) for x in st.quantiles([.3 * .28 * w["fit"][1] for w in W if w["fit"]], n=4)])
tot = collections.defaultdict(lambda: collections.defaultdict(list))
for w in W:
    if not w["fit"]: continue
    new, aimed = rule(w)
    old_aim = sum(STEP / 1000 for t in w["T"] for s in range((t["end"] - t["b"]) // STEP) for g in w["mem"] if w["mem"][g][1] == "dps" and aim_at(w["A"].get(g, []), t["b"] + s * STEP + STEP // 2) == t["u"])
    kind = "strike" if w["strike"] else "none"; R = tot[kind]; R["aim old"].append(old_aim); R["aim new"].append(aimed); row = []
    for t in w["T"]:
        old = (t["end"] - t["b"]) / 1000; n = new[t["u"]]
        role = w["mem"][t["g"]][1] if t["g"] else "?"
        if t["kill"]:
            R["life old"].append(old); R["life new"].append(n); R[role + " old"].append(old); R[role + " new"].append(n)
        R["why " + t.get("why", "left")].append(1)
        if w["strike"] and t["yd"] < STRIKE_YD:
            due = (w["strike"] - t["b"]) / 1000 - (STRIKE_YD - t["yd"]) / SPEED - .1
            if role != "tank": R["late old"].append(old > due); R["late new"].append(n > due); R["margin old"].append(due - old); R["margin new"].append(due - n)
            row.append(f"{w['mem'][t['g']][2] if t['g'] else '?'} due {due:.1f} old {old:.1f} new {n:.1f}{'' if t['kill'] else ' cast'}{' LATE' if n > due else ''}{' (was late)' if old > due else ''}")
    if a.wave and row: print(f"{w['set']} {w['key']} {w['at']:.0f} aimed s {old_aim:.1f} -> {aimed:.1f}: " + "; ".join(row))
print("pooled k/s aimed / not aimed by spec:", {s: (round(rate(ai, s) * 1000 / STEP / 1e3), round(rate(un, s) * 1000 / STEP / 1e3)) for s in sorted(un) if ai[s][0] > 20})
q = lambda v: f"n {len(v)} median {st.median(v):.1f} p90 {sorted(v)[int(.9 * (len(v) - 1))]:.1f}" if v else "-"
for kind, R in tot.items():
    print(f"== waves {'with a strike' if kind == 'strike' else 'without a strike'} {len(R['aim old'])}: dealer seconds aimed {sum(R['aim old']):.0f} -> {sum(R['aim new']):.0f}")
    for r in ("life", "dps", "healer", "tank"): print(f"   {r}: struck open after s, old {q(R[r + ' old'])} | new {q(R[r + ' new'])}")
    print("   why aimed:", {k[4:]: len(v) for k, v in R.items() if k.startswith("why")})
    if R["late old"]: print(f"   off the tank, free too late to walk out: old {sum(R['late old'])} new {sum(R['late new'])} of {len(R['late old'])}; margin p10 old {sorted(R['margin old'])[len(R['margin old']) // 10]:.1f} new {sorted(R['margin new'])[len(R['margin new']) // 10]:.1f}")
