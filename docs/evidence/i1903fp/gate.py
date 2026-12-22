"""gate.py: when the burst should go on a pack that is still closing, over our recorded stands (share trajectories of stand_pack rows).
A cooldown of D s adds b x (creatures in reach)^0.62 a second; a second of waiting costs value / recovery. For each rule: mean cast second, mean gain against today's rule
(70% within 8 yd of the tank), and the spread. Reach = the largest of the creatures within 8 yd of the tank and within 8 yd of any one creature.
Then the majors cast into a fight's last seconds: seconds of the buff left unused when the fight ends, and the next stand's distance in time."""
from stacked import *
from pulls import fights


def rule(p, meas, pct, bound=8.0):
    for t in sorted(p):
        if t < 0: continue
        d, cl = p[t][0], p[t][1]; k = sum(x <= 8 for x in d)
        if (max(k, cl) if meas == "cluster" else k) >= pct / 100 * len(d) or t >= bound: return t
    return bound


def reach(p, t):
    k = min(p, key=lambda x: abs(x - t)); return max(p[k][1], sum(x <= 8 for x in p[k][0])) if t <= max(p) else len(p[max(p)][0])


if __name__ == "__main__":
    P = [(q, p) for q in G["ours"] if len(p := ourpack(q)) > 20]
    print(len(P), "stands")
    for name, D, rec in (("Avatar 20 s / 90", 20, 90), ("Incarnation 30 s / 90", 30, 90), ("Adrenaline Rush 20 s / 60", 20, 60), ("one area strike / 45", 1, 45), ("Primal Wrath, one global cooldown", 1, 9)):
        print(name)
        for meas, pct in (("tank", 70), ("tank", 50), ("cluster", 80), ("cluster", 70), ("cluster", 60), ("cluster", 50), ("cluster", 40)):
            T, V = [], []
            for q, p in P:
                val = lambda t: sum(reach(p, t + s) ** .62 for s in range(D)) / D / rec * (rec - t)
                a, b = rule(p, meas, pct), rule(p, "tank", 70); T.append(a); V.append(val(a) / val(b))
            print(f"   {meas:8s}{pct}%: cast at {st.mean(T):4.1f} s, worth {st.mean(V):.3f} of today's (tenth {sorted(V)[len(V) // 10]:.2f}, nine tenths {sorted(V)[len(V) * 9 // 10]:.2f})")
    print("\nmajors and the end of the fight, ours, all fights to the boss: buff seconds the fight ends before; casts with under 6 s of fight left and the seconds to the next fight's most alive")
    for sp, dur in (("Warrior-Arms", 20), ("Druid-Feral", 30), ("Rogue-Outlaw", 20)):
        n = un = late = 0; nxt = []
        for k in L.ARCH:
            for s in L.ours(k):
                F = fights(s)
                for i, f in enumerate(F):
                    for t, x in s.casts.get(sp, ()):
                        if x in M1[sp] and f["a"] <= t <= f["b"]:
                            n += 1; left = f["b"] - t; un += max(0, dur - left)
                            if left < 6: late += 1; nxt.append(F[i + 1]["a"] + F[i + 1]["to_peak"] - t if i + 1 < len(F) else 999)
        print(f"  {sp:14s} casts {n}, mean unused {un / n:.1f} of {dur} s; with under 6 s left {late} ({late / n:.0%}), the next pack then {qu(nxt)} s away")
    print("\ndealers' yards to the stand point (the chain row's wait) at s from the stand, ours median (three quarters)")
    for sp in DPS + ("Shaman-Restoration",):
        o = []
        for t in (-5, -3, -1, 0, 1, 2, 3, 5):
            d = [math.dist(a[1:], (r["wait_x"], r["wait_y"])) for q in G["ours"] if (a := at(q.pos.get(sp, []), t, 1.5)) and "wait_x" in (r := q.row["stand"][1])]
            o.append(f"{t}:{med(d):.0f}({st.quantiles(d, n=4)[2]:.0f})")
        print(f"  {sp:20s}" + " ".join(o))
