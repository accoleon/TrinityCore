"""cds.py: creatures alive in the 6 s after each major cooldown's cast, against the most alive in any fight of the same party begun up to R s
later (R = the cooldown's observed spacing); reference beside ours. And in how many big fights (8+ at once) the cooldown ran."""
import statistics as st, sys
from collections import defaultdict
import pack_lib as L
from abil import name
from pulls import fights
MAJ = {"Druid-Feral": ("Incarnation: Avatar of Ashamane",), "Warrior-Arms": ("Avatar", "Bladestorm"), "Rogue-Outlaw": ("Adrenaline Rush", "Killing Spree"),
       "Monk-Brewmaster": ("Invoke Niuzao, the Black Ox",), "Shaman-Restoration": ("Bloodlust", "Ascendance")}
ITEM = ("Voracious Heart of Ula'tek", "Light's Potential", "Liquid Luster", "Potion of Recklessness")


def go(label, sides):
    print(label)
    for spec, cds in MAJ.items():
        for cd in cds:
            ns, best, gaps, big, bigw = [], [], [], 0, 0
            for s in sides:
                if spec not in s.casts:
                    continue
                n = L.alive_at(s); fs = fights(s)
                ts = [t for t, sp in s.casts[spec] if name(sp, 0) == cd]
                gaps += [b - a for a, b in zip(ts, ts[1:])]
                for t in ts:
                    ns.append(max(n.get(int(t) + k, 0) for k in range(7)))
                for f in fs:
                    if f["peak"] >= 8:
                        big += 1; bigw += any(f["a"] - 3 <= t <= f["b"] for t in ts)
            if ns:
                h = [sum(lo <= x <= hi for x in ns) / len(ns) for lo, hi in ((0, 2), (3, 5), (6, 9), (10, 40))]
                print(f"  {cd[:28]:28s} casts {len(ns):4d}  mean alive {st.mean(ns):4.1f}  share at 0-2/3-5/6-9/10+ {' '.join(f'{x:.2f}' for x in h)}  spacing min {min(gaps) if gaps else 0:.0f} median {st.median(gaps) if gaps else 0:.0f}  8+ fights with it {bigw}/{big}")


if __name__ == "__main__":
    go("26582959", [L.ref("26582959")]); go("other refs", [L.ref(k) for k in L.REFS][1:])
    for k in ("dd5", "df3", "dg2", "dg6"):
        go("ours " + k, L.ours(k))
