"""The mana a healer needs in the next N seconds of trash, asked every 5 s outside the bosses, by the mana it has then; the mana
at each pull after a low; and the party's health pool."""
from lib import *
import bisect
def needs(V, bosses, end, N):
    T = [t for t, _ in V]; out = []
    for t in range(0, int(end) - N, 5):
        if any(a - N < t < b for a, b in bosses): continue
        i, j = bisect.bisect(T, t), bisect.bisect(T, t + N)
        if j - i < 5: continue
        out.append((V[i][1], V[i][1] - min(m for _, m in V[i:j]), t))
    return out
def show(name, V, B, end):
    for N in (60, 120):
        o = needs(V, B, end, N); s = sorted(x[1] for x in o)
        low = sorted(x[1] for x in o if x[0] < 70)
        print(f"  {name:14} next {N:3} s: n {len(s)} median {s[len(s)//2]:.0f} p90 {s[int(len(s)*.9)]:.0f} p97 {s[int(len(s)*.97)]:.0f} most {s[-1]:.0f} | mana below 70: n {len(low)} most {low[-1] if low else 0:.0f} | lowest mana {min(m for t, m in V):.0f}")
B = {"26968381": ((244.4, 498.3), (983.6, 1239.8), (1586.2, 1829.1)), "22980036": ((244.8, 450.9), (853.4, 1039.9), (1298.1, 1479.5))}
for run in RUNS:
    r = ref(run); h = healer(r); S = {}
    for dt in ("Casts", "Healing", "DamageDone", "DamageTaken"):
        for e in r.events(dt, check=False):
            who = e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID") if e.get("resourceActor") == 2 else None
            for c in (e.get("classResources") or []) if who == h else []:
                if c.get("type") == 0 and c.get("max", 0) > 1000: S[r.fs(e["timestamp"])] = 100 * c["amount"] / c["max"]
    show(run, sorted(S.items()), B[run], max(S))
    mh = {}
    for e in r.events("DamageTaken", check=False):
        if e.get("resourceActor") == 2 and e.get("targetID") in r.players(): mh.setdefault(e["targetID"], []).append(e["maxHitPoints"])
    print("     health pool", {r.players()[k]["spec"]: st.median(v) for k, v in mh.items()}, "sum", sum(st.median(v) for v in mh.values()))
for P in parties():
    h = our_healer(P)
    V = [((t - P.start) / 1e3, m) for t, m in P.db.q("select t,json_extract(payload,'$.power_before') from event where guid=? and run_id=3 and feature='rotation' and type='cast_verified' and t between ? and ? order by t", h, P.start, P.last) if m is not None and m >= 0]
    mx = sorted(m for _, m in V)[-3]
    show(f"{P.suffix} +{P.level}", [(t, 100 * m / mx) for t, m in V], [((o - P.start) / 1e3, (e - P.start) / 1e3) for _, o, e, _ in bosses(P)], (P.last - P.start) / 1e3)
print("ours health pool", {P.suffix: sum(st.median([x["max_hp"] for _, _, x in kinds(P, g, "damage", "taken", P.start, P.last)] or [0]) for g in P.members) for P in parties()})
c = ours().q("select payload from event where run_id=3 and feature='pull' and type='capacity' and json_extract(payload,'$.result')='decide' limit 1")[0][0]; print(c[:3500])
