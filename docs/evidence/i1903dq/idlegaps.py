#!/usr/bin/env python3
"""The healer's idle time while a member is under 80 percent, by what surrounds each gap.

Usage: idlegaps.py DB[:RUN,..] ... [--list N]   (window, health and casts as healsplit.py)
A gap is a run of steps with a hurt member and no cast or global cooldown running. Each is labelled by the first match: the
healer's rows in it (refused:<result>, nothing:<reason>, cancelled cast, hazard step), `tail` (under 0.4 s behind a cast),
`onset` (the member fell under 80 percent within the last 0.4 s: reaction time), `moving`, else `unexplained`."""
import bisect, sys
from collections import Counter, defaultdict
import healsplit as H
cap = {}
orig = H.measure
def measure(*a):
    cap["x"] = a; return orig(*a)
H.measure = measure
tot, n, L, by_after = Counter(), Counter(), [], Counter()
hurt_total = 0
for a in sys.argv[1:]:
    if ".sqlite" not in a: continue
    for p in H.m.Ours(a).parties(24):
        r, e = H.ours(p); hurt_total += r["hurt"]
        t0, t1, hp, _, combat, taken, heals, casts, pos, healer, members = cap["x"]
        combat.sort(); casts.sort(); pos.sort()
        ev = [((t - p.start) / 1000, f + "." + ty, H.m.json.loads(pl)) for t, f, ty, pl in p.db.q(
            "select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? and ((feature='rotation' and type in "
            "('cast_refused','stop_cast','cast','cast_unverified')) or (feature='heal' and type='nothing') or (feature='avoid')) order by t",
            p.run, healer, p.start, p.start + int(t1 * 1000))]
        et = [x[0] for x in ev]; keys = {k: [x[0] for x in v] for k, v in hp.items()}
        def low(t):
            v = []
            for k in members:
                i = bisect.bisect_right(keys.get(k, []), t) - 1
                if i >= 0 and hp[k][i][1] > 0: v.append((hp[k][i][1], k))
            hh = [x for x in v if x[1] == healer]
            i = bisect.bisect_right(keys.get(healer, []), t) - 1
            return min(v)[0] if v and not (i >= 0 and hp[healer][i][1] <= 0) else 100
        busy = lambda t: any(c[0] <= t < c[1] for c in casts[max(0, bisect.bisect_right(casts, (t, 9e9, "z", 0)) - 3):bisect.bisect_right(casts, (t, 9e9, "z", 0))])
        fight = lambda t: (lambda j: j < len(combat) and combat[j] <= t + 3)(bisect.bisect_left(combat, t - 3))
        g = None; t = 0.0
        def close(a, b):
            d = b - a
            E = ev[bisect.bisect_left(et, a - 0.05):bisect.bisect_right(et, b + 0.05)]
            prev = [c for c in casts if c[1] > c[0] and c[1] <= a + 0.11]
            pv = prev[-1] if prev else None
            nx = next((c for c in casts if c[0] >= b - 0.15), None)
            w = [x for x in pos if a - 0.3 <= x[0] <= b + 0.3]
            sp = (((w[-1][1]-w[0][1])**2+(w[-1][2]-w[0][2])**2)**.5/(w[-1][0]-w[0][0])) if len(w) > 1 and w[-1][0]-w[0][0] > .2 else 0
            lab = None
            for x in E:
                if x[1] == "rotation.cast_refused": lab = "refused " + str(x[2].get("result")); break
                if x[1] == "rotation.cast_unverified" and x[2].get("why") == "cancelled_by_core": lab = "cancelled by core"; break
            if not lab and any(x[1] == "rotation.cast" and x[2].get("what") == "not_cast" for x in E): lab = "not_cast"
            if not lab and any(x[1] == "heal.nothing" for x in E): lab = "nothing in band"
            if not lab and sp > 1.5: lab = "moving"
            if not lab and low(a - 0.4) >= 80 : lab = "onset"
            if not lab and d < 0.4 and pv and a - pv[1] < 0.15: lab = "tail"
            lab = lab or "unexplained"
            tot[lab] += d; n[lab] += 1
            if d >= 0.3: by_after[(lab, pv[3] if pv and a - pv[1] < .2 else None, nx[3] if nx and nx[0] - b < .3 else None)] += d
            L.append((d, p.suffix, a, lab, pv[3] if pv else None, round(a - pv[1], 1) if pv else None, nx[3] if nx else None, round(sp, 1), round(low(a)), [(x[1], x[2].get("what") or x[2].get("why") or x[2].get("reason"), x[2].get("spell")) for x in E][:5]))
        while t < t1:
            on = fight(t) and low(t) < 80 and not busy(t)
            if on and g is None: g = t
            if not on and g is not None: close(g, t); g = None
            t += 0.1
print(f"hurt time {hurt_total:.0f} s\n\n| label | gaps | s | share of hurt time |\n|---|---|---|---|")
for k, v in tot.most_common(): print(f"| {k} | {n[k]} | {v:.1f} | {v/hurt_total:.3f} |")
print("\nlargest (label, cast before, cast after): s")
for k, v in by_after.most_common(25): print("-", k, round(v, 1))
if "--list" in sys.argv:
    for x in sorted(L, key=lambda x: -x[0])[:int(sys.argv[sys.argv.index("--list") + 1])]: print(x)
