"""refdrops.py: the drops of LearnDrop in the retail logs (i1903gl's extracts /tmp/gl/ref-<run>.pkl of the Warcraft Logs cache, up to The Hoardmonger): per creature the worst drop of a member other than the
tank within 5 s of its hit (what the hit took after absorbs, less effective healing received), scaled to +24; mean, learned value (DROP_RISE 4), beside our seeds. Tank: the member with the most unmitigated swings."""
import pickle, glob
from model import *
KEYS = {}; ALLD = collections.defaultdict(list); REF = {}
for p in sorted(glob.glob("/tmp/gl/ref-*.pkl")):
    r = pickle.load(open(p, "rb")); k = mult(24) / mult(r["key"]); tank = collections.Counter()
    for h in r["hits"]: tank[h[1]] += h[5]
    tank = tank.most_common(1)[0][0]; ev = collections.defaultdict(list); worst = collections.defaultdict(float)
    for h in r["hits"]: ev[h[1]].append((h[0], 0, h[3], h[4], h[6]))
    for h in r["heals"]:
        if h[7] != "absorbed": ev[h[2]].append((h[0], 1, None, 0, h[4]))
    for m, v in ev.items():
        if m == tank: continue
        v.sort(key=lambda e: e[:2]); last = {}
        for i, (t, heal, c, e, a) in enumerate(v):
            if heal or not a or t - last.get(c, -9) < 5: continue
            last[c] = t; own = h = d = 0.0
            for x in v[i:]:
                if x[0] - t >= 5: break
                if x[1]: h += x[4]
                elif x[2] == c: own += x[4]; d = max(d, own - h)
            worst[c] = max(worst[c], d)
    seen = collections.defaultdict(list)
    for c, (a, b, e) in r["mobs"].items():
        if e in HP and b - a >= 3: seen[e].append(worst.get(c, 0.0) * k)
    for e, v in seen.items(): ALLD[e] += v
    if r["key"] == 24: REF = seen
    print(r["sel"], "+%d" % r["key"], "tank", r["players"].get(tank), {NAME[e]: (len(v), round(asym(v) / 1e3)) for e, v in seen.items() if e in NAME})
print("entry: +24 reference creatures, mean, learned, worst | all logs creatures, mean, learned | our seed (k)")
for e in NAME:
    if ALLD[e]: a = REF.get(e) or [0.0]; b = ALLD[e]; print(f"{NAME[e]:14s} {len(REF.get(e, [])):3d} {st.mean(a)/1e3:4.0f} {asym(a)/1e3:4.0f} {max(a)/1e3:4.0f} | {len(b):3d} {st.mean(b)/1e3:4.0f} {asym(b)/1e3:4.0f} | {NEW['drop'].get(e, 0)/1e3:.0f}")
