"""missed.py S.pkl: creatures alive and engaged that a circle round the member (Black Powder, Shuriken Storm, Bladestorm, Blood Boil) did not strike on trash with five or more alive: share of the pack missed, by the creature's
time since its first blow, by whom struck it within 3 s, and by entry."""
import sys, collections as C, bisect; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); NM = S["26968381"].s["names"]
A = {"Black Powder": "Subtlety", "Shuriken Storm": "Subtlety", "Bladestorm": "Arms", "Blood Boil": "Blood"}
for k, ss in G.items():
    n = 0; age = C.Counter(); who = C.Counter(); ent = C.Counter(); allent = C.Counter(); miss = 0; few = C.Counter()
    for x in ss:
        by = C.defaultdict(list)
        for d in x.s["d"]:
            if not d[8]: by[d[5]].append((d[0], d[1]))
        for v in by.values(): v.sort()
        for nm, sp in A.items():
            h = sorted((d[0], d[5]) for d in x.s["d"] if d[1] == sp and not d[8] and NM.get(d[2]) == nm); i = 0
            for a, b in lib.spans([q[0] for q in h], .3):
                g = set()
                while i < len(h) and h[i][0] <= b: g.add(h[i][1]); i += 1
                al = [z for z, v in x.spans.items() if any(p <= a and q >= b for p, q in v)]
                if len(al) < 5 or x.inboss[int(a)]: continue
                n += len(al); m = [z for z in al if z not in g]; miss += len(m)
                for z in al: allent[x.ent[z]] += 1
                f = len(m) / len(al); few["cast missed under 25%" if f < .25 else "25-50%" if f < .5 else "over 50%"] += len(m)
                for z in m:
                    t = a - x.life[z][0]; age["0-5" if t < 5 else "5-15" if t < 15 else "15-30" if t < 30 else "30+"] += 1; ent[x.ent[z]] += 1
                    v = by[z]; j = bisect.bisect_left(v, (a - 3,)); w = {q for t2, q in v[j:] if t2 <= a + 3} if j < len(v) else set()
                    who["Blood" if "Blood" in w else "/".join(sorted(w & {"Elemental", "Holy", "Arms", "Subtlety"})) or "nobody"] += 1
    p = lambda c: ", ".join(f"{q} {100 * v / n:.1f}" for q, v in c.most_common(9))
    print(f"{k}: missed {100 * miss / n:.1f}% | seconds since its first blow: {p(age)} | struck in 3 s by: {p(who)} | {p(few)}\n     entry (share of all alive missed; missed of its own): " + ", ".join(f"{e} {100 * v / n:.1f} ({100 * v / allent[e]:.0f}%)" for e, v in ent.most_common(12)))
