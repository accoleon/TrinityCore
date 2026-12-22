"""Raw healing a second on our Brewmaster while only a boss hits it, by its missing health, from the archives of ../i1903fd (its norm.py and t_*.pkl): the healer's and
others' casts, and its own without Celestial Fortune 216521 and Gai Plin's Imperial Brew 383701, which tank.py computes. The logged +24 Brewmaster at Nalorakk beside it.
usage: PYTHONPATH=/tmp/i1903fd python3 tank_heal.py"""
from norm import *
import bisect
EDGE = (.0, .05, .15, .30, .45, .60)
def table(L, boss, name):
    oth = collections.defaultdict(list); own = collections.defaultdict(list); parts = collections.Counter(); secs = 0
    for r in L:
        hs = [h for h in r["hits"]]; ht = [h["t"] for h in hs]
        ev = sorted([(h["t"], h["hp"] / h["mx"]) for h in hs if h["hp"] and h["mx"]] + [(x[0], x[2] / x[3]) for x in r["ticks"] if x[2] and x[3]])
        H = sorted((x[0], x[3], x[1] != "own", x[2]) for x in r["heals"] if x[2] not in (216521, 383701)); ts = [x[0] for x in H]; last = -9
        dead = [t for t, *_ in r["deaths"]]
        for t, f in ev:
            if t - last < 2: continue
            w = hs[bisect.bisect_left(ht, t - 5):bisect.bisect_right(ht, t + 3)]
            if not w or any(boss not in h["src"] for h in w) or any(0 <= d - t <= 3 for d in dead): continue
            last = t; k = sum(1 - f >= e for e in EDGE) - 1; i = bisect.bisect_left(ts, t); a = b = 0
            while i < len(H) and H[i][0] < t + 2:
                if H[i][2]: a += H[i][1]
                else: b += H[i][1]; parts[H[i][3]] += H[i][1]
                i += 1
            oth[k].append(a / 2); own[k].append(b / 2); secs += 2
    print(name, f"{secs} s; missing from", {f"{EDGE[k]:.0%}": f"n {len(oth[k])} others {st.mean(oth[k]) / 1e3:.0f} own {st.mean(own[k]) / 1e3:.0f}" for k in sorted(oth)}, "own by spell, k/s", {s: round(v / max(1, secs) / 1e3) for s, v in parts.most_common(8)})
if __name__ == "__main__":
    for s in ("dd", "df", "dg", "dn", "dj"): table(load([s]), "Hoardmonger", s)
    for c, n in REFS:
        for b in ("Hoardmonger", "Sentinel of Winter", "Nalorakk"): table([ref(c)], b, n + " " + b)
