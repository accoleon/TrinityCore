"""opening.py: what the dealers cast round a stand: every reference stand's casts from -12 s to +12 s; ours pooled as casts a stand by second band; when the majors go; what was ready.
Usage: opening.py"""
import statistics as st
from collections import Counter, defaultdict
from curves import *
SPN = mpc.Spells()
MAJ = {"Warrior-Arms": {107574: 90, 227847: 30, 167105: 45, 260708: 20}, "Druid-Feral": {102543: 90, 5217: 30, 1243807: 45, 274837: 45, 285381: 0}, "Rogue-Outlaw": {13750: 50, 51690: 50, 271877: 12, 13877: 0, 315341: 0}, "Monk-Brewmaster": {132578: 120}}
ALIAS = {446035: 227847}
nm = lambda a: (SPN.name(a) or str(a)) if a else "Melee"
if __name__ == "__main__":
    print("== each reference stand of the three dealers, -14 to +10 s")
    for q in G["refs"]:
        print(f"{q.label} stand {q.S:.0f} s, alive -5/0/5/10: {[q.alive(k) for k in (-5, 0, 5, 10)]}")
        for sp in DPS:
            c = [(t, a) for t, a in q.casts.get(sp, ()) if -14 <= t <= 10 and SPN.name(a)]
            if c: print(f"   {sp.split('-')[1]:7s}" + " ".join(f"{t:.1f} {nm(a)};" for t, a in c))
    print("\n== first cast of a major at or after -3 s: s from the stand, median; stands with it within 10 s; at the stand: already used in the last (its cooldown) s")
    for sp, M in MAJ.items():
        for a, cd in M.items():
            o = []
            for g, qs in G.items():
                f, used, n, w10, bef = [], 0, 0, 0, 0
                for q in qs:
                    if not q.casts.get(sp) or dead(q, sp) < 10 or q.end < 10: continue
                    n += 1; c = [t for t, x in q.allcasts[sp] if ALIAS.get(x, x) == a]
                    r = [t for t in c if -3 <= t < 40]
                    if r: f.append(r[0]); w10 += r[0] <= 10
                    used += bool([t for t in c if -max(cd * .8, 1) <= t < -3])
                o.append(f"{g}: {st.median(f) if f else float('nan'):5.1f} s, in 10 s {w10}/{n}, used before {used}/{n}")
            print(f"  {sp:18s}{nm(a)[:24]:25s}" + "  |  ".join(o))
    print("\n== casts a minute by band, stands of ours of all sizes / references")
    for sp in DPS:
        for a, b in ((-10, 0), (0, 10), (10, 40)):
            o = {}
            for g, qs in G.items():
                c = Counter(); sec = 0
                for q in qs:
                    if not q.casts.get(sp): continue
                    e = min(b, q.end, dead(q, sp)); lo = max(a, q.begin) if a < 0 else a
                    if e <= lo: continue
                    sec += e - lo; c.update(nm(x) for t, x in q.casts[sp] if lo <= t < e and SPN.name(x))
                o[g] = (c, sec)
            keys = sorted({k for c, s in o.values() for k in c}, key=lambda k: -max(c[k] / max(s, 1) for c, s in o.values()))[:16]
            print(f"  {sp} {a}..{b} s: seconds " + "/".join(f"{o[g][1]:.0f}" for g in G) + " all " + "/".join(f"{60 * sum(o[g][0].values()) / max(1, o[g][1]):.0f}" for g in G) + "; " + "; ".join(f"{k} " + "/".join(f"{60 * o[g][0][k] / max(1, o[g][1]):.1f}" for g in G) for k in keys))
    print("\n== resources at the first cast from -1.5 s on (Rage of 100+, Energy, combo points)")
    for sp, ty in (("Warrior-Arms", 1), ("Druid-Feral", 3), ("Druid-Feral", 4), ("Rogue-Outlaw", 3), ("Rogue-Outlaw", 4)):
        o = []
        for g, qs in G.items():
            v = []
            for q in qs:
                r = sorted(q.res.get((sp, ty), []) if q.ref else [x for x in q.res.get((sp, -1), [])]) if not (not q.ref and ty == 4) else []
                x = next((x for x in r if -1.5 <= x[0] < 6), None)
                if x: v.append(x[2] / (10 if ty == 1 else 1))
            o.append(f"{g}: {st.median(v) if v else float('nan'):.0f} (n {len(v)}; {', '.join(f'{x:.0f}' for x in sorted(v)[::max(1, len(v) // 8)])})")
        print(f"  {sp} power {ty}: " + " | ".join(o))
