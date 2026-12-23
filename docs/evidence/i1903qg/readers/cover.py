"""cover.py S.pkl: of every area cast on trash with five or more alive, the share of the living pack it struck: mean, and casts that struck under half; the damage a cast."""
import sys, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); NM = S["26968381"].s["names"]
A = [("Arms", "Bladestorm", 1.2), ("Arms", "Cleave", .35), ("Arms", "Dreadnaught", .5), ("Subtlety", "Black Powder", .35), ("Subtlety", "Secret Technique", 1.5), ("Subtlety", "Shuriken Storm", .35), ("Blood", "Blood Boil", .3), ("Elemental", "Earthquake", 1.1), ("Elemental", "Chain Lightning", .4), ("Subtlety", "Goremaw's Bite (Echo)", 1.0), ("Subtlety", "Secret Technique (Ancient Arts)", 1.0)]
for sp, nm, gap in A:
    print(sp, nm)
    for k, ss in G.items():
        R = []
        for x in ss:
            h = sorted((d[0], d[5], d[3]) for d in x.s["d"] if d[1] == sp and not d[8] and (NM.get(d[2]) or "") == nm); i = 0
            for a, b in lib.spans([q[0] for q in h], gap):
                g = set(); m = 0
                while i < len(h) and h[i][0] <= b: g.add(h[i][1]); m += h[i][2]; i += 1
                al = {z for z, v in x.spans.items() if any(p - .5 <= a <= q for p, q in v)}
                if len(al) >= 5 and not x.inboss[int(a)]: R.append((len(g & al) / len(al), len(al), m))
        if R: f = [r[0] for r in R]; print(f"   {k:8} | n a key {len(R) / len(ss):.0f} | of {st.mean(r[1] for r in R):.1f} alive | mean share {st.mean(f):.2f} | under half {100 * sum(v < .5 for v in f) / len(f):.0f}% | under a quarter {100 * sum(v < .25 for v in f) / len(f):.0f}% | M {st.mean(r[2] for r in R) / 1e6:.2f}")
