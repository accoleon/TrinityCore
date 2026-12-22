"""focus_sim.py: every recorded fight of ours (creatures with their health and first-hit time) replayed with the party's fitted damage
d1 n^a, a share F of it on one creature: the lowest, the one with the most health left, or spread evenly (no focus). Kill time and
creature-seconds (what the party takes hits from), summed per party. Assumes the damage does not depend on the target and every creature is in reach."""
import statistics as st, sys
import pack_lib as L
from pulls import fights
F, D1, A = 0.35, 0.74, 0.63


def sim(cr, how, f=F, a=A, dt=.25):
    cr = [[t, h] for t, h in cr]; t = cs = 0.0; low = 0.0
    while any(h > 0 for _, h in cr) and t < 400:
        al = [c for c in cr if c[1] > 0 and c[0] <= t]
        if al:
            n = len(al); d = D1 * n ** a * dt; cs += n * dt; low += dt * (n <= 2)
            tgt = min(al, key=lambda c: c[1]) if how == "low" else max(al, key=lambda c: c[1])
            sp = d * (1 - f) / n if how != "even" else d / n
            for c in al:
                c[1] -= sp
            if how != "even":
                tgt[1] -= d * f
        t += dt
    return t, cs, low


if __name__ == "__main__":
    for k in ("dd5", "df3"):
        tot = {h: [0, 0, 0] for h in ("low", "even", "high")}; real = 0; np = 0
        for s in L.ours(k):
            if s.wiped:
                continue
            np += 1
            for g in fights(s):
                cr = [(v[0] - g["a"], v[2] / 1e6) for v in s.life.values() if g["a"] <= v[0] <= g["b"] and v[2] > 5e5]
                real += g["sec"]
                for h in tot:
                    r = sim(cr, h); tot[h] = [x + y for x, y in zip(tot[h], r)]
        print(k, f"{np} parties, fought {real / np:.0f} s a party;", "; ".join(f"{h}: {v[0] / np:.0f} s, {v[1] / np:.0f} creature-s, {v[2] / np:.0f} s at 1-2" for h, v in tot.items()))
    ref = L.ref("26582959"); print("one gather of the reference's first 17:", {h: [round(x) for x in sim([(0, v[2] / 1e6) for v in ref.life.values() if v[0] < 40 and v[2] > 5e5], h)] for h in ("low", "even", "high")})
