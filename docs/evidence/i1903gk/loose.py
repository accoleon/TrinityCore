#!/usr/bin/env python3
"""loose.py: creature swings that land on a member other than the tank, before The Hoardmonger, all members alive or not: how much of these members' damage,
where the tank stood, and what the tank had done to the creature. Then the episodes: a creature that strikes such a member at least twice within 8 s."""
import lib, collections, math, bisect, statistics as st
tot = collections.Counter(); by = collections.Counter(); hit = collections.Counter(); eps = []; secs = collections.Counter()
for s in lib.PARTIES:
    P = lib.Party(s); lv = "+20" if s[0] == "t" else "+24"; tk = P.gid["Tank"]; pos = [(a, x, y) for a, g, k, x, y, q in P.ev if g == tk and x is not None]; pt = [a for a, *_ in pos]
    first = {}; last = {}; aoe = collections.defaultdict(list)
    for a, g, k, x, y, q in P.ev:
        if g == tk and k == "damage/done" and q["amount"]: aoe[q["target_guid"]].append(a)
    sw = collections.defaultdict(list)
    for g, r in P.role.items():
        if r == "Tank": continue
        for a, q, x, y in P.taken[g]:
            if a < 0 or a > P.hoard: continue
            nm = lib.SP.get(q["spell"], str(q["spell"])) if q["spell"] else "melee"
            if not q["source_guid"].startswith(("Creature", "Vehicle")): continue
            tot[lv, nm] += q["damage"]; tot[lv, "all"] += q["damage"]
            if q["spell"]: continue
            i = bisect.bisect_right(pt, a) - 1; d = math.dist(pos[i][1:], (x, y)); al = P.alive(tk, a); m = q["source_guid"]; v = aoe.get(m, []); j = bisect.bisect_right(v, a)
            w = "tank dead" if not al else "tank never hit it yet" if j == 0 else "tank hit it in the last 4 s" if a - v[j-1] <= 4 else "tank hit it earlier"
            z = "tank dead" if not al else "0-10 yd" if d <= 10 else "10-25 yd" if d <= 25 else "25-45 yd" if d <= 45 else "over 45 yd"
            by[lv, z] += q["damage"]; hit[lv, w] += q["damage"]; sw[m].append((a, r, d, w, q["source_entry"], q["source"], q["damage"]))
    for m, v in sw.items():
        v.sort(); e = []
        for z in v + [(9e9,)]:
            if e and z[0] - e[-1][0] > 8:
                if len(e) >= 2: eps.append((s, lv, e))
                e = []
            e.append(z)
for lv in ("+20", "+24"):
    a = tot[lv, "all"]; print(f"{lv}: damage of creatures on the four, by kind: " + ", ".join(f"{k} {v/a:.0%}" for (l, k), v in tot.most_common(9) if l == lv and k != "all"))
    b = sum(v for (l, k), v in by.items() if l == lv); print("   swings by the tank's distance: " + ", ".join(f"{k} {v/b:.0%}" for (l, k), v in by.most_common() if l == lv)); print("   swings by what the tank did: " + ", ".join(f"{k} {v/b:.0%}" for (l, k), v in hit.most_common() if l == lv))
print(f"\nepisodes of two swings or more: {len(eps)}; seconds {sum(e[-1][0]-e[0][0] for *_, e in eps):.0f}")
c = collections.Counter((lv, e[0][3], "0-25" if e[0][2] <= 25 else "25-45" if e[0][2] <= 45 else "45+") for _, lv, e in eps)
for k, v in c.most_common(20): print("  ", *k, v, f"median length {st.median([e[-1][0]-e[0][0] for _, lv, e in eps if (lv, e[0][3], '0-25' if e[0][2] <= 25 else '25-45' if e[0][2] <= 45 else '45+') == k]):.1f} s")
