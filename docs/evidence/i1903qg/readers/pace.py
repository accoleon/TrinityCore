"""pace.py S.pkl SPEC: seconds between two successive casts of a dealer near the pack with five or more alive on trash, by the pair of spells: median and upper quarter, number a key; and all casts a minute."""
import sys, statistics as st, collections as C; import lib; from causes_state import near
S = lib.load(sys.argv[1]); sp = sys.argv[2]; G = lib.groups(S); NM = S["26968381"].s["names"]; OFF = {"Wind Shear", "Ancestral Swiftness", "Pummel", "Kick", "Battle Stance", "Defensive Stance", "Spell Reflection", "Avatar", "Ascendance", "Shadow Dance", "Shadow Blades", "Symbols of Death", "Tricks of the Trade", "Astral Shift", "Die by the Sword", "Gather Berries", "Ghost Wolf", "Sweeping Strikes", "Stormkeeper", "Devour Morsel", "20594", "Stoneform", "Heroism", "Bloodlust", "Feint"}
T = {}
for k, ss in G.items():
    r = C.defaultdict(list); al = []; n = 0
    for x in ss:
        ok = {i for i in near(x, sp) if len(x.alive[i]) >= 5}; n += len(ok); c = []
        for t, s in sorted(x.s["c"][sp]):
            q = {"61882": "Earthquake", "188389": "Flame Shock"}.get(str(s), NM.get(s) or str(s))
            if q in OFF or (c and t - c[-1][0] < .25): continue
            c.append((t, q))
        for (a, p), (b, q) in zip(c, c[1:]):
            if int(a) in ok and int(b) in ok and b - a < 6: r[p, q].append(b - a); al.append(b - a)
    T[k] = (r, al, n, len(ss))
print(sp, {k: f"{60 * len(v[1]) / v[2]:.1f} a min, median {st.median(v[1]):.2f}, mean {st.mean(v[1]):.2f}" for k, v in T.items()})
tot = C.Counter()
for k, v in T.items():
    for p, q in v[0].items(): tot[p] += len(q) / v[3]
for p, _ in tot.most_common(22): print(f"{p[0][:18]:18} > {p[1][:18]:18} | " + " | ".join(f"{len(v[0][p]) / v[3]:4.0f} {st.median(v[0][p]):.2f} {sorted(v[0][p])[int(.75 * len(v[0][p]))]:.2f}" if v[0].get(p) else "   -          " for v in T.values()))
