"""Divine Guidance 433808 / 1310389: damage and heal by number of enemies and by stacks, log and ours."""
from lib import *
ALL = {}
def table(name, rows):
    print("==", name, len(rows), "spends; per stack, in thousands (non-crit damage hits only)")
    by = collections.defaultdict(list)
    for n, stacks, per, tot, heals, m in rows: by[min(n, 12) if n < 12 else 12].append((stacks, per, tot, heals, m))
    for n in sorted(by):
        v = by[n]; f = lambda i: st.median(x[i] / x[0] for x in v if x[0] and x[i])
        try: print(f"  {n:3} enemies  {len(v):3} spends  hit/stack {f(1)/1e3:7.1f}  sum/stack {f(2)/1e3:7.1f}  heal/stack {f(3)/1e3:7.1f} members {st.mean(x[4] for x in v):.1f}")
        except st.StatisticsError: print(n, "none", len(v))
for run in RUNS:
    r = ref(run); h = healer(r); d = [e for e in r.events("DamageDone") if e.get("sourceID") == h and e.get("abilityGameID") == 433808]
    print(run, d[0] if d else None)
    heals = [e for e in r.events("Healing", check=False) if e.get("sourceID") == h and e.get("abilityGameID") in (1310389, 433807)]
    casts = [e for e in r.events("Casts") if e.get("sourceID") == h and e["type"] == "cast" and e["abilityGameID"] in (415091, 85673, 85222, 53600)]
    groups = []
    for e in d:
        if groups and e["timestamp"] - groups[-1][0]["timestamp"] < 60: groups[-1].append(e)
        else: groups.append([e])
    rows = []; last = -1e9
    for g in groups:
        t = g[0]["timestamp"]; stacks = sum(last + 50 < c["timestamp"] <= t + 20 for c in casts)
        nc = [(e["amount"] + e.get("absorbed", 0)) / (2 if e.get("hitType") == 2 else 1) for e in g]
        hs = [(e["amount"] + e.get("overheal", 0) + e.get("absorbed", 0)) / (2 if e.get("hitType") == 2 else 1) for e in heals if abs(e["timestamp"] - t) < 60]
        rows.append((len(g), stacks, st.median(nc), sum(nc), st.median(hs) if hs else 0, len(hs))); last = t
    table(run, rows); ALL[run] = rows
    print("  every spend (enemies, stacks, median hit k, median heal k):", [(a, b, round(c / 1e3), round(e / 1e3)) for a, b, c, _, e, _ in rows][:70])
rows = []
for P in parties():
    h = our_healer(P); D = kinds(P, h, "damage", "done", P.start, P.last)
    D = [(t, x) for t, _, x in D if x.get("spell") == 433808]
    H = [(t, x) for t, _, x in kinds(P, h, "heal", "done", P.start, P.last) if x["spell"] == 1310389]
    C = [t - min(x.get("read_ms") or 300, 2000) + 300 for t, _, x in kinds(P, h, "rotation", ("cast_verified", "cast_unverified"), P.start, P.last) if x.get("spell") in (415091, 85673, 85222, 53600)]
    groups = []
    for t, x in D:
        if groups and t - groups[-1][0][0] < 60: groups[-1].append((t, x))
        else: groups.append([(t, x)])
    last = 0
    for g in groups:
        t = g[0][0]; am = lambda x: (x.get("amount") or x.get("damage") or x.get("effective") or 0) / (2 if x.get("crit") else 1)
        s = sum(last < c - 300 <= t for c in C); a = [am(x) for _, x in g]; hh = [am(x) for u, x in H if abs(u - t) < 60]
        rows.append((len(g), s, st.median(a), sum(a), st.median(hh) if hh else 0, len(hh))); last = t
table("ours", rows); ALL["ours"] = rows
print("== a single enemy, by counted stacks: the summed damage in thousands (quartiles), heal")
def q(v): v = sorted(v); return [round(v[int(len(v) * f)] / 1e3, 1) for f in (.1, .25, .5, .75, .9)]
def one(name, rows):
    for s in range(1, 7):
        v = [x[3] for x in rows if x[1] == s]; w = [x[4] for x in rows if x[1] == s and x[4]]
        if v: print("  ", name, s, "stacks", len(v), "damage", q(v), "heal", q(w) if w else "-")
for n in ALL: one(n, ALL[n])
