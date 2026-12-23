"""free.py S.pkl PKLDIR_PO PKLDIR_NO SPEC: the member's launches (cast rows less `read_ms`) near the pack with five or more alive on trash: launches a minute, share of the seconds with no launch in the last 1.6 s nor a hard cast
running (Chain Lightning, Lightning Bolt, Elemental Blast, Lava Burst: until 1.5 s after the launch), and what the member's rows say in those free stretches of 0.8 s or longer."""
import sys, pickle, collections as C; import lib; from causes_state import near
S = lib.load(sys.argv[1]); D = {"po": sys.argv[2], "no": sys.argv[3]}; sp = sys.argv[4]; NM = S["26968381"].s["names"]; tot = C.defaultdict(C.Counter); why = C.defaultdict(C.Counter); wa = C.defaultdict(list)
HARD = {188443: 1.5, 188196: 1.5, 117014: 1.5}; OFFG = {57994, 443454, 108271, 114050, 191634, 32182, 2825, 1766, 6552, 386164, 386208, 23920, 107574, 118038, 97462, 185313, 121471, 1966, 57934, 260708, 20594, 58984, 79206, 31224, 2983}
for k, x in S.items():
    if k[:2] not in D: continue
    g = k[:2] + ("+20" if x.s["lv"] == 20 else "+24"); P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")); me = next(q for q, n in P["mem"].items() if n == sp)
    L = sorted((e[0] - (e[4].get("read_ms") or 0) / 1000, int(e[4]["spell"])) for e in P["ev"] if e[1] == me and e[2] == "rotation" and e[3] in ("cast_verified", "cast_unverified") and e[4].get("spell"))
    L = [(t, s) for t, s in L if s not in OFFG]; ok = {i for i in near(x, sp) if len(x.alive[i]) >= 5}; ev = [e for e in P["ev"] if e[1] == me and e[2] not in ("damage", "heal", "metrics", "timeline", "carry")]
    tot[g]["s"] += len(ok); tot[g]["n"] += sum(1 for t, s in L if int(t) in ok); j = 0; end = 0
    for (a, s), (b, _) in zip(L, L[1:]):
        fa = a + (4.8 if s in (227847, 446035) else max(1.05, HARD.get(s, 1.05))); f = b - fa
        if f < .5 or int(fa) not in ok or b - a > 30: continue
        tot[g]["free"] += f; tot[g]["len " + ("0.5-1.5" if f < 1.5 else "1.5-4" if f < 4 else "4+")] += f
        r = [e for e in ev if fa - .3 <= e[0] <= b + .05]; w = set()
        for e in r:
            p = e[4]; q = f"{e[2]}.{e[3]}"
            if q == "rotation.cast": w.add("cast:" + str(p.get("what")) + ":" + str(p.get("gate") or ""))
            elif q in ("owner.claim", "steer.leg"): w.add("move:" + str(p.get("caller")))
            elif q in ("target.threat_hold", "target.assist", "spacing.posture"): w.add(q + ":" + str(p.get("what")))
            elif e[2] in ("shelter", "avoid", "knockback", "encounter"): w.add(q)
        for z in w or {"nothing logged"}: why[g][z] += f
        wa[g].append((f, k, round(fa, 1), sorted(w)[:8]))
for g in tot: 
    t = tot[g]; print(sp, g, f"{60 * t['n'] / t['s']:.1f} launches a min, free {100 * t['free'] / t['s']:.1f}% of {t['s']} s", {q: f"{100 * v / t['s']:.1f}%" for q, v in t.items() if q[:3] == "len"}); print("   share of the free time with:", ", ".join(f"{z} {100 * v / t['free']:.0f}%" for z, v in why[g].most_common(16)))
