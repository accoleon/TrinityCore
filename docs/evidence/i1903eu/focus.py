"""focus.py: where the single-target hits go. For each hit of a single-target ability with 3+ creatures alive: the rank of the struck creature's
health left (the damage it still takes until its death) among the living, 0 = lowest, 1 = highest; and the health left over the mean of the living.
Then per fight: health of the largest creature over the mean, and the share of the fight's seconds with 1-2 alive."""
import statistics as st, sys, bisect
from collections import defaultdict
import pack_lib as L
from abil import name
from pulls import fights
ST = {"Mortal Strike", "Overpower", "Execute", "Ferocious Bite", "Shred", "Between the Eyes", "Dispatch", "Sinister Strike", "Tiger Palm", "Rake", "Pistol Shot"}


def left(s):
    h = defaultdict(list)
    for rows in s.dmg.values():
        for x in rows:
            h[x[3]].append((x[0], x[2]))
    out = {}
    for t, v in h.items():
        v.sort(); ts = [a for a, _ in v]; c = [0.0]
        for _, d in v:
            c.append(c[-1] + d)
        out[t] = (ts, c)
    return lambda tgt, t: out[tgt][1][-1] - out[tgt][1][bisect.bisect_left(out[tgt][0], t)]


def go(label, sides):
    r = defaultdict(lambda: [[], [], []]); tail = tot = 0; imb = []
    for s in sides:
        f = left(s); iv = [(a, b, k) for k, (a, b, d, e) in s.life.items() if d > 1e6]
        for spec, rows in s.dmg.items():
            for x in rows:
                if name(x[1], x[5]) not in ST:
                    continue
                al = [k for a, b, k in iv if a <= x[0] <= b]
                if len(al) < 3 or x[3] not in al:
                    continue
                q = [f(k, x[0]) for k in al]; me = f(x[3], x[0])
                r[spec][0].append(sum(v < me for v in q) / (len(q) - 1)); r[spec][1].append(me / (sum(q) / len(q))); r[spec][2].append(me == max(q))
        n = L.alive_at(s)
        tail += sum(v <= 2 for v in n.values()); tot += len(n)
        for g in fights(s):
            if g["peak"] >= 3:
                hp = [v[2] for v in s.life.values() if g["a"] <= v[0] <= g["b"] and v[2] > 1e6]
                imb.append(max(hp) / (sum(hp) / len(hp)))
    print(f"{label:14s} 1-2 alive {tail / tot:.2f} of combat; largest/mean health {st.median(imb):.2f} | rank, health over mean, share on the highest: "
          + "  ".join(f"{k.split('-')[-1][:6]} {st.mean(v[0]):.2f} {st.mean(v[1]):.2f} {st.mean(v[2]):.2f}" for k, v in sorted(r.items())))


if __name__ == "__main__":
    for k in L.REFS:
        go(k, [L.ref(k)])
    for k in ("dd5", "df3", "dg2", "dg6"):
        go("ours " + k, L.ours(k))
