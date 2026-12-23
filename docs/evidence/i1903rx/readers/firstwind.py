"""firstwind.py RO_READERS SIDES.pkl PICKLES: the first Harsh Winds (1252825) of every key: the seconds each member stands in its reach (world x 4369 on) while it blows, 4.0 to 15.2 s after the first member enters
Enduring Winter, what it took off the party, and the creatures on the party as the tank enters the reach. For both logs the members' x at their casts in the same seconds."""
import sys, bisect
sys.path.insert(0, sys.argv[1])
import lib, mj
FROM_X = 4369.0; L = lib.load(sys.argv[2])
for k, lo in (("22980036", 500), ("26968381", 600)):
    ps = L[k].s["pos"]; t0 = min(t for p in ps.values() for t, x, y in p if t > lo and x > 4334 and -5650 < y < -5540)
    print(k, f"enters {t0:.0f}:", "; ".join(f"{m} {max([x for t, x, y in p if t0 + 4 <= t <= t0 + 11], default=0):.0f}" for m, p in ps.items()), "(farthest x, 4 to 11 s after)")
for P in sorted(mj.load(sys.argv[3]), key=lambda p: p["s"]):
    ev = P["ev"]; t0 = next((e[0] for e in ev if e[2] == "shelter" and e[3] == "phase"), None); out = []; lost = 0
    if t0 is None: continue
    for g, r in P["mem"].items():
        pos = [(e[0], e[5]) for e in ev if e[1] == g and e[5] is not None]; ks = [p[0] for p in pos]
        s = sum(1 for i in range(112) if (j := bisect.bisect_right(ks, t0 + 4 + i / 10) - 1) >= 0 and pos[j][1] >= FROM_X) / 10
        lost += sum((e[4].get("original") or 0) for e in ev if e[1] == g and e[3] == "taken" and e[4].get("spell") == 1252825 and t0 + 3 <= e[0] <= t0 + 16); out.append(f"{mj.role(r)} {s:.1f}")
    pack = [e[4]["fighting"] for e in ev if e[3] == "stand_pack" and t0 <= e[0] <= t0 + 4]
    print(P["s"], f"enters {t0:.0f}: seconds in the wind", ", ".join(out), f"| {lost / 1e6:.1f} M before shields | creatures on the tank", pack[-1] if pack else 0)
