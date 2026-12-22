"""gate_spec.py: gate.py's rules with each dealer's own cooldown factor by creatures in reach (../i1903eu/gain.txt): what a major adds over its seconds (creatures in reach^0.62 x (factor - 1)),
times the share of its recovery left at the cast second, against 70% within 8 yd of the tank; and the share of our stands in which the first major comes later than 8 s."""
from gate import *
from ahead_sim import mult, CD3
KI = {"Warrior-Arms": 1, "Druid-Feral": 0, "Rogue-Outlaw": 2}
P = [(q, p) for q in G["ours"] if len(p := ourpack(q)) > 20]
if __name__ == "__main__":
    for sp in DPS:
        D, rec = CD3[KI[sp]]; print(sp, f"({D} s, ready again after {rec} s)")
        for lo, hi in ((5, 7), (8, 99)):
            o = []
            for meas, pct in (("tank", 70), ("tank", 50), ("cluster", 80), ("cluster", 70), ("cluster", 60), ("cluster", 50), ("now", 0)):
                T, V, Z = [], 0, 0
                for q, p in P:
                    if not lo <= max(q.n[k] for k in range(15)) <= hi: continue
                    def val(t):
                        s = 0
                        for k in range(D):
                            u = t + k; r = min(reach(p, u) if u <= 15 else 99, q.alive(int(u))) if u < q.end else 0
                            s += r ** .62 * (mult(KI[sp], r) - 1) if r else 0
                        return s * (rec - t) / rec
                    a = .6 if meas == "now" else rule(p, meas, pct); T.append(a); V += val(a); Z += val(rule(p, "tank", 70))
                o.append(f"{meas} {pct}% at {st.mean(T):.1f} s x{V / Z:.3f}")
            print(f"   {lo}-{hi} creatures: " + " | ".join(o))
